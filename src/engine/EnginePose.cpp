#include "engine/Engine.h"
#include "engine/EngineCommon.h"
#include "engine/EngineInternal.h"
#include "engine/EngineState.h"
#include "backend/api/Optimizer.h"
#include "data/JsonWrite.h"
#include "i18n/catalog/Data.h"
#include "backend/vulkan/kernels/PoseCorrection.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numeric>
#include <set>
#include <sstream>
#include <stdexcept>

namespace {
namespace dmsg = spirula::i18n::msg::data;
using PoseParams = PoseCorrectionParams;
constexpr float RotationScale = 0.017453292519943295f;
void launch(const char* entry, PoseParams p) {
#ifdef SS_BACKEND_VULKAN
    pose_correction_dispatch(entry,p);
#else
    throw std::runtime_error(dmsg::pose_vulkan_required.get());
#endif
}
PoseParams params() {
    const auto& p = engine().pose;
    return {(uint64_t)p.base.data_ptr(), (uint64_t)p.xi.data_ptr(),
        (uint64_t)p.post_rows.data_ptr(), (uint64_t)p.current_ids.data_ptr(),
        (uint64_t)p.composed.data_ptr(), (uint64_t)p.view_grad.data_ptr(),
        (uint64_t)p.grad.data_ptr(), (uint64_t)p.observed_rows.data_ptr(),
        (uint64_t)engine().projective_centers.data_ptr(), 0, (uint32_t)p.host_rows.size(), 0,
        RotationScale, p.translation_enabled ? .01f*p.radius : 0.f};
}
template<class T> void upload(DeviceVector<T>& to, PoolSlot slot, const std::vector<T>& from) {
    to.resize(slot, (int64_t)from.size());
    backend::memcpy_sync(to.data_ptr(),from.data(),from.size()*sizeof(T),backend::MemcpyKind::HostToDevice);
}
double distance2(const std::array<double,3>& a, const std::array<double,3>& b) {
    double result = 0;
    for (int k=0;k<3;k++) result += (a[k]-b[k])*(a[k]-b[k]);
    return result;
}
}

