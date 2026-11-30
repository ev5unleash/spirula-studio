// Production-path controlled experiment; Main owns registration and GPU execution.
// source_detail_synthetic --scratch <new-local-directory> [--arm <name>]
// Named arms reuse only saved reference arms in this scratch directory; the named
// arm itself always starts fresh. Use a fresh directory after changing the binary.
// Exit: 0 gates pass, 1 implementation failure, 2 invalid fixture, 3 valid negative,
// 4 ten-minute training budget exhausted. No convergence search is performed.
#include "app/TrainerCore.h"
#include "app/EvalMetrics.h"
#include "checkpoint/SplatPly.h"
#include "data/Json.h"
#include "external/stb_image_write.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <limits>
#include <map>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

namespace fs = std::filesystem;
namespace {
constexpr int W = 160, H = 128, Steps = 768, Seed = 20261111;
constexpr float Focal = 140.0f, SoftSigma = 5.3f;
constexpr char Fixture[] = "source-detail-multidepth-v1";
using Matrix = std::array<float, 16>;
using Bands = std::array<spirula::BandMetric, 4>;
using Clock = std::chrono::steady_clock;
struct Invalid : std::runtime_error { using std::runtime_error::runtime_error; };
struct Budget : std::runtime_error { using std::runtime_error::runtime_error; };

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}
std::ofstream output(const fs::path& path) {
    std::ofstream out(path, std::ios::trunc);
    require(bool(out), "Cannot write " + path.string());
    out << std::setprecision(12);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    return out;
}
void quote(std::ostream& out, const std::string& text) {
    out << '"';
    for (unsigned char c : text) {
        if (c == '"' || c == '\\') out << '\\' << c;
        else if (c == '\n') out << "\\n";
        else if (c == '\r') out << "\\r";
        else if (c == '\t') out << "\\t";
        else if (c < 32) out << '?';
        else out << c;
    }
    out << '"';
}
template<class T> void array(std::ostream& out, const std::vector<T>& values) {
    out << '[';
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        out << values[i];
    }
    out << ']';
}
TorchTensorView tensor(const std::vector<float>& v, std::vector<int64_t> shape) {
    return {(uint64_t)v.data(), 4u, std::move(shape)};
}
TorchTensorView null_tensor() { return {0, 4u, {0}}; }
Matrix identity() { return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; }
struct Camera {
    Matrix truth, metadata;
    std::array<double, 4> q{1,0,0,0};
    bool soft = false;
    int view = 0;
    std::string key;
};

// A genuine rigid world-to-camera perturbation, not an image translation.
// V_bad = V_true Exp(xi); its translational component varies with depth.
void corrupt(Camera& c) {
    const double sign = c.view % 2 ? -1.0 : 1.0;
    const double angle = sign * .8 * 3.14159265358979323846 / 180.0;
    const std::array<double, 3> axis{.3, .8, std::sqrt(.27)};
    const double co = std::cos(angle), si = std::sin(angle);
    c.q = {std::cos(angle/2), axis[0]*std::sin(angle/2),
           axis[1]*std::sin(angle/2), axis[2]*std::sin(angle/2)};
    c.metadata = c.truth;
    for (int r = 0; r < 3; ++r)
        for (int k = 0; k < 3; ++k) {
            const int next = (r+1)%3, prev = (r+2)%3;
            const double cross = k == next ? -axis[prev] : (k == prev ? axis[next] : 0);
            c.metadata[4*r+k] = float((r == k ? co : 0) +
                (1-co)*axis[r]*axis[k] + si*cross);
        }
    c.metadata[3] += float(sign*.008);
    c.metadata[7] += float(-sign*.006);
    c.metadata[11] += .005f;
}
std::vector<Camera> cameras(bool single, bool duplicate, bool pose) {
    std::vector<Camera> result;
    for (int group = 0; group < (single ? 1 : 2); ++group)
        for (int v = 0; v < 6; ++v)
            for (int copy = 0; copy < (duplicate ? 2 : 1); ++copy) {
                Camera c;
                c.soft = group != 0; c.view = v; c.truth = identity();
                const double a = v * 3.14159265358979323846 / 3;
                c.truth[3] = float(-.22*std::cos(a) - (group ? .025 : 0));
                c.truth[7] = float(-.16*std::sin(a) - (group ? .015 : 0));
                c.metadata = c.truth;
                if (pose && c.soft) corrupt(c);
                c.key = std::string(c.soft ? "soft/" : "sharp/") +
                    std::to_string(v) + "_" + std::to_string(copy) + ".png";
                result.push_back(c);
            }
    return result;
}

