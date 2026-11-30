#include "engine/Engine.h"
#include "engine/EngineState.h"
#include "engine/EngineCommon.h"
#include "external/stb_image_write.h"
#include "checkpoint/DatasetIdentity.h"
#include "core/CheckpointIO.h"
#include <fstream>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <map>
#include <stdexcept>

namespace fs = std::filesystem;
namespace {
void require(bool value, const char* what) { if (!value) throw std::runtime_error(what); }
TorchTensorView host(const std::vector<float>& v, std::vector<int64_t> shape) {
    return {(uint64_t)v.data(),4,std::move(shape)};
}
std::vector<uint8_t> bytes(const void* p, size_t n) {
    std::vector<uint8_t> out(n);
    if (n) backend::memcpy_sync(out.data(),p,n,backend::MemcpyKind::DeviceToHost);
    return out;
}
std::map<std::string,std::vector<uint8_t>> persistent() {
    std::map<std::string,std::vector<uint8_t>> out;
    for (const auto& slot : DevicePool::global().saved(SaveClass::Resume))
        out[slot.name] = bytes(slot.ptr,slot.nbytes);
    return out;
}
void without_metadata(const fs::path& source, const fs::path& destination,
                      const std::set<std::string>& fields) {
    fs::create_directories(destination);
    std::ifstream input(source / "state.tar",std::ios::binary);
    std::ofstream output(destination / "state.tar",std::ios::binary);
    for (const auto& member : ckpt::tar_index(input)) {
        auto payload = ckpt::tar_read_member(input,member);
        if (member.name=="state.json") {
            auto state=json_parse(payload);
            state.obj.erase(std::remove_if(state.obj.begin(),state.obj.end(),[&](const auto& field) {
                return fields.count(field.first)!=0;
            }),state.obj.end());
            payload=ckpt::canonical_json(state);
        }
        ckpt::tar_write_bytes(output,member.name,payload.data(),payload.size());
    }
    ckpt::tar_finish(output);
    require(bool(output), "could not write checkpoint metadata fixture");
}
void test(const fs::path& root) {
    engine_reset();
    std::vector<float> means{0,0,3, .3f,.2f,4}, quats{1,0,0,0,1,0,0,0},
        scales(6,-2), opacity(2,2), dc(6,.2f), sh;
    set_data_3dgs(2,host(means,{2,3}),host(quats,{2,4}),host(scales,{2,3}),
        host(opacity,{2,1}),host(dc,{2,3}),host(sh,{2,0,3}),0);
    DecodedBatch batch;
    batch.width=batch.input_width=64; batch.height=batch.input_height=48;
    batch.num=batch.input_num=1; batch.K=1;
    batch.model=batch.input_model=CameraModelType::PINHOLE;
    batch.distortion=batch.input_distortion=CameraDistortionType::None;
    batch.viewmats={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};
    batch.intrins={55,55,32,24}; batch.dist_coeffs.assign(8,0);
    batch.indices={0}; batch.post_offsets={0}; batch.rgb_buffer.assign(64*48*3,120);
    batch.build_views();
    set_camera_params(64,48,"PINHOLE","NONE",batch.viewmats_view,batch.intrins_view,batch.dist_coeffs_view);
    set_training_data(batch.rgb_view,_tv_null(),_tv_null(),_tv_null(),true);
    forward_3dgs("3dgs",0,false,false,0);
    std::vector<float> direct(64*48*3);
    engine_copy_render_to_host(host(direct,{1,48,64,3}),_tv_null(),_tv_null(),_tv_null(),_tv_null());

    // Install a genuinely different training batch and a live manager before panel evaluation.
    fs::create_directories(root);
    const auto image = root / "image.png";
    std::vector<uint8_t> training(32*24*3,80), mask(32*24,1);
    require(stbi_write_png(image.string().c_str(),32,24,3,training.data(),32*3)!=0,"cannot create panel fixture PNG");
    std::vector<float> vm=batch.viewmats, intr{30,31,16,12}, dist(8,0);
    vm[3]=.125f;
    DataManagerConfig config; config.synchronous_only=true; config.load_depths=config.load_normals=false;
    // The dataset API stores serialized ids; decoded batches retain typed enums.
    engine().dm=std::make_unique<DataManager>(config,
        std::vector<int32_t>{static_cast<int32_t>(batch.model)},
        std::vector<int32_t>{static_cast<int32_t>(batch.distortion)},std::vector<std::string>{image.string()},
        std::vector<std::string>{},std::vector<std::string>{},std::vector<std::string>{},
        std::vector<int32_t>{32},std::vector<int32_t>{24},std::vector<int32_t>{},std::vector<int32_t>{},
        vm,intr,dist,std::vector<int32_t>{},std::vector<int32_t>{},std::vector<float>{},
        std::vector<float>{},std::vector<float>{},std::vector<int32_t>{},std::vector<float>{},
        std::vector<int32_t>{0},std::vector<int32_t>{});
    auto* manager=engine().dm.get();
    DecodedBatch decoded; manager->fetch_one(0,decoded);
    require(decoded.rgb_buffer==training && decoded.indices==std::vector<int32_t>{0},"synchronous decoder changed pixels or physical identity");
    set_camera_params(32,24,"PINHOLE","NONE",host(vm,{1,4,4}),host(intr,{1,4}),host(dist,{1,8}));
    set_training_data({(uint64_t)training.data(),1,{1,24,32,3}},_tv_null(),_tv_null(),
        {(uint64_t)mask.data(),1,{1,24,32,1}},true);
    auto& s=engine();
    s.optim.radii.resize(PoolSlot::EngRadii,2);
    const std::vector<float> sentinel{.123f,.456f};
    backend::memcpy_sync(s.optim.radii.data_ptr(),sentinel.data(),8,backend::MemcpyKind::HostToDevice);
    s.projective_state.resize(PoolSlot::EngProjectiveState,2);
    s.projective_information.resize(PoolSlot::EngProjectiveInformation,2);
    backend::memset_sync(s.projective_state.data_ptr(), 0x3f, 2*sizeof(float4));
    backend::memset_sync(s.projective_information.data_ptr(), 0x3f, 2*sizeof(float));
    s.optim.g1_means.resize(PoolSlot::EngG1Means,2); s.optim.g1_means.zero();
    s.optim.bias_correction_steps.resize(PoolSlot::EngBiasCorrectionSteps,2); s.optim.bias_correction_steps.zero();
    s.background.cur_seed=171; s.background.cur_randomize_weight=.4f;
    s.background.match_luma_pending=true; s.background.cur_match_luma=true;
    s.ppisp.forward_pending=true; s.ppisp.forward_pending_after_encode=true;
    s.appearance.transient_pending=true;
    s.fwd.skip_depth_pending=true; s.fwd.score_pending=true;
    s.fwd.kernel_cut=.1f;
    const auto before=persistent();
    const auto views=bytes(s.camera.viewmats.data_ptr(),64);
    const auto gt=bytes((void*)std::get<0>(s.gt.rgb),training.size());
    const auto alpha=bytes(s.gt.alpha.data_ptr(),mask.size());
    const auto bin_count=s.bin_tile_auto.size();
    const auto original_primitive=s.primitive;
    auto unchanged=[&] {
        require(before==persistent(),"panel changed world/appearance/optimizer/projective payload");
        require(s.camera.width==32 && s.camera.height==24 && bytes(s.camera.viewmats.data_ptr(),64)==views &&
            bytes((void*)std::get<0>(s.gt.rgb),training.size())==gt && bytes(s.gt.alpha.data_ptr(),mask.size())==alpha,
            "panel did not restore training cameras and GT");
        require(s.dm.get()==manager && s.bin_tile_auto.size()==bin_count && s.primitive==original_primitive &&
            !s.panel_forward && s.background.cur_seed==171 && s.background.cur_randomize_weight==.4f &&
            s.background.match_luma_pending && s.background.cur_match_luma && s.ppisp.forward_pending &&
            s.ppisp.forward_pending_after_encode && s.appearance.transient_pending &&
            s.fwd.skip_depth_pending && s.fwd.score_pending && s.fwd.kernel_cut==.1f,
            "panel changed manager, scheduling or appearance/background flags");
    };
    const auto panel=engine_panel_forward(batch,"3dgs",0,false);
    require(panel.width==64 && panel.height==48 && panel.num==1 && panel.rgb.size()==direct.size(),"panel dimensions differ from direct forward");
    for (size_t i=0;i<direct.size();++i) require(std::abs(panel.rgb[i]-direct[i])<1e-6f,"panel latent render differs from direct production forward");
    unchanged();
    bool threw=false;
    try { engine_panel_forward(batch,"invalid",0,false); } catch (const std::runtime_error&) { threw=true; }
    require(threw,"invalid panel render did not fail");
    unchanged();

    const auto checkpoint = root / "checkpoint";
    const std::string identity = "{\"images\":[\"a\",\"b\"]}";
    engine_set_dataset_identity(identity);
    engine_save_checkpoint(checkpoint.string(),true,7);
    engine_set_dataset_identity("{\"images\":[\"b\",\"a\"]}");
    const auto pre_reject = persistent();
    bool rejected = false;
    try { engine_load_checkpoint(checkpoint.string()); } catch (const std::runtime_error&) { rejected = true; }
    require(rejected && persistent()==pre_reject, "strict identity rejection happened after device writes");
    engine_set_dataset_identity(identity);
    require(engine_load_checkpoint(checkpoint.string())==7, "same ordered identity did not resume");

    // Strip only the new metadata to exercise the actual legacy load path.
    const auto legacy = root / "legacy";
    without_metadata(checkpoint,legacy,{"dataset_identity","corrections"});
    engine_set_dataset_identity("{\"images\":[\"different legacy names\"]}");
    require(engine_load_checkpoint(legacy.string())==7, "legacy features-off archive no longer loads");

    // A genuine legacy/feature-off archive starts a newly enabled feature fresh.
    engine_set_dataset_identity(identity);
    engine_init_observation_blur(true,8.0f,100,false,1,1,1);
    const auto fresh=persistent();
    require(engine_load_checkpoint(legacy.string())==7 && persistent()==fresh,
        "legacy resume overwrote newly initialized correction state");
    require(engine_load_checkpoint(checkpoint.string())==7 && persistent()==fresh,
        "feature-off resume overwrote newly initialized correction state");

    // Remove each required metadata field from a real enabled production archive.
    const auto enabled=root/"enabled";
    engine_save_checkpoint(enabled.string(),true,11);
    const auto saved_enabled=persistent();
    auto& blur=s.observation_blur;
    const float learned_u=.375f, learned_m=.125f, learned_v=.0625f;
    const int32_t learned_count=9;
    backend::memcpy_sync(blur.u.data_ptr(),&learned_u,sizeof(float),backend::MemcpyKind::HostToDevice);
    backend::memcpy_sync(blur.m.data_ptr(),&learned_m,sizeof(float),backend::MemcpyKind::HostToDevice);
    backend::memcpy_sync(blur.v.data_ptr(),&learned_v,sizeof(float),backend::MemcpyKind::HostToDevice);
    backend::memcpy_sync(blur.counts.data_ptr(),&learned_count,sizeof(int32_t),backend::MemcpyKind::HostToDevice);
    s.sh_degree=3;
    s.primitive="unchanged-on-metadata-rejection";
    s.optim.use_per_splat_bias_correction=!s.optim.use_per_splat_bias_correction;
    s.optim.use_fused_proj_bwd_optim=!s.optim.use_fused_proj_bwd_optim;
    const auto before_missing=persistent();
    const auto sentinel_bias=s.optim.use_per_splat_bias_correction;
    const auto sentinel_fused=s.optim.use_fused_proj_bwd_optim;
    for (const char* field : {"dataset_identity","corrections"}) {
        const auto damaged=root/(std::string("missing_")+field);
        without_metadata(enabled,damaged,{field});
        bool missing_rejected=false;
        try { engine_load_checkpoint(damaged.string()); }
        catch (const std::runtime_error& e) {
            missing_rejected=std::string(e.what())==spirula::i18n::format(
                spirula::i18n::msg::data::checkpoint_metadata_missing,{field});
        }
        require(missing_rejected,"correction-bearing archive accepted missing required metadata");
        require(persistent()==before_missing && s.sh_degree==3 &&
            s.primitive=="unchanged-on-metadata-rejection" &&
            s.optim.use_per_splat_bias_correction==sentinel_bias &&
            s.optim.use_fused_proj_bwd_optim==sentinel_fused,
            "missing-metadata rejection mutated correction bytes or runtime scalars");
    }
    require(engine_load_checkpoint(enabled.string())==11 && persistent()==saved_enabled,
        "enabled checkpoint with complete metadata did not resume exactly");
    engine_reset();
}
}
int main() {
    const auto root=fs::temp_directory_path()/("ss_panel_state_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try { test(root); }
    catch (const std::exception& e) { engine_reset(); fs::remove_all(root); std::fprintf(stderr,"%s\n",e.what()); return 1; }
    fs::remove_all(root);
    std::puts("eval_panel_state_test passed");
}