void engine_init_pose_refinement(const std::string& mode, const std::string& anchor_groups,
    int total_steps, int physical_batch_size, float scene_radius,
    const std::vector<float>& cameras, const std::vector<int32_t>& offsets,
    const std::vector<int32_t>& faces, const std::vector<std::string>& source_groups,
    const std::vector<int32_t>& train_indices) {
    auto& p = engine().pose;
    if (mode == "off") return;
#ifndef SS_BACKEND_VULKAN
    throw std::runtime_error(dmsg::pose_vulkan_required.get());
#endif
    const int n = (int)source_groups.size(), post = (int)(cameras.size()/16);
    if (p.enabled || (mode != "image" && mode != "source_rigid") || n <= 0 ||
        cameras.size()%16 || offsets.size() != (size_t)n || faces.size() != (size_t)n ||
        total_steps <= 0 || physical_batch_size <= 0 || !std::isfinite(scene_radius) || scene_radius <= 0)
        throw std::runtime_error(dmsg::pose_invalid_catalog.get());
    std::vector<int32_t> train = train_indices;
    if (train.empty()) { train.resize(n); std::iota(train.begin(),train.end(),0); }
    std::vector<bool> trained(n,false), covered(post,false);
    for (int id : train) {
        if (id < 0 || id >= n || trained[id]) throw std::runtime_error(dmsg::pose_invalid_catalog.get());
        trained[id] = true;
    }
    std::vector<std::array<double,3>> centers(n);
    for (int i=0;i<n;i++) {
        if (offsets[i] < 0 || faces[i] <= 0 || int64_t(offsets[i])+faces[i] > post)
            throw std::runtime_error(dmsg::pose_invalid_catalog.get());
        const float* m = cameras.data()+16*offsets[i];
        for (int k=0;k<16*faces[i];k++) if (!std::isfinite(m[k]))
            throw std::runtime_error(dmsg::pose_invalid_catalog.get());
        for (int k=0;k<3;k++) centers[i][k] = -double(m[k])*m[3]-double(m[4+k])*m[7]-double(m[8+k])*m[11];
        for (int j=offsets[i];j<offsets[i]+faces[i];j++) {
            if (covered[j]) throw std::runtime_error(dmsg::pose_invalid_catalog.get());
            covered[j] = true;
        }
    }
    if (std::find(covered.begin(),covered.end(),false) != covered.end())
        throw std::runtime_error(dmsg::pose_invalid_catalog.get());
    std::map<std::string,std::vector<int>> groups;
    for (int id : train) groups[source_groups[id]].push_back(id);
    std::set<std::string> named;
    if (!anchor_groups.empty()) {
        std::istringstream input(anchor_groups); std::string name;
        while (std::getline(input,name,',')) {
            const auto first = name.find_first_not_of(" \t\r\n");
            const auto last = name.find_last_not_of(" \t\r\n");
            name = first == std::string::npos ? "" : name.substr(first,last-first+1);
            if (name.empty() || !groups.count(name) || !named.insert(name).second)
                throw std::runtime_error(dmsg::pose_invalid_anchors.get());
        }
        if (anchor_groups.back() == ',') throw std::runtime_error(dmsg::pose_invalid_anchors.get());
    }
    const double baseline_epsilon = std::max(1e-20, double(scene_radius)*scene_radius*1e-12);
    auto has_baseline = [&](const std::vector<int>& ids) {
        for (int id : ids) if (distance2(centers[id],centers[ids.front()]) > baseline_epsilon) return true;
        return false;
    };
    std::vector<bool> anchors(n,false);
    std::vector<int32_t> row_for_image(n,-1), horizons;
    const int start = (int)((int64_t(total_steps)*5+99)/100);
    const int stop = (int)((int64_t(total_steps)*30+99)/100);
    auto horizon = [&](double probability) { return std::max(1,(int)std::lround((stop-start)*probability)); };
    if (mode == "image") {
        if (!named.empty()) {
            for (const auto& name : named) for (int id : groups.at(name)) anchors[id] = true;
        } else {
            std::vector<double> nearest(n,INFINITY);
            int selected = *std::min_element(train.begin(),train.end());
            for (int count=0;count<std::min(3,(int)train.size());count++) {
                anchors[selected] = true;
                int next = -1; double farthest = -1;
                for (int id : train) {
                    nearest[id] = std::min(nearest[id],distance2(centers[id],centers[selected]));
                    if (!anchors[id] && (nearest[id] > farthest || (nearest[id] == farthest && id < next))) {
                        next = id; farthest = nearest[id];
                    }
                }
                selected = next;
            }
        }
        for (int i=0;i<n;i++) if (trained[i]) row_for_image[i] = (int)horizons.size(),
            horizons.push_back(horizon(double(std::min(physical_batch_size,(int)train.size()))/train.size()));
    } else {
        if (groups.size() < 2 || named.size() > 1)
            throw std::runtime_error(dmsg::pose_invalid_reference.get());
        std::string reference; bool found = false; size_t most = 0;
        for (const auto& [name,ids] : groups) {
            if (!has_baseline(ids) || (!named.empty() && !named.count(name))) continue;
            if (!found || ids.size() > most) { reference = name; most = ids.size(); found = true; }
        }
        if (!found) throw std::runtime_error(dmsg::pose_invalid_reference.get());
        for (const auto& [name,ids] : groups) {
            const int row = (int)horizons.size();
            const double probability = 1-std::pow(1-double(ids.size())/train.size(),physical_batch_size);
            horizons.push_back(horizon(probability));
            for (int id : ids) { row_for_image[id] = row; anchors[id] = name == reference; }
        }
    }
    p.rows = (int)horizons.size(); p.total_steps = total_steps; p.start_step = start; p.stop_step = stop;
    p.radius = scene_radius; p.translation_enabled = has_baseline(train);
    p.host_rows.assign(post,-1); p.physical_first.resize(post);
    std::vector<int32_t> anchor_ids;
    for (int i=0;i<n;i++) {
        if (anchors[i]) anchor_ids.push_back(i);
        for (int j=offsets[i];j<offsets[i]+faces[i];j++) {
            p.physical_first[j] = offsets[i];
            if (trained[i] && !anchors[i]) p.host_rows[j] = row_for_image[i];
        }
    }
    p.xi.resize(PoolSlot::EngPoseXi,p.rows,6); p.xi.zero();
    p.grad.resize(PoolSlot::EngPoseGrad,p.rows,6); p.grad.zero();
    p.m.resize(PoolSlot::EngPoseM,p.rows,6); p.m.zero();
    p.v.resize(PoolSlot::EngPoseV,p.rows,6); p.v.zero();
    p.counts.resize(PoolSlot::EngPoseCounts,p.rows); p.counts.zero();
    upload(p.horizons,PoolSlot::EngPoseHorizons,horizons);
    upload(p.post_rows,PoolSlot::EngPosePostRows,p.host_rows);
    std::vector<int32_t> identity(post); std::iota(identity.begin(),identity.end(),0);
    upload(p.identity,PoolSlot::EngPoseIdentity,identity);
    p.base.resize(PoolSlot::EngPoseBase,post,16);
    backend::memcpy_sync(p.base.data_ptr(),cameras.data(),cameras.size()*sizeof(float),backend::MemcpyKind::HostToDevice);
    p.composed.resize(PoolSlot::EngPoseComposed,post,16);
    JsonWriter spec;
    spec.object().field("mode",mode).field("schedule_version",1).field("rows",p.rows)
        .field("radius",scene_radius).field("rotation_scale",RotationScale).field("translation_scale",.01f*scene_radius)
        .field("translation_enabled",p.translation_enabled).field("block_bound",3.f).field("penalty",.0001f)
        .field("total_steps",total_steps).field("start_step",start).field("stop_step",stop)
        .field("physical_batch_size",physical_batch_size).field("physical_images",(int)train.size())
        .field("lr_start",.1f).field("lr_end",.01f).key("post_rows").array();
    for (int row : p.host_rows) spec.value(row);
    spec.end().key("anchors").array(); for (int id : anchor_ids) spec.value(id);
    spec.end().key("horizons").array(); for (int k : horizons) spec.value(k);
    spec.end().end();
    auto manifest = json_parse(engine().correction_manifest_json);
    manifest.obj.emplace_back("pose_refinement",json_parse(spec.str()));
    JsonValue buffers; buffers.type = JsonValue::Type::Array;
    for (auto it=manifest.obj.begin();it!=manifest.obj.end();++it) if (it->first == "buffers") {
        buffers = std::move(it->second); manifest.obj.erase(it); break;
    }
    for (const char* name : {"eng.pose.xi","eng.pose.m","eng.pose.v","eng.pose.counts","eng.pose.horizons"})
        buffers.arr.push_back(json_parse(json_quote(name)));
    manifest.obj.emplace_back("buffers",std::move(buffers));
    JsonWriter resolved; json_write(resolved,manifest); engine_set_correction_manifest(resolved.str());
    p.enabled = true;
    engine_pose_refresh();
}