spirula::SplatCloud scene() {
    spirula::SplatCloud c;
    // Three textured, partially occluding planes. The far plane fills the
    // field; the near/middle patches provide depth-dependent parallax.
    const struct Plane { float x0,x1,y0,y1,z; int nx,ny; } planes[] = {
        {-3.3f,3.3f,-2.7f,2.7f,5.0f,80,64},
        {-.1f,1.8f,-1.5f,.3f,3.6f,32,30},
        {-1.65f,.15f,-.1f,1.45f,2.5f,38,32}};
    constexpr double C0 = .28209479177387814;
    for (int p = 0; p < 3; ++p) {
        const auto& s = planes[p];
        const float dx = (s.x1-s.x0)/s.nx, dy = (s.y1-s.y0)/s.ny;
        for (int y = 0; y < s.ny; ++y) for (int x = 0; x < s.nx; ++x) {
            const float px = s.x0+(x+.5f)*dx, py = s.y0+(y+.5f)*dy;
            c.means.insert(c.means.end(), {px,py,s.z});
            c.quats.insert(c.quats.end(), {1,0,0,0});
            c.scales.insert(c.scales.end(), {std::log(dx*.58f),std::log(dy*.58f),std::log(.003f)});
            c.opacities.push_back(4.5f);
            const double u = Focal*px/s.z, v = Focal*py/s.z;
            for (int ch = 0; ch < 3; ++ch) {
                const double color = .5 + .13*std::sin(u*.85 + v*.31 + ch + p) +
                    .12*std::cos(u*.39-v*.47+ch*.7) +
                    .10*std::sin(u*.16+v*.21+p) + .07*std::cos(u*.07-v*.09+ch);
                c.features_dc.push_back(float((color-.5)/C0));
            }
        }
    }
    c.num = (int64_t)c.opacities.size();
    c.features_sh.assign((size_t)c.num*c.coeffs()*3, 0);
    return c;
}
spirula::SplatCloud initial_scene(const spirula::SplatCloud& truth) {
    auto c = truth;
    std::mt19937 rng(Seed);
    for (float& value : c.features_dc) value = .92f*value + .025f;
    for (float& value : c.means)
        value += (float(rng() & 0xffff)/65535.0f-.5f)*.001f;
    return c;
}
void install_world(const spirula::SplatCloud& c) {
    engine_reset();
    set_data_3dgs(c.num, tensor(c.means,{c.num,3}), tensor(c.quats,{c.num,4}),
        tensor(c.scales,{c.num,3}), tensor(c.opacities,{c.num,1}),
        tensor(c.features_dc,{c.num,3}), tensor(c.features_sh,{c.num,c.coeffs(),3}),0);
}
std::vector<float> render(const Matrix& camera) {
    const std::vector<float> view(camera.begin(),camera.end());
    const std::vector<float> intr{Focal,Focal,W*.5f,H*.5f};
    const std::vector<float> dist(kCameraDistortionParams,0);
    set_camera_params(W,H,"PINHOLE","NONE",tensor(view,{1,4,4}),tensor(intr,{1,4}),
                      tensor(dist,{1,kCameraDistortionParams}));
    forward_3dgs("3dgs",0,false,false,0);
    backend::device_synchronize();
    std::vector<float> rgb((size_t)W*H*3);
    engine_copy_render_to_host(tensor(rgb,{1,H,W,3}),null_tensor(),null_tensor(),null_tensor(),null_tensor());
    if (const char* error = backend::last_error()) throw std::runtime_error(error);
    for (float x : rgb) require(std::isfinite(x),"Nonfinite production render");
    return rgb;
}
std::vector<uint8_t> bytes(const std::vector<float>& rgb) {
    std::vector<uint8_t> out(rgb.size());
    for (size_t i = 0; i < rgb.size(); ++i)
        out[i] = uint8_t(std::lround(std::clamp(rgb[i],0.0f,1.0f)*255));
    return out;
}
// Only the known observation corruption is generated on the CPU. All scene
// images and all predictions come from forward_3dgs; metrics stay in EvalMetrics.
std::vector<float> injected_blur(const std::vector<float>& rgb) {
    constexpr int radius = 24; // Production support at max_sigma=8: ceil(3*8).
    std::array<double,2*radius+1> kernel{};
    double total = 0;
    for (int i = -radius; i <= radius; ++i)
        total += kernel[i+radius] = std::exp(-.5*i*i/(SoftSigma*SoftSigma));
    for (double& x : kernel) x /= total;
    std::vector<float> tmp(rgb.size()), out(rgb.size());
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) for (int ch = 0; ch < 3; ++ch) {
        double value = 0, support = 0;
        for (int k = -radius; k <= radius; ++k) {
            if (x+k < 0 || x+k >= W) continue;
            value += kernel[k+radius]*rgb[3*(y*W+x+k)+ch];
            support += kernel[k+radius];
        }
        tmp[3*(y*W+x)+ch] = float(value/support);
    }
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) for (int ch = 0; ch < 3; ++ch) {
        double value = 0, support = 0;
        for (int k = -radius; k <= radius; ++k) {
            if (y+k < 0 || y+k >= H) continue;
            value += kernel[k+radius]*tmp[3*((y+k)*W+x)+ch];
            support += kernel[k+radius];
        }
        out[3*(y*W+x)+ch] = float(value/support);
    }
    return out;
}
void png(const fs::path& path, const std::vector<uint8_t>& rgb) {
    fs::create_directories(path.parent_path());
    require(stbi_write_png(path.string().c_str(),W,H,3,rgb.data(),3*W)!=0,
            "Cannot write fixture PNG " + path.string());
}
struct Arm {
    const char* name;
    bool blur=false, pose=false, p1=false, p2=false, single=false, duplicate=false, frozen=false;
};
const std::vector<Arm> Arms = {
    {"clean"}, {"identity",false,false,false,false,false,true},
    {"blur_off",true}, {"blur_on",true,false,true},
    {"pose_off",false,true}, {"pose_on",false,true,false,true},
    {"combined_off",true,true}, {"combined_on",true,true,true,true},
    {"sharp_off",false,false,false,false,true}, {"sharp_on",false,false,true,true,true},
    {"blur_frozen_diagnostic",true,false,true,false,false,false,true}};
