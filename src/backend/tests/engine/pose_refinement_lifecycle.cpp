#include "engine/Engine.h"
#include "engine/EngineCommon.h"
#include "engine/EngineInternal.h"
#include "engine/EngineState.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <limits>
#include <stdexcept>
#include <map>
#include <utility>
#include <vector>

namespace {
constexpr int W=48,H=48,Steps=400;
void require(bool value,const char* message) { if (!value) throw std::runtime_error(message); }
TorchTensorView tv(const void* data,std::vector<int64_t> shape) { return {(uint64_t)data,4,std::move(shape)}; }
template<class T> std::vector<T> host(DeviceVector<T> x) {
    std::vector<T> out((size_t)x.size());
    if (!out.empty()) backend::memcpy_sync(out.data(),x.data_ptr(),out.size()*sizeof(T),backend::MemcpyKind::DeviceToHost);
    return out;
}
std::vector<float> host(DeviceTensor2D<float> x) {
    return host(DeviceVector<float>({(uint64_t)x.data_ptr(),4,{x.size<0>()*x.size<1>(),1}}));
}
template<class T> bool exact(const std::vector<T>& a,const std::vector<T>& b) {
    return a.size()==b.size() && (a.empty() || !std::memcmp(a.data(),b.data(),a.size()*sizeof(T)));
}
void put(DeviceTensor2D<float> x,const std::vector<float>& values) {
    require(values.size()==(size_t)(x.size<0>()*x.size<1>()),"fixture upload shape mismatch");
    backend::memcpy_sync(x.data_ptr(),values.data(),values.size()*sizeof(float),backend::MemcpyKind::HostToDevice);
}
struct Snapshot {
    std::vector<float> xi=host(engine().pose.xi),m=host(engine().pose.m),v=host(engine().pose.v);
    std::vector<int32_t> counts=host(engine().pose.counts),horizons=host(engine().pose.horizons);
    void expect_equal(const Snapshot& b) const {
        require(counts==b.counts && horizons==b.horizons,"pose counts/horizons differ");
        for (const auto pair : {std::pair{&xi,&b.xi},std::pair{&m,&b.m},std::pair{&v,&b.v}}) {
            require(pair.first->size()==pair.second->size(),"pose state shape differs");
            for (size_t i=0;i<pair.first->size();i++) require(std::abs((*pair.first)[i]-(*pair.second)[i])<2e-6f,"pose continuation differs");
        }
    }
    void untouched(const Snapshot& b,int row) const {
        require(!std::memcmp(xi.data()+6*row,b.xi.data()+6*row,24) &&
                !std::memcmp(m.data()+6*row,b.m.data()+6*row,24) &&
                !std::memcmp(v.data()+6*row,b.v.data()+6*row,24) && counts[row]==b.counts[row],
                "inactive/anchored pose row changed");
    }
};
using SavedBuffers=std::map<std::string,std::vector<uint8_t>>;
SavedBuffers saved_buffers() {
    SavedBuffers result;
    for(const auto& slot:DevicePool::global().saved(SaveClass::Resume)) {
        auto& bytes=result[slot.name];bytes.resize(slot.nbytes);
        backend::memcpy_sync(bytes.data(),slot.ptr,slot.nbytes,backend::MemcpyKind::DeviceToHost);
    }
    return result;
}
bool same_saved_buffers(const SavedBuffers& expected,const char* stage) {
    const auto actual=saved_buffers();bool same=true;
    for(const auto& [name,bytes]:expected) {
        const auto it=actual.find(name);
        if(it==actual.end() || it->second.size()!=bytes.size()) {
            std::fprintf(stderr,"%s buffer=%s bytes expected=%zu actual=%zu\n",stage,name.c_str(),
                bytes.size(),it==actual.end()?size_t(0):it->second.size());same=false;continue;
        }
        size_t differences=0,first=0;
        for(size_t i=0;i<bytes.size();i++)if(bytes[i]!=it->second[i]) {
            if(!differences)first=i;
            ++differences;
        }
        if(differences) {
            std::fprintf(stderr,"%s buffer=%s differing_bytes=%zu first_byte=%zu expected=%u actual=%u\n",
                stage,name.c_str(),differences,first,unsigned(bytes[first]),unsigned(it->second[first]));
            same=false;
        }
    }
    if(actual.size()!=expected.size()) {
        std::fprintf(stderr,"%s saved_buffer_count expected=%zu actual=%zu\n",stage,expected.size(),actual.size());
        same=false;
    }
    return same;
}
void report_float_difference(const char* name,const std::vector<float>& expected,const std::vector<float>& actual) {
    require(expected.size()==actual.size(),"continuation diagnostic shape mismatch");
    float maximum=0;size_t index=0,differences=0;
    for(size_t i=0;i<expected.size();i++)if(std::memcmp(&expected[i],&actual[i],sizeof(float))) {
        ++differences;
        const float error=std::abs(expected[i]-actual[i]);
        if(error>=maximum){maximum=error;index=i;}
    }
    std::fprintf(stderr,"combined %s differing_cells=%zu max_abs=%.9g index=%zu expected=%.9g actual=%.9g\n",
        name,differences,double(maximum),index,double(expected[index]),double(actual[index]));
}
using Matrix=std::array<float,16>;
Matrix camera(float x=0,float y=0,float angle=0) {
    const float c=std::cos(angle),s=std::sin(angle);
    return {c,-s,0,x,s,c,0,y,0,0,1,0,0,0,0,1};
}
Matrix multiply(const Matrix& a,const Matrix& b) {
    Matrix out{};
    for (int i=0;i<4;i++) for (int j=0;j<4;j++) for (int k=0;k<4;k++) out[4*i+j]+=a[4*i+k]*b[4*k+j];
    return out;
}
struct Path { const char* primitive="3dgs"; bool packed=false,quant=false,fpbo=false; };
struct Fixture {
    std::vector<float> base,truth;
    std::vector<int32_t> offsets{0,1,2,3,5},faces{1,1,1,2,1};
    std::vector<std::string> groups{"anchor","anchor","anchor","moving","moving"};
    std::vector<std::vector<float>> rgb;
    Fixture(bool zero_baseline=false) {
        std::vector<Matrix> clean{camera(-.3f),camera(.3f),camera(0,.3f),camera(),camera(0,0,.2f),camera(.1f)};
        if (zero_baseline) for (auto& m:clean) m[3]=m[7]=0;
        const float c=std::cos(.025f),s=std::sin(.025f);
        const Matrix error{c,0,s,zero_baseline?0:.015f, 0,1,0,0, -s,0,c,0, 0,0,0,1};
        for (int i=0;i<6;i++) {
            truth.insert(truth.end(),clean[i].begin(),clean[i].end());
            auto m=i>=3?multiply(clean[i],error):clean[i];
            base.insert(base.end(),m.begin(),m.end());
        }
    }
    void world() const {
        engine_reset(); engine_set_bin_tile_size(16);
        std::vector<float> means,quats,scales,opacity,color,sh;
        for (int i=0;i<16;i++) {
            means.insert(means.end(),{(float(i%4)-1.5f)*.32f,(float(i/4)-1.5f)*.29f,2.f+.23f*(i%3)});
            quats.insert(quats.end(),{1,0,0,0}); scales.insert(scales.end(),{-2.9f,-3.2f,-3.f});
            opacity.push_back(2); color.insert(color.end(),{float((i*3)%7)/5,float((i*5+1)%7)/5,float((i+2)%7)/5});
            for (int j=0;j<9;j++) sh.push_back(.02f*float((i+j)%3-1));
        }
        set_data_3dgs(16,tv(means.data(),{16,3}),tv(quats.data(),{16,4}),tv(scales.data(),{16,3}),
            tv(opacity.data(),{16,1}),tv(color.data(),{16,3}),tv(sh.data(),{16,3,3}),0);
        engine_set_dataset_identity("{\"fixture\":\"pose_lifecycle\",\"version\":1}");
    }
    void setup(const char* mode="image",const char* anchors="anchor",bool blur=false,int steps=Steps) const {
        world(); engine_init_observation_blur(blur,8,steps,std::string(mode)!="off",5,2,6);
        engine_init_pose_refinement(mode,anchors,steps,2,2,base,offsets,faces,groups,{});
    }
    void references(Path path) {
        world(); rgb.clear();
        const std::vector<float> intr{44,44,W*.5f,H*.5f},dist(8);
        for (int id=0;id<6;id++) {
            set_camera_params(W,H,"PINHOLE","NONE",tv(truth.data()+16*id,{1,4,4}),tv(intr.data(),{1,4}),tv(dist.data(),{1,8}));
            forward_3dgs(path.primitive,1,path.packed,false,0);
            rgb.emplace_back(W*H*3);
            engine_copy_render_to_host(tv(rgb.back().data(),{1,H,W,3}),TorchTensorView{},TorchTensorView{},TorchTensorView{},TorchTensorView{});
        }
    }
    void centers(int step=-1,Path path={},bool split=false,bool hetero=false) const {
        const auto refined=engine_get_refined_camera_snapshot();
        const auto device=host(engine().projective_centers);
        require(refined.size()==96 && device.size()==6 &&
                engine().projective_centers_host.size()==6,"projective centre/snapshot shape mismatch");
        for (int id=0;id<6;id++) {
            const int first=id==4?3:id;
            const float* m=refined.data()+16*first;
            const float expected[3]{-m[0]*m[3]-m[4]*m[7]-m[8]*m[11],-m[1]*m[3]-m[5]*m[7]-m[9]*m[11],-m[2]*m[3]-m[6]*m[7]-m[10]*m[11]};
            const auto h=engine().projective_centers_host[id],d=device[id];
            for (int k=0;k<3;k++) {
                if (!(std::abs((&h.x)[k]-expected[k])<2e-6f && (&h.x)[k]==(&d.x)[k])) {
                    const auto& p=engine().pose;
                    const auto xi=host(p.xi);
                    const auto counts=host(p.counts);
                    const int row=p.host_rows[id];
                    std::fprintf(stderr,
                        "pose-centre mismatch step=%d primitive=%s packed=%d quant=%d fpbo=%d split=%d hetero=%d "
                        "post=%d axis=%d fixture_first=%d engine_first=%d row=%d count=%d learning=%d "
                        "expected=%.9g host=%.9g device=%.9g host_error=%.9g device_error=%.9g\n",
                        step,path.primitive,int(path.packed),int(path.quant),int(path.fpbo),int(split),int(hetero),
                        id,k,first,p.physical_first[id],row,row<0?0:counts[row],int(p.learning),
                        double(expected[k]),double((&h.x)[k]),double((&d.x)[k]),
                        double((&h.x)[k]-expected[k]),double((&d.x)[k]-expected[k]));
                    std::fprintf(stderr,"composed representative:");
                    for(int j=0;j<16;j++)std::fprintf(stderr," %.9g",double(m[j]));
                    std::fprintf(stderr,"\nnormalized twist:");
                    for(int j=0;j<6;j++)std::fprintf(stderr," %.9g",row<0?0.:double(xi[6*row+j]));
                    std::fprintf(stderr,"\n");
                    require(false,"projective centres stale after pose update");
                }
            }
        }
    }
    void step(int step,const std::vector<int32_t>& ids,Path path={},bool split=false,bool hetero=false) const {
        std::vector<float> matrices,intr,dist(ids.size()*8),images;
        for (int id:ids) {
            matrices.insert(matrices.end(),base.begin()+16*id,base.begin()+16*(id+1));
            intr.insert(intr.end(),{44,44,W*.5f,H*.5f}); images.insert(images.end(),rgb[id].begin(),rgb[id].end());
        }
        EngineStepConfig c; c.optim.split_batch=split;
        c.optim.quantization_level=path.quant?1:0; c.optim.use_fused_proj_bwd_optim=path.fpbo;
        // Match TrainerCore's resolved tuple: grad-quant requires the SH
        // value/optimizer codec, not the dense SH optimizer's null gradient.
        c.optim.sh_optim_bits=path.quant?8:32;
        c.optim.sh_value_bits=path.quant?16:32;
        c.optim.non_sh_optim_bits=path.quant?16:32;
        c.optim.image_bits=path.quant?16:32;
        c.loss.weights[(int)LossWeightIndex::RgbSupL2]=1; c.loss.w_ssim=0;
        c.densify.refine_start_iter=c.densify.refine_every=1<<20;
        c.densify.max_world_size=c.densify.max_screen_size=std::numeric_limits<float>::infinity();
        const int64_t n=(int64_t)ids.size();
        if (hetero) {
            std::vector<HeteroSubBatch> subs;
            for (int64_t i=0;i<n;i++) {
                HeteroSubBatch s; s.width=W;s.height=H;s.num=1;s.camera_model="PINHOLE";s.distortion="NONE";
                s.viewmats=tv(matrices.data()+16*i,{1,4,4});s.intrins=tv(intr.data()+4*i,{1,4});
                s.dist_coeffs=tv(dist.data()+8*i,{1,8});s.gt_rgb=tv(images.data()+W*H*3*i,{1,H,W,3});
                s.bilagrid_cam_indices=tv(ids.data()+i,{1,1});subs.push_back(s);
            }
            engine_train_step_hetero(step,Steps,path.primitive,1,path.packed,subs,c);
        } else engine_train_step(step,Steps,path.primitive,1,path.packed,W,H,"PINHOLE","NONE",
            tv(matrices.data(),{n,4,4}),tv(intr.data(),{n,4}),tv(dist.data(),{n,8}),tv(images.data(),{n,H,W,3}),
            TorchTensorView{},TorchTensorView{},TorchTensorView{},tv(ids.data(),{n,1}),c);
        backend::device_synchronize();
        if (const char* error=backend::last_error()) throw std::runtime_error(error);
        if (engine().pose.enabled) centers(step,path,split,hetero);
    }
    double reprojection() const {
        const auto refined=engine_get_refined_camera_snapshot(); std::vector<double> errors;
        for (int id:{3,4}) for (int i=0;i<16;i++) {
            const float point[3]{(float(i%4)-1.5f)*.32f,(float(i/4)-1.5f)*.29f,2.f+.23f*(i%3)};
            auto project=[&](const float* m) {
                double p[3]{};for (int a=0;a<3;a++) {p[a]=m[4*a+3];for(int k=0;k<3;k++)p[a]+=m[4*a+k]*point[k];}
                return std::array<double,2>{44*p[0]/p[2],44*p[1]/p[2]};
            };
            const auto a=project(refined.data()+16*id),b=project(truth.data()+16*id);
            errors.push_back(std::hypot(a[0]-b[0],a[1]-b[1]));
        }
        std::sort(errors.begin(),errors.end());return errors[errors.size()/2];
    }
};

void chain_finite_difference(const Fixture& f) {
    f.setup(); auto& p=engine().pose;
    const int row=p.host_rows[3];
    auto xi=host(p.xi);
    const float nonzero[6]{.7f,-.5f,.4f,.3f,-.6f,.2f};
    for (int k=0;k<6;k++) xi[6*row+k]=nonzero[k];
    put(p.xi,xi);engine_pose_refresh();
    const int32_t id=3;
    DeviceVector<int32_t> ids;ids.resize(PoolSlot::EngPoseBatchIds,1);
    backend::memcpy_sync(ids.data_ptr(),&id,4,backend::MemcpyKind::HostToDevice);
    engine().bilagrid_cur_cam_indices=ids;engine().camera.num=1;
    engine_pose_begin_step(20,Steps,1);engine_pose_prepare();
    std::vector<float> seed(16);for(int k=0;k<12;k++)seed[k]=float(k%5-2)*.13f;
    put(p.view_grad,seed);engine_pose_chain_gradient();const auto analytic=host(p.grad);
    for(int k=0;k<6;k++) {
        auto objective=[&](float h) {
            auto probe=xi;probe[6*row+k]+=h;put(p.xi,probe);engine_pose_refresh();
            auto matrices=engine_get_refined_camera_snapshot();double value=0;
            for(int j=0;j<16;j++)value+=double(seed[j])*matrices[48+j];return value;
        };
        const double fd=(objective(.01f)-objective(-.01f))/.02;
        require(std::abs(fd-analytic[6*row+k])<2e-5+std::abs(fd)*.003,"nonzero SE3/S chain finite difference failed");
    }
}
}