void engine_pose_refresh() {
    auto& p = engine().pose;
    if (!p.enabled) return;
    const int64_t n = (int64_t)p.host_rows.size();
    engine().projective_centers.resize(PoolSlot::EngProjectiveCenters,n);
    auto args = params(); args.n = (uint32_t)n;
    launch("pose_correction.compose",args);
    // The projective single-centre fast path reads the host centres as well.
    auto& centers = engine().projective_centers_host; centers.resize((size_t)n);
    backend::memcpy_sync(centers.data(),engine().projective_centers.data_ptr(),n*sizeof(float4),backend::MemcpyKind::DeviceToHost);
    for (size_t i=0;i<centers.size();i++) centers[i] = centers[p.physical_first[i]];
    backend::memcpy_sync(engine().projective_centers.data_ptr(),centers.data(),n*sizeof(float4),backend::MemcpyKind::HostToDevice);
    // Full camera readback is deferred to explicit panel/summary requests.
    engine().refined_camera_snapshot.clear();
}

TorchTensorView engine_pose_install(TorchTensorView base, TorchTensorView ids) {
    auto& p = engine().pose;
    if (!p.enabled) return base;
    const auto& shape = std::get<2>(base);
    if (shape.size()!=3 || shape[1]!=4 || shape[2]!=4 || shape[0]<=0)
        throw std::runtime_error(dmsg::pose_schedule_changed.get());
    const int64_t n = shape[0];
    DeviceVector<int32_t> indices;
    if (std::get<0>(ids)) {
        indices = DeviceVector<int32_t>(ids);
        if (indices.size()!=n) throw std::runtime_error(dmsg::pose_schedule_changed.get());
        p.batch_ids.resize(PoolSlot::EngPoseBatchIds,n);
        backend::memcpy_sync(p.batch_ids.data_ptr(),indices.data_ptr(),n*sizeof(int32_t),backend::MemcpyKind::Auto);
        indices = p.batch_ids;
    } else {
        if (n>p.identity.size()) throw std::runtime_error(dmsg::pose_schedule_changed.get());
        indices = DeviceVector<int32_t>({(uint64_t)p.identity.data_ptr(),4,{n,1}});
    }
    p.batch.resize(PoolSlot::EngPoseBatch,n,16);
    auto args = params(); args.n = (uint32_t)n; args.base = (uint64_t)p.composed.data_ptr();
    args.ids = (uint64_t)indices.data_ptr(); args.output = (uint64_t)p.batch.data_ptr();
    launch("pose_correction.gather",args);
    return {(uint64_t)p.batch.data_ptr(),4,{n,4,4}};
}