const Arm& arm_named(const std::string& name) {
    const auto it = std::find_if(Arms.begin(),Arms.end(),[&](const Arm& a){return name==a.name;});
    require(it!=Arms.end(),"Unknown arm: " + name);
    return *it;
}
void dataset(const fs::path& root, const std::vector<Camera>& cams,
             const std::map<std::pair<bool,int>,std::vector<float>>& gt, bool blur) {
    fs::create_directories(root/"sparse/0");
    auto cal = output(root/"sparse/0/cameras.txt");
    cal << "1 PINHOLE " << W << ' ' << H << ' ' << Focal << ' ' << Focal << ' ' << W/2 << ' ' << H/2 << '\n';
    auto images = output(root/"sparse/0/images.txt");
    for (size_t i = 0; i < cams.size(); ++i) {
        const auto& c = cams[i];
        images << i+1;
        for (double q : c.q) images << ' ' << q;
        images << ' ' << c.metadata[3] << ' ' << c.metadata[7] << ' ' << c.metadata[11]
               << " 1 " << c.key << "\n\n";
        const auto& image = gt.at({c.soft,c.view});
        png(root/"images"/c.key,bytes(blur && c.soft ? injected_blur(image) : image));
    }
    // Real native parser seed, not used as the initial splat world.
    output(root/"sparse/0/points3D.txt") << "1 0 0 3 128 128 128 0\n";
}
struct Result {
    Bands bands{};
    std::vector<Bands> views;
    double psnr = 0, seconds = 0, reprojection = 0, injected_reprojection = 0;
    std::vector<float> sigma;
    std::vector<int32_t> pose_steps,blur_steps;
    std::vector<bool> soft;
};
double reprojection(const std::vector<float>& recovered, const std::vector<Camera>& cams,
                    const spirula::SplatCloud& scene) {
    require(recovered.size()==cams.size()*16,"Correction camera summary has wrong shape");
    std::vector<double> errors;
    for (size_t c = 0; c < cams.size(); ++c) {
        if (!cams[c].soft) continue;
        const float* matrix = recovered.data()+16*c;
        for (int64_t p = 0; p < scene.num; p += 7) {
            auto project = [&](const float* v) {
                std::array<double,3> x{};
                for (int r = 0; r < 3; ++r) {
                    x[r] = v[4*r+3];
                    for (int k = 0; k < 3; ++k) x[r] += v[4*r+k]*scene.means[3*p+k];
                }
                return std::array<double,3>{Focal*x[0]/x[2]+W*.5,Focal*x[1]/x[2]+H*.5,x[2]};
            };
            const auto truth = project(cams[c].truth.data()), pred = project(matrix);
            if (truth[2] <= 0 || truth[0] < 8 || truth[0] >= W-8 || truth[1] < 8 || truth[1] >= H-8) continue;
            require(pred[2]>0 && std::isfinite(pred[0]) && std::isfinite(pred[1]),"Invalid recovered projection");
            errors.push_back(std::hypot(pred[0]-truth[0],pred[1]-truth[1]));
        }
    }
    require(!errors.empty(),"No reprojection correspondences");
    const size_t mid = errors.size()/2;
    std::nth_element(errors.begin(),errors.begin()+mid,errors.end());
    const double high = errors[mid];
    if (errors.size()%2) return high;
    return .5*(high+*std::max_element(errors.begin(),errors.begin()+mid));
}
void bands_json(std::ostream& out, const Bands& bands) {
    out << '[';
    for (size_t b = 0; b < bands.size(); ++b) {
        if (b) out << ',';
        const auto& x = bands[b];
        out << "{\"valid\":" << (x.valid?"true":"false") << ",\"gain\":" << x.gain
            << ",\"correlation\":" << x.correlation << ",\"normalized_error\":" << x.normalized_error
            << ",\"support\":" << x.support << '}';
    }
    out << ']';
}
void save_result(const fs::path& path, const Arm& arm, const Result& r) {
    auto out = output(path);
    out << "{\"fixture\":\"" << Fixture << "\",\"seed\":" << Seed << ",\"steps\":" << Steps
        << ",\"arm\":\"" << arm.name << "\",\"appearance_freeze_window\":"
        << (arm.frozen?"[0.05,0.60]":"null")
        << ",\"band_order\":[\"sigma1-2\",\"sigma2-4\",\"sigma4-8\",\"sigma8-16\"],\"bands\":";
    bands_json(out,r.bands);
    out << ",\"views\":[";
    for (size_t v = 0; v < r.views.size(); ++v) { if (v) out << ','; bands_json(out,r.views[v]); }
    out << "],\"psnr\":" << r.psnr << ",\"training_seconds\":" << r.seconds
        << ",\"median_reprojection_px\":" << r.reprojection
        << ",\"injected_median_reprojection_px\":" << r.injected_reprojection << ",\"sigma\":";
    array(out,r.sigma); out << ",\"pose_steps\":"; array(out,r.pose_steps);
    out << ",\"blur_steps\":"; array(out,r.blur_steps);
    out << ",\"soft\":[";
    for (size_t i = 0; i < r.soft.size(); ++i) { if (i) out << ','; out << (r.soft[i]?"true":"false"); }
    out << "]}\n";
}
Result load_result(const fs::path& path, const Arm& arm) {
    const auto j = json_parse_file(path.string());
    require(j.find("fixture") && j.find("fixture")->as_string()==Fixture &&
        j.find("arm") && j.find("arm")->as_string()==arm.name &&
        j.get_double("seed",-1)==Seed && j.get_double("steps",-1)==Steps,
        "Incompatible synthetic reference; use a new scratch directory");
    Result r;
    const auto* bands = j.find("bands");
    require(bands && bands->arr.size()==4,"Invalid saved band metrics");
    for (size_t b = 0; b < 4; ++b) {
        const auto& v = bands->arr[b];
        r.bands[b] = {v.find("valid") && v.find("valid")->as_bool(),
            v.get_double("gain",0),v.get_double("correlation",0),v.get_double("normalized_error",0),
            (int64_t)v.get_double("support",0)};
        if (!r.bands[b].valid) throw Invalid("Invalid cached native band metric");
    }
    r.psnr=j.get_double("psnr",0); r.seconds=j.get_double("training_seconds",0);
    r.reprojection=j.get_double("median_reprojection_px",0);
    r.injected_reprojection=j.get_double("injected_median_reprojection_px",0);
    for (const char* name : {"sigma","soft","pose_steps","blur_steps"}) {
        const auto* a=j.find(name); require(a && a->is_array(),"Missing correction summary");
        for (const auto& v : a->arr) {
            if (std::string(name)=="sigma") r.sigma.push_back(float(v.as_double()));
            else if (std::string(name)=="soft") r.soft.push_back(v.as_bool());
            else if (std::string(name)=="pose_steps") r.pose_steps.push_back((int32_t)v.as_int());
            else r.blur_steps.push_back((int32_t)v.as_int());
        }
    }
    return r;
}