int main() {
    namespace fs=std::filesystem;
    const auto root=fs::temp_directory_path()/("ss-pose-lifecycle-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try {
        Fixture f;chain_finite_difference(f);
        f.setup();
        auto penalty_xi=host(engine().pose.xi);penalty_xi[18]=.5f;
        put(engine().pose.xi,penalty_xi);
        engine_pose_begin_step(20,Steps,1);
        const int32_t penalty_row=3;
        backend::memcpy_sync(engine().pose.observed_rows.data_ptr(),&penalty_row,4,backend::MemcpyKind::HostToDevice);
        engine().pose.observed_count=1;engine().optim.grad_scale=.25f;
        engine_pose_optim_step();
        require(std::abs(host(engine().pose.m)[18]-2e-6f)<1e-10f,
                "pose penalty is not mean row squared norm or was data-scaled");
        const std::array<Path,6> paths{{{"3dgs"},{"mip",true},{"3dgs",false,true},
            {"mip",true,false,true},{"3dgut",true},{"3dgut",false,false,true}}};
        for (auto path:paths) {
            f.references(path);f.setup();
            const double initial=f.reprojection();require(initial>.5,"pose fixture is not discriminating");
            const Snapshot zero;f.step(0,{3,4},path,!path.fpbo);Snapshot().expect_equal(zero);
            for(int step=20;step<120;step++) f.step(step,{3,4},path,false);
            const auto summary=engine_correction_summary();
            require(f.reprojection()<.5,"production pose path did not recover known SE3 reprojection");
            require(summary.sigma.empty() && summary.pose_steps[3]==100 && summary.pose_steps[4]==100,"pose-only summary or face dedup failed");
            for(int id=0;id<3;id++)require(!std::memcmp(summary.refined_viewmats.data()+16*id,f.base.data()+16*id,64),"anchor camera changed");
            const Snapshot learned;learned.untouched(zero,4);
            f.step(120,{3,4},path);Snapshot().expect_equal(learned);
        }
        const Path plain{"3dgs"};f.references(plain);
        f.setup();f.step(20,{3,4},plain,true);const Snapshot split;
        require(split.counts[3]==1 && split.counts[4]==0,"physical face/sub-batch dedup failed");
        f.setup();f.step(20,{3,4},plain,false,true);Snapshot().expect_equal(split);
        f.setup("source_rigid");const Snapshot group_zero;f.step(20,{3,4,5},plain,true);
        const Snapshot grouped;require(grouped.counts==std::vector<int32_t>({0,1}),"source row dedup/reference failed");
        grouped.untouched(group_zero,0);
        const auto grouped_summary=engine_correction_summary();
        require(grouped_summary.pose_steps==std::vector<int32_t>({0,0,0,1,1,1}),"group summary did not repeat row counts");
        const auto& pose=engine().pose;require(host(pose.horizons)==std::vector<int32_t>({84,64}),"group probability horizon incorrect");
        Matrix delta{};
        for(int id:{3,4,5}) {
            Matrix inverse=camera();
            const float* original=f.base.data()+16*id;
            for(int a=0;a<3;a++)for(int b=0;b<3;b++)inverse[4*a+b]=original[4*b+a];
            for(int a=0;a<3;a++)inverse[4*a+3]=-inverse[4*a]*original[3]-inverse[4*a+1]*original[7]-inverse[4*a+2]*original[11];
            Matrix refined{};std::copy_n(grouped_summary.refined_viewmats.data()+16*id,16,refined.data());
            const auto d=multiply(inverse,refined);
            if(id==3)delta=d;
            else for(int k=0;k<16;k++)require(std::abs(d[k]-delta[k])<2e-6f,"source group world corrections differ");
        }
        engine_save_checkpoint((root/"pose").string(),true,21);
        f.step(21,{3,4},plain,true);const Snapshot continuous;
        f.setup("source_rigid");require(engine_load_checkpoint((root/"pose").string())==21,"resume lost pose step");
        f.centers();f.step(21,{3,4},plain,true);Snapshot().expect_equal(continuous);
        require(fs::is_regular_file(root/"pose"/"correction_summary.json"),"pose save summary missing");
        for (int mismatch=0;mismatch<3;mismatch++) {
            f.setup(mismatch==0?"image":"source_rigid","anchor",false,mismatch==1?Steps+1:Steps);
            if(mismatch==2)engine_set_dataset_identity("{\"fixture\":\"wrong\"}");
            const Snapshot fresh;bool rejected=false;
            try{engine_load_checkpoint((root/"pose").string());}catch(const std::runtime_error&){rejected=true;}
            require(rejected,"strict pose resume mismatch accepted");Snapshot().expect_equal(fresh);
        }
        f.setup("image","anchor",true);f.step(20,{3,4},plain,true);
        require(engine().observation_blur.start_step==120 && host(engine().observation_blur.counts)==std::vector<int32_t>(6,0),"combined pose-first blur window changed");
        f.step(120,{3,4},plain,true);
        const auto saved_combined=saved_buffers();
        const auto saved_cameras=engine_get_refined_camera_snapshot();
        engine_save_checkpoint((root/"combined").string(),true,121);
        f.step(121,{3,4},plain,true);const Snapshot combined;
        const auto blur_u=host(engine().observation_blur.u),blur_m=host(engine().observation_blur.m),
                   blur_v=host(engine().observation_blur.v);
        const auto blur_counts=host(engine().observation_blur.counts),blur_horizons=host(engine().observation_blur.horizons);
        const auto continued_buffers=saved_buffers();
        const auto continued_cameras=engine_get_refined_camera_snapshot();
        f.setup("image","anchor",true);engine_load_checkpoint((root/"combined").string());
        const bool restore_exact=same_saved_buffers(saved_combined,"combined pre-update restore");
        const bool cameras_exact=exact(saved_cameras,engine_get_refined_camera_snapshot());
        if(!cameras_exact)report_float_difference("pre-update cameras",saved_cameras,engine_get_refined_camera_snapshot());
        require(restore_exact && cameras_exact,"combined resume did not restore exact checkpoint inputs");
        f.step(121,{3,4},plain,true);Snapshot().expect_equal(combined);
        const auto resumed_u=host(engine().observation_blur.u),resumed_m=host(engine().observation_blur.m),
                   resumed_v=host(engine().observation_blur.v);
        const auto resumed_counts=host(engine().observation_blur.counts),resumed_horizons=host(engine().observation_blur.horizons);
        // Match P1's existing continuation convention: the variance gradient
        // uses unordered float atomics. Restore itself remains byte-exact.
        bool continuation_matches=blur_counts==resumed_counts && blur_horizons==resumed_horizons &&
            exact(continued_cameras,engine_get_refined_camera_snapshot());
        for(size_t i=0;i<blur_u.size();i++) {
            continuation_matches=continuation_matches && std::abs(blur_u[i]-resumed_u[i])<=2e-6f &&
                std::abs(blur_m[i]-resumed_m[i])<=2e-6f && std::abs(blur_v[i]-resumed_v[i])<=2e-6f;
            if(i!=3 && i!=4) {
                require(!std::memcmp(&blur_u[i],&resumed_u[i],sizeof(float)) &&
                        !std::memcmp(&blur_m[i],&resumed_m[i],sizeof(float)) &&
                        !std::memcmp(&blur_v[i],&resumed_v[i],sizeof(float)),
                        "combined resume changed an unobserved blur row");
            }
        }
        if(!continuation_matches) {
            std::fprintf(stderr,"combined pre-update checkpoint buffers exact=%d composed cameras exact=%d\n",
                int(restore_exact),int(cameras_exact));
            report_float_difference("u",blur_u,resumed_u);report_float_difference("m",blur_m,resumed_m);
            report_float_difference("v",blur_v,resumed_v);
            report_float_difference("post-update cameras",continued_cameras,engine_get_refined_camera_snapshot());
            for(size_t i=0;i<blur_u.size();i++)std::fprintf(stderr,
                "combined row=%zu u=%.9g/%.9g m=%.9g/%.9g v=%.9g/%.9g count=%d/%d horizon=%d\n",
                i,double(blur_u[i]),double(resumed_u[i]),double(blur_m[i]),double(resumed_m[i]),
                double(blur_v[i]),double(resumed_v[i]),blur_counts[i],resumed_counts[i],resumed_horizons[i]);
            same_saved_buffers(continued_buffers,"combined post-update continuation");
        }
        require(continuation_matches,"combined resume lost blur continuation");
        f.setup();const Snapshot before_combined_reject;bool combined_rejected=false;
        try{engine_load_checkpoint((root/"combined").string());}catch(const std::runtime_error&){combined_rejected=true;}
        require(combined_rejected,"combined resume accepted missing enabled blur");Snapshot().expect_equal(before_combined_reject);
        f.setup("off");f.step(20,{3},plain);const auto disabled=host(engine().world.means);
        require(engine_correction_summary().pose_steps.empty(),"disabled mode published pose rows");
        void* ptr=nullptr;size_t bytes=0;
        for(auto slot:{PoolSlot::EngPoseXi,PoolSlot::EngPoseM,PoolSlot::EngPoseGrad,PoolSlot::EngPoseComposed})
            require(!DevicePool::global().lookup(slot,0,ptr,bytes),"disabled mode allocated pose storage");
        engine_save_checkpoint((root/"off").string(),true,21);
        f.setup();engine_load_checkpoint((root/"off").string());
        require(host(engine().pose.counts)==std::vector<int32_t>(5,0),"feature-off resume did not initialize fresh pose");
        require(exact(disabled,host(engine().world.means)),"feature-off resume changed world");
        for(int invalid=0;invalid<4;invalid++) {
            Fixture bad;
            if(invalid==0)bad.groups.assign(5,"anchor");
            if(invalid==1)bad.groups={"a","b","c","d","e"};
            bool rejected=false;
            try{bad.setup("source_rigid",invalid==0?"anchor":invalid==1?"":invalid==2?"missing":"anchor,moving");}
            catch(const std::runtime_error&){rejected=true;}
            require(rejected,"invalid source-rigid gauge accepted");
        }
        f.setup("image","");
        require(engine().pose.host_rows==std::vector<int32_t>({-1,-1,-1,3,3,4}),
                "automatic farthest-point image gauge changed");
        f.setup("source_rigid","");
        require(engine().pose.host_rows==std::vector<int32_t>({-1,-1,-1,1,1,1}),
                "automatic nonzero-baseline source reference changed");
        f.setup("image","anchor",false,1);
        require(engine().pose.start_step==1 && engine().pose.stop_step==1 &&
                host(engine().pose.horizons)==std::vector<int32_t>(5,1),"short pose schedule/horizon incorrect");
        f.world();
        engine_init_pose_refinement("image","anchor",Steps,2,2,f.base,f.offsets,f.faces,f.groups,{0,1,2,3});
        f.step(20,{3,4},plain,true);
        const auto heldout=engine_get_refined_camera_snapshot();
        require(!std::memcmp(heldout.data()+80,f.base.data()+80,64) &&
                engine_correction_summary().pose_steps[5]==0,"held-out camera was refined");
        Fixture no_baseline(true);no_baseline.references(plain);no_baseline.setup();
        require(!engine().pose.translation_enabled,"zero-baseline translations enabled");
        for(int step=20;step<25;step++)no_baseline.step(step,{3,4},plain,true);
        const Snapshot rotation_only;
        for(size_t row=0;row<rotation_only.counts.size();row++)for(int k=3;k<6;k++) {
            const size_t j=6*row+k;
            require(rotation_only.xi[j]==0 && rotation_only.m[j]==0 && rotation_only.v[j]==0,"zero-baseline translation/moments changed");
        }
        f.setup();auto huge=host(engine().pose.xi);const int row=engine().pose.host_rows[3];
        for(int k=0;k<6;k++)huge[6*row+k]=10;put(engine().pose.xi,huge);
        f.step(20,{3,4},plain,true);const auto bounded=host(engine().pose.xi);
        for(int block=0;block<2;block++) {double norm=0;for(int k=0;k<3;k++)norm+=std::pow(bounded[6*row+3*block+k],2);
            require(norm<=9.00001,"pose block projection exceeded bounds");}
        engine_reset();fs::remove_all(root);
    } catch(const std::exception& error) {
        std::fprintf(stderr,"%s\n",error.what());engine_reset();fs::remove_all(root);return 1;
    }
    std::puts("pose refinement production lifecycle passed");return 0;
}