void engine_pose_begin_step(int step, int max_steps, int64_t cameras) {
    auto& p = engine().pose;
    if (!p.enabled) return;
    if (max_steps != p.total_steps || cameras<=0) throw std::runtime_error(dmsg::pose_schedule_changed.get());
    p.learning = step>=p.start_step && step<p.stop_step; p.observed_count = 0;
    if (p.learning) { p.grad.zero(); p.observed_rows.resize(PoolSlot::EngPoseObservedRows,cameras); }
}

void engine_pose_prepare(int64_t identity_offset) {
    auto& p = engine().pose;
    if (!p.learning) return;
    const int64_t n = engine().camera.num;
    p.current_ids = engine().bilagrid_cur_cam_indices;
    if (!p.current_ids.data_ptr()) {
        if (identity_offset<0 || identity_offset+n>p.identity.size())
            throw std::runtime_error(dmsg::pose_schedule_changed.get());
        p.current_ids = DeviceVector<int32_t>({(uint64_t)(p.identity.data_ptr()+identity_offset),4,{n,1}});
    }
    if (p.current_ids.size()!=n) throw std::runtime_error(dmsg::pose_schedule_changed.get());
    p.view_grad.resize(PoolSlot::EngPoseViewGrad,n,16); p.view_grad.zero();
}

DeviceTensor2D<float>* engine_pose_view_gradient() {
    return engine().pose.learning ? &engine().pose.view_grad : nullptr;
}

void engine_pose_chain_gradient() {
    auto& p = engine().pose;
    if (!p.learning) return;
    const int64_t n = engine().camera.num;
    if (p.observed_count+n>p.observed_rows.size()) throw std::runtime_error(dmsg::pose_schedule_changed.get());
    auto args = params(); args.n = (uint32_t)n;
    args.observed = (uint64_t)(p.observed_rows.data_ptr()+p.observed_count);
    launch("pose_correction.chain",args); p.observed_count += n;
}

void engine_pose_optim_step() {
    auto& p = engine().pose;
    if (!p.enabled) return;
    if (p.learning && p.observed_count) {
        DeviceVector<int32_t> rows({(uint64_t)p.observed_rows.data_ptr(),4,{p.observed_count,1}});
        sparse_row_adam_step(p.xi,p.grad,p.m,p.v,p.counts,p.horizons,rows,
            0.f,2.f*.0001f/p.rows,0.f,0.f,3.f,p.translation_enabled?3.f:0.f,
            engine().optim.grad_scale,true);
        engine_pose_refresh();
    }
    p.learning = false;
}