Result train(const Arm& arm, const fs::path& root, const spirula::SplatCloud& initial,
             const spirula::SplatCloud& truth,
             const std::map<std::pair<bool,int>,std::vector<float>>& gt, double& spent) {
    const auto cams = cameras(arm.single,arm.duplicate,arm.pose);
    const fs::path work = root/arm.name;
    dataset(work/"dataset",cams,gt,arm.blur);
    spirula::TrainerSession session;
    auto& cfg = session.cfg;
    cfg.data=(work/"dataset").string(); cfg.data_format="colmap";
    cfg.seed_pointcloud="sparse"; cfg.random_init="never";
    cfg.scene_center="none"; cfg.auto_scale_poses=false; cfg.exif_orientation="none";
    cfg.load_masks=cfg.load_normals=cfg.load_depths=false;
    cfg.eval_mode="all"; cfg.eval_lpips=false; cfg.disable_viewer=true;
    cfg.steps_per_save=0; cfg.num_iterations=Steps; cfg.sampling_seed=Seed;
    cfg.max_batch_per_epoch=800; cfg.max_train_batch_size=1;
    cfg.cache_images="cpu"; cfg.view_sampling="uniform";
    cfg.sh_degree=0; cfg.sb_lobes=0; cfg.primitive="3dgs";
    cfg.cap_max=(int)initial.num; cfg.progressive_resolution=false;
    cfg.progressive_splat_budget=false;
    // The initial world is deliberately close, not converged. Keep all scene
    // and appearance parameters trainable; remove only stochastic densification
    // and geometry regularizers from this controlled photometric experiment.
    cfg.refine_start_iter=Steps+1; cfg.refine_stop_iter=0; cfg.refine_stop_num_iter=0;
    cfg.noise_lr=cfg.noise_lr_final=0; cfg.viewer_kernel_fraction=0;
    cfg.opacity_reg=cfg.scale_reg=cfg.erank_reg=cfg.dc_reg=cfg.sh_reg=0;
    cfg.quat_norm_reg=cfg.normal_reg_weight=cfg.normal_supervision_weight=0;
    cfg.rgb_distortion_reg=cfg.depth_distortion_reg=cfg.normal_distortion_reg=0;
    cfg.perceptual_loss="ssim";
    cfg.use_bilateral_grid=true; cfg.bilagrid_type="ppisp";
    cfg.bilagrid_shape={16,16,8}; cfg.use_ppisp=true; cfg.ppisp_param_type="no_crf_no_vig";
    cfg.observation_blur=arm.p1?"gaussian":"off"; cfg.observation_blur_max_sigma=8;
    cfg.pose_refinement=arm.p2?"image":"off";
    // Six spatially spread sharp cameras fix the mixed-source gauge; single
    // sharp uses the production automatic three-camera gauge, leaving 3 free.
    cfg.pose_anchor_groups=arm.p2 && !arm.single ? "sharp" : "";
    session.out_dir_override=(work/"run").string();
    session.log_fn=[](const std::string&){};
    session.check_config(); session.load_dataset();
    require(session.post.n_post==(int64_t)cams.size() && session.ds.image_keys.size()==cams.size(),
        "Fixture parser changed physical/post camera counts");
    for (size_t i = 0; i < cams.size(); ++i) {
        require(session.ds.image_keys[i]==cams[i].key,"Unexpected canonical camera ordering");
        for (int k = 0; k < 16; ++k)
            require(std::abs(session.post.viewmats[16*i+k]-cams[i].metadata[k])<2e-5,
                "Fixture cameras were transformed out of the canonical GT frame");
    }
    session.setup_engine(&initial);
    require(session.st.ppisp_init && session.st.bilagrid_rgb_init,"Production appearance did not initialize");
    const auto begin=Clock::now();
    const auto appearance=cfg;
    {
        std::lock_guard<std::mutex> lock(session.engine_mutex);
        for (int step=0; step<Steps; ++step) {
            const double elapsed=std::chrono::duration<double>(Clock::now()-begin).count();
            if (spent+elapsed>=600) {
                spent+=elapsed;
                throw Budget("Ten-minute total training budget exhausted; no schedule was extended");
            }
            if (arm.frozen) {
                const bool frozen=step>=int(.05*Steps) && step<int(.60*Steps);
                cfg.ppisp_adagrad_lr=frozen?0:appearance.ppisp_adagrad_lr;
                cfg.bilagrid_adagrad_lr=frozen?0:appearance.bilagrid_adagrad_lr;
                cfg.ppisp_lr=frozen?0:appearance.ppisp_lr;
                cfg.ppisp_lr_final=frozen?std::optional<float>(0.0f):appearance.ppisp_lr_final;
                cfg.bilagrid_lr=frozen?0:appearance.bilagrid_lr;
                cfg.bilagrid_lr_final=frozen?std::optional<float>(0.0f):appearance.bilagrid_lr_final;
            }
            for (const auto& loss : session.train_step(step))
                require(std::isfinite(loss.second),"Nonfinite training value: "+loss.first);
        }
    }
    backend::device_synchronize();
    Result r;
    r.seconds=std::chrono::duration<double>(Clock::now()-begin).count(); spent+=r.seconds;
    const auto correction=engine_correction_summary();
    r.sigma=correction.sigma; r.pose_steps=correction.pose_steps; r.blur_steps=correction.blur_steps;
    for (const auto& c : cams) r.soft.push_back(c.soft);
    if (arm.p1) {
        require(r.sigma.size()==cams.size() && r.blur_steps.size()==cams.size(),"Missing blur correction summary");
        for (size_t i=0;i<cams.size();++i)
            require(std::isfinite(r.sigma[i]) && r.sigma[i]>=0 && r.blur_steps[i]>0,"Blur row was never trained or invalid");
    }
    if (arm.p2) {
        require(r.pose_steps.size()==cams.size(),"Missing pose update counts");
        require(std::count_if(r.pose_steps.begin(),r.pose_steps.end(),[](int n){return n>0;})>0,
                "All pose rows anchored/unobserved: confounded zero-update baseline");
        if (!arm.single) for (size_t i=0;i<cams.size();++i)
            require(cams[i].soft?r.pose_steps[i]>0:r.pose_steps[i]==0,"Unexpected sharp anchors or untrained soft pose row");
        if (!arm.single) r.reprojection=reprojection(correction.refined_viewmats,cams,truth);
    }
    if (arm.pose) {
        std::vector<float> metadata;
        for (const auto& c:cams) metadata.insert(metadata.end(),c.metadata.begin(),c.metadata.end());
        r.injected_reprojection=reprojection(metadata,cams,truth);
        if (r.injected_reprojection<=.5) throw Invalid("SE(3) injection does not discriminate the 0.5px gate");
    }
    // Evaluate the latent scene at immutable known cameras; no optimized camera,
    // fitted color correction, learned observation blur or GT substitution.
    for (bool soft : {false,true}) {
        if (arm.single && soft) continue;
        for (int view=0;view<6;++view) {
            const auto c=std::find_if(cams.begin(),cams.end(),[&](const Camera& x){return x.soft==soft && x.view==view;});
            const auto pred=render(c->truth);
            const auto& target=gt.at({soft,view});
            const auto target_bytes=bytes(target), pred_bytes=bytes(pred);
            auto bands=spirula::image_band_metrics(target_bytes.data(),pred_bytes.data(),H,W);
            for (size_t b=0;b<4;++b) {
                if (!bands[b].valid) throw Invalid("Native metric has insufficient texture/support");
                auto& mean=r.bands[b]; mean.valid=true;
                mean.gain+=bands[b].gain; mean.correlation+=bands[b].correlation;
                mean.normalized_error+=bands[b].normalized_error; mean.support+=bands[b].support;
            }
            r.views.push_back(bands);
            std::vector<float> canonical_target(target_bytes.size());
            for (size_t i=0;i<target_bytes.size();++i) canonical_target[i]=target_bytes[i]/255.0f;
            const double psnr=spirula::image_psnr(canonical_target.data(),pred.data(),(int64_t)pred.size());
            require(std::isfinite(psnr),"Nonfinite PSNR"); r.psnr+=psnr;
            png(work/(std::string("prediction_")+(soft?"soft_":"sharp_")+std::to_string(view)+".png"),pred_bytes);
        }
    }
    for (auto& b:r.bands) {
        b.gain/=r.views.size(); b.correlation/=r.views.size(); b.normalized_error/=r.views.size();
    }
    r.psnr/=r.views.size();
    save_result(root/(std::string(arm.name)+".json"),arm,r);
    engine_reset();
    return r;
}
struct Gate { std::string name,status; double actual,limit; };
void gate(std::vector<Gate>& gates, const std::string& name, bool pass, double actual, double limit,
          const char* failure="VALID_NEGATIVE") {
    gates.push_back({name,pass?"PASS":failure,actual,limit});
}
bool blur_pass(const Result& clean,const Result& on) {
    for (int b:{1,2}) if (on.bands[b].gain<.95*clean.bands[b].gain ||
        on.bands[b].correlation<.95*clean.bands[b].correlation ||
        on.bands[b].normalized_error>1.10*clean.bands[b].normalized_error) return false;
    if (on.sigma.size()!=on.soft.size()) return false;
    for (size_t i=0;i<on.sigma.size();++i)
        if (on.soft[i]?std::abs(on.sigma[i]-SoftSigma)>.2*SoftSigma:on.sigma[i]>.5) return false;
    return true;
}
bool blur_gates(std::vector<Gate>& gates,const Result& clean,const Result& off,const Result& on,
                const std::string& prefix) {
    bool discriminating=false;
    for (int b:{1,2}) discriminating=discriminating || off.bands[b].gain<.95*clean.bands[b].gain ||
        off.bands[b].correlation<.95*clean.bands[b].correlation ||
        off.bands[b].normalized_error>1.10*clean.bands[b].normalized_error;
    gate(gates,prefix+"/off_discriminating",discriminating,discriminating?1:0,1,"INVALID");
    for (int b:{1,2}) {
        const auto tag=prefix+"/band"+std::to_string(b);
        gate(gates,tag+"/gain",on.bands[b].gain>=.95*clean.bands[b].gain,on.bands[b].gain,.95*clean.bands[b].gain);
        gate(gates,tag+"/correlation",on.bands[b].correlation>=.95*clean.bands[b].correlation,on.bands[b].correlation,.95*clean.bands[b].correlation);
        gate(gates,tag+"/error",on.bands[b].normalized_error<=1.10*clean.bands[b].normalized_error,on.bands[b].normalized_error,1.10*clean.bands[b].normalized_error);
    }
    require(on.sigma.size()==on.soft.size(),"Missing sigma rows for gate");
    for (size_t i=0;i<on.sigma.size();++i) {
        const double actual=on.soft[i]?std::abs(on.sigma[i]-SoftSigma):on.sigma[i];
        const double limit=on.soft[i]?.2*SoftSigma:.5;
        gate(gates,prefix+"/sigma_row"+std::to_string(i),actual<=limit,actual,limit);
    }
    return discriminating;
}
void write_gates(const fs::path& root,const std::string& status,const std::string& selected,
                 const std::vector<Gate>& gates,double spent,const std::string& error="") {
    auto out=output(root/"gates.json");
    out << "{\"fixture\":\"" << Fixture << "\",\"status\":"; quote(out,status);
    out << ",\"selection\":"; quote(out,selected);
    out << ",\"training_seconds_this_invocation\":" << spent << ",\"error\":";quote(out,error);
    out << ",\"gates\":[";
    for (size_t i=0;i<gates.size();++i) {
        if(i)out<<','; const auto& g=gates[i];
        out << "{\"name\":"; quote(out,g.name);out<<",\"status\":";quote(out,g.status);
        out << ",\"measured\":" << g.actual << ",\"threshold\":" << g.limit << '}';
        std::printf("%s %s measured=%.9g threshold=%.9g\n",g.status.c_str(),g.name.c_str(),g.actual,g.limit);
    }
    out << "]}\n";
}
} // namespace

int main(int argc,char** argv) {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    fs::path root; std::string selected="all";
    std::vector<Gate> gates; double spent=0;
    try {
        for(int i=1;i<argc;++i) {
            const std::string flag=argv[i];
            if(flag=="--scratch" && i+1<argc) root=fs::absolute(argv[++i]);
            else if(flag=="--arm" && i+1<argc) selected=argv[++i];
            else throw std::runtime_error("Usage: source_detail_synthetic --scratch <local-directory> [--arm <name>]");
        }
        require(!root.empty(),"Caller-provided --scratch is required");
        require(root.generic_string().rfind("//",0)!=0,"Network scratch is not supported");
        if(selected!="all") (void)arm_named(selected);
        fs::create_directories(root);
        const auto truth=scene(), initial=initial_scene(truth);
        install_world(truth);
        std::map<std::pair<bool,int>,std::vector<float>> gt;
        for(const auto& c:cameras(false,false,false)) {
            gt[{c.soft,c.view}]=render(c.truth);
            png(root/"groundtruth"/c.key,bytes(gt.at({c.soft,c.view})));
        }
        engine_reset();
        std::map<std::string,Result> results;
        auto obtain=[&](const std::string& name)->const Result& {
            auto it=results.find(name); if(it!=results.end())return it->second;
            const auto& arm=arm_named(name);
            const bool fresh=selected=="all" || selected==name;
            const auto path=root/(name+".json");
            auto r=!fresh && fs::exists(path)?load_result(path,arm):train(arm,root,initial,truth,gt,spent);
            if (name=="clean") for (int b:{1,2})
                if (r.bands[b].gain<=0 || r.bands[b].correlation<=0)
                    throw Invalid("Clean reference has no positive recovered band signal");
            return results.emplace(name,std::move(r)).first->second;
        };
        const bool all=selected=="all";
        if(all || selected=="clean") {
            const auto& clean=obtain("clean");
            for(int b:{1,2}) gate(gates,"clean/positive_band"+std::to_string(b),
                clean.bands[b].gain>0 && clean.bands[b].correlation>0,
                std::min(clean.bands[b].gain,clean.bands[b].correlation),0,"INVALID");
        }
        if(all || selected=="identity") {
            const auto& clean=obtain("clean"); const auto& identity=obtain("identity");
            for(int b:{1,2})gate(gates,"identity/band"+std::to_string(b),
                std::abs(identity.bands[b].gain-clean.bands[b].gain)<=.01,
                std::abs(identity.bands[b].gain-clean.bands[b].gain),.01);
        }
        if(all || selected=="blur_off" || selected=="blur_on" || selected=="blur_frozen_diagnostic") {
            const auto& clean=obtain("clean"); const auto& off=obtain("blur_off");const auto& on=obtain("blur_on");
            const bool discriminating=blur_gates(gates,clean,off,on,"blur");
            if(discriminating && !blur_pass(clean,on)) {
                // Exactly one predeclared diagnostic, only following a failed
                // trainable-appearance blur gate; never substitutes for that gate.
                const auto& frozen=obtain("blur_frozen_diagnostic");
                blur_gates(gates,clean,off,frozen,"frozen_appearance_diagnostic");
                std::printf("APPEARANCE_SCHEDULE_FIX_SUPPORTED=%s\n",blur_pass(clean,frozen)?"true":"false");
                gates.push_back({"appearance_schedule_fix_supported","REPORT",blur_pass(clean,frozen)?1.0:0.0,1});
            } else if(selected=="blur_frozen_diagnostic") {
                throw Invalid("Frozen diagnostic is permitted only when the trainable appearance blur gate fails");
            }
        }
        if(all || selected=="pose_off" || selected=="pose_on") {
            const auto& clean=obtain("clean"); const auto& off=obtain("pose_off");const auto& on=obtain("pose_on");
            gate(gates,"pose/off_discriminating",off.injected_reprojection>.5,off.injected_reprojection,.5,"INVALID");
            gate(gates,"pose/reprojection",on.reprojection<.5,on.reprojection,.5);
            for(int b=0;b<4;++b)gate(gates,"pose/band"+std::to_string(b)+"/gain",
                on.bands[b].gain>=.95*clean.bands[b].gain,on.bands[b].gain,.95*clean.bands[b].gain);
        }
        if(all || selected=="combined_off" || selected=="combined_on") {
            const auto& off=obtain("combined_off");const auto& on=obtain("combined_on");
            for(int b=0;b<4;++b) {
                const auto tag="combined/band"+std::to_string(b);
                gate(gates,tag+"/gain",on.bands[b].gain>off.bands[b].gain,on.bands[b].gain,off.bands[b].gain);
                gate(gates,tag+"/correlation",on.bands[b].correlation>off.bands[b].correlation,on.bands[b].correlation,off.bands[b].correlation);
                gate(gates,tag+"/error",on.bands[b].normalized_error<off.bands[b].normalized_error,on.bands[b].normalized_error,off.bands[b].normalized_error);
            }
        }
        if(all || selected=="sharp_off" || selected=="sharp_on") {
            const auto& off=obtain("sharp_off");const auto& on=obtain("sharp_on");
            for(int b=0;b<4;++b) {
                const auto tag="sharp/band"+std::to_string(b);
                gate(gates,tag+"/gain",std::abs(on.bands[b].gain-off.bands[b].gain)<=.02,std::abs(on.bands[b].gain-off.bands[b].gain),.02);
                gate(gates,tag+"/correlation",std::abs(on.bands[b].correlation-off.bands[b].correlation)<=.02,std::abs(on.bands[b].correlation-off.bands[b].correlation),.02);
                gate(gates,tag+"/error",on.bands[b].normalized_error<=1.05*off.bands[b].normalized_error,on.bands[b].normalized_error,1.05*off.bands[b].normalized_error);
            }
            gate(gates,"sharp/psnr",on.psnr-off.psnr>=-.1,on.psnr-off.psnr,-.1);
            for(size_t i=0;i<on.sigma.size();++i)gate(gates,"sharp/sigma_row"+std::to_string(i),on.sigma[i]<=.5,on.sigma[i],.5);
        }
        std::string status="PASS"; int exit=0;
        for(const auto& g:gates)if(g.status=="VALID_NEGATIVE"){status="VALID_NEGATIVE";exit=3;}
        for(const auto& g:gates)if(g.status=="INVALID"){status="INVALID";exit=2;}
        write_gates(root,status,selected,gates,spent);
        std::printf("%s: %s; %.3fs training\n",status.c_str(),selected.c_str(),spent);
        return exit;
    } catch(const std::exception& e) {
        engine_reset();
        const bool invalid=dynamic_cast<const Invalid*>(&e)!=nullptr;
        const bool budget=dynamic_cast<const Budget*>(&e)!=nullptr;
        const std::string status=invalid?"INVALID":budget?"BUDGET_EXCEEDED":"IMPLEMENTATION_FAILURE";
        if(!root.empty()) { try {write_gates(root,status,selected,gates,spent,e.what());} catch(...){} }
        std::fprintf(stderr,"%s: %s\n",status.c_str(),e.what());
        return invalid?2:budget?4:1;
    }
}
