// Native Vulkan camera-gradient checks. No reference dumps or second renderer.
#include <backend/tests/ScreenRows.h>
#include <data/CameraMath.h>
#include <kernels/projection/ProjectionFwd.cuh>
#include <kernels/projection/ProjectionPackedFwd.cuh>
#include <kernels/projection/ProjectionBwd.cuh>
#include <kernels/projection/ProjectionBwdQuantGrad.cuh>
#include <kernels/optim/FusedProjectionBwdOptim.cuh>
#include <kernels/tile/IntersectTile.cuh>
#include <kernels/raster/RasterizationEval3DFwd.cuh>
#include <kernels/raster/RasterizationEval3DBwd.cuh>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
using backend::MemcpyKind;
constexpr int64_t N = 1, C = 2;
constexpr uint32_t W = 8, H = 8;
constexpr int K = 3;  // degree-one SH: nonzero camera-dependent colour
constexpr int channels[] = {3, 4, 3, 1, 3, 3 * K};
using Matrix = std::array<double, 16>;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
void finish() {
    backend::device_synchronize();
    if (const char* error = backend::last_error()) throw std::runtime_error(error);
}
TorchTensorView tv(const void* p, std::vector<int64_t> shape) {
    return {(uint64_t)p, 4u, std::move(shape)};
}
std::vector<float> download(const float* p, int64_t n) {
    std::vector<float> h(n);
    if (n) backend::memcpy_sync(h.data(), p, n * sizeof(float), MemcpyKind::DeviceToHost);
    return h;
}
// Test-owned allocations survive the pool's forward/backward phase aliases.
struct Memory {
    std::vector<void*> pointers;
    ~Memory() { for (void* p : pointers) backend::device_free(p); }
    template<class T> T* put(const std::vector<T>& h) {
        auto* p = (T*)backend::device_malloc(h.size() * sizeof(T));
        require(p != nullptr, "device allocation failed");
        pointers.push_back(p);
        backend::memcpy_sync(p, h.data(), h.size() * sizeof(T), MemcpyKind::HostToDevice);
        return p;
    }
    float* zeros(int64_t n) { return put(std::vector<float>(n, 0)); }
    std::vector<DeviceTensorFloatND> world() {
        std::vector<DeviceTensorFloatND> out;
        for (int ch : channels) out.emplace_back(tv(zeros(N * ch), {N, ch, 1}));
        return out;
    }
};
struct Output { std::string name; std::vector<float> values; };
void capture(std::vector<Output>& outputs, const char* prefix,
             const std::vector<DeviceTensorFloatND>& tensors) {
    constexpr const char* names[] = {"mean","quat","scale","opacity","dc","sh"};
    for (size_t i = 0; i < tensors.size(); ++i)
        outputs.push_back({std::string(prefix)+"."+names[i],
                          download(tensors[i].data_ptr(),tensors[i].numel())});
}
bool bitwise(const std::vector<float>& a, const std::vector<float>& b,
             const char* label) {
    require(a.size() == b.size(), "bitwise comparison shape mismatch");
    for (size_t i = 0; i < a.size(); ++i) {
        uint32_t abits, bbits;
        std::memcpy(&abits,&a[i],sizeof(abits));
        std::memcpy(&bbits,&b[i],sizeof(bbits));
        if (abits != bbits) {
            std::fprintf(stderr,"  %s[%zu]: lhs=%.9g (0x%08x), rhs=%.9g (0x%08x)\n",
                         label,i,a[i],abits,b[i],bbits);
            return false;
        }
    }
    return true;
}
void relative(const std::vector<float>& a, const std::vector<float>& b) {
    require(a.size() == b.size(), "camera gradient shape mismatch");
    double error = 0, scale = 0;
    for (size_t i = 0; i < a.size(); ++i) {
        require(std::isfinite(a[i]) && std::isfinite(b[i]), "nonfinite camera gradient");
        error += (double(a[i]) - b[i]) * (double(a[i]) - b[i]);
        scale += double(a[i]) * a[i];
    }
    require(scale > 1e-12 && std::sqrt(error / scale) <= 1e-4,
            "camera gradient relative error exceeds 1e-4 vs plain");
}
Matrix multiply(const Matrix& a, const Matrix& b) {
    Matrix out{};
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            for (int k = 0; k < 4; ++k) out[4*r+c] += a[4*r+k] * b[4*k+c];
    return out;
}
Matrix identity() { return {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1}; }
Matrix generator(int axis) {
    Matrix g{};
    if (axis >= 3) g[4*(axis-3)+3] = 1;
    else {
        const int a = (axis+1)%3, b = (axis+2)%3;
        g[4*a+b] = -1; g[4*b+a] = 1;
    }
    return g;
}
// Each finite-difference direction is an exact one-axis SE(3) exponential.
Matrix exponential(int axis, double h) {
    Matrix e = identity();
    if (axis >= 3) e[4*(axis-3)+3] = h;
    else {
        const int a = (axis+1)%3, b = (axis+2)%3;
        e[4*a+a] = e[4*b+b] = std::cos(h);
        e[4*a+b] = -std::sin(h); e[4*b+a] = std::sin(h);
    }
    return e;
}
struct Case {
    const char* name;
    int primitive;
    bool packed, fisheye, split, depth;
    bool color_only = false;
};
struct Fixture {
    Memory memory;
    Case cfg;
    std::array<Matrix, C> base;
    std::vector<DeviceTensorFloatND> splats;
    float *views, *intrinsics;
    DeviceVector<float> radii;
    std::vector<float> weights;
    Fixture(Case c) : cfg(c) {
        base[0] = identity();
        base[0][3] = cfg.color_only ? -.8 : -.13;
        base[0][7] = cfg.color_only ? .5 : .07;
        base[1] = multiply(exponential(1, .16), base[0]);
        base[1][3] += .22; base[1][7] -= .11;
        if (cfg.split) {
            // Two virtual faces of ONE physical image, using production axes.
            const double* axes = camhost::fisheye_face_axes();
            for (int face = 0; face < C; ++face) {
                Matrix f = identity();
                for (int r = 0; r < 3; ++r)
                    for (int k = 0; k < 3; ++k) f[4*r+k] = axes[9*face+3*r+k];
                base[face] = multiply(f, base[0]);
            }
        }
        const std::vector<std::vector<float>> h = {
            {cfg.split ? 2.8f : 1.3f,-.21f,3.4f}, {.94f,.13f,-.17f,.09f},
            {-.55f,-.91f,-1.22f}, {.8f}, {.9f,.7f,1.1f},
            {.21f,-.13f,.17f, -.19f,.23f,.11f, .16f,.09f,-.22f}};
        for (int i = 0; i < 6; ++i)
            splats.emplace_back(tv(memory.put(h[i]), {N, channels[i], 1}));
        views = memory.zeros(C * 16);
        intrinsics = memory.put(cfg.split
            ? std::vector<float>{2.1f,2.1f,3.8f,4.1f, 2.1f,2.1f,4.2f,3.7f}
            : std::vector<float>{3.2f,3.4f,3.8f,4.1f, 3.4f,3.1f,4.2f,3.7f});
        radii = DeviceVector<float>(tv(memory.zeros(N), {N,1}));
        weights.resize(C * H * W * 3);
        for (size_t i = 0; i < weights.size(); ++i)
            weights[i] = .2f + .13f * std::sin(float(i) * .37f);
        install(base);
    }
    const char* camera() const { return cfg.fisheye ? "FISHEYE" : "PINHOLE"; }
    TorchTensorView vm() const { return tv(views, {C,4,4}); }
    TorchTensorView intr() const { return tv(intrinsics, {C,4}); }
    void install(const std::array<Matrix, C>& m) {
        std::vector<float> h;
        for (const auto& row : m) for (double v : row) h.push_back(float(v));
        backend::memcpy_sync(views, h.data(), h.size()*4, MemcpyKind::HostToDevice);
    }
    struct Projection {
        DeviceVector<int32_t> cameras, gaussians;
        DeviceTensor2D<uint2> aabb;
        DeviceTensorFloatND depths;
        std::vector<DeviceTensorFloatND> screen;
        int64_t count = 0;
    };
    Projection project() {
        radii.zero();
        Projection p;
        if (cfg.packed) {
            auto fn = cfg.primitive == 2 ? projection_3dgut_packed_forward :
                cfg.primitive == 1 ? projection_mip_packed_forward : projection_3dgs_packed_forward;
            auto out = fn(N, ColorBasis{1,0}, splats, vm(), intr(), W,H,camera(),"NONE",
                          TorchTensorView{},radii,std::nullopt,std::nullopt,K,32,0);
            p.cameras = std::get<0>(out); p.gaussians = std::get<1>(out);
            const auto aabb = std::get<2>(out);
            p.aabb = DeviceTensor2D<uint2>(tv(aabb.data_ptr(), {aabb.size(),1,2}));
            p.depths = DeviceTensorFloatND(std::get<3>(out));
            p.screen = std::get<4>(out); p.count = p.cameras.size();
        } else {
            auto fn = cfg.primitive == 2 ? projection_3dgut_forward :
                cfg.primitive == 1 ? projection_mip_forward : projection_3dgs_forward;
            auto out = fn(N,ColorBasis{1,0},splats,vm(),intr(),W,H,camera(),"NONE",
                          TorchTensorView{},radii,std::nullopt,std::nullopt,K,32,0);
            p.aabb = std::get<0>(out); p.depths = DeviceTensorFloatND(std::get<1>(out));
            p.screen = std::get<2>(out); p.count = C*N;
        }
        finish(); require(p.count == C*N, "fixture must intersect both cameras/faces");
        return p;
    }
    auto render(Projection& p) {
        int macro = kMacroLog2Default;
        auto ids = cfg.packed ? &p.cameras : nullptr;
        auto [isects, flatten_ids, offsets] = do_intersect_tile_generic(
            p.aabb,p.depths,ellipse_view(p.screen,true),C,intr(),W,H,ids,nullptr,macro);
        auto out = rasterize_to_pixels_3dgut_fwd(N,splats,p.screen,p.gaussians,vm(),intr(),
            camera(),"NONE",TorchTensorView{},p.aabb,W,H,offsets,flatten_ids,macro,
            DistortionType::None,false,cfg.depth,SplatScoreRender{});
        finish();
        return std::make_tuple(out,flatten_ids,offsets);
    }
    std::vector<float> screen_weights(const Projection& p, int only_camera = -1) {
        const int stride = cfg.primitive == 2 ? SCRG_STRIDE : SCR2_STRIDE;
        std::vector<float> h(p.count * stride,0);
        for (int64_t i = 0; i < p.count; ++i) {
            // N=1 and both cameras intersect: packed/unpacked rows are camera ordered.
            if (only_camera >= 0 && i != only_camera) continue;
            if (cfg.primitive != 2) {
                h[i*stride+SCR2_XY] = .17f; h[i*stride+SCR2_XY+1] = -.11f;
                h[i*stride+SCR2_DEPTH] = .09f;
                for (int k = 0; k < 3; ++k) h[i*stride+SCR2_CONIC+k] = .013f*(k+1);
            } else for (int k = 0; k < 3; ++k) h[i*stride+SCRG_SCALE+k] = .03f*(k+1);
            h[i*stride+(cfg.primitive == 2 ? SCRG_OPAC : SCR2_OPAC)] = .07f;
            if (cfg.color_only)
                std::fill(h.begin()+i*stride,h.begin()+(i+1)*stride,0.f);
            for (int k = 0; k < 3; ++k)
                h[i*stride+(cfg.primitive == 2 ? SCRG_RGB : SCR2_RGB)+k] = .19f*(k+1)*(i+1);
        }
        return h;
    }
    double objective() {
        auto p = project();
        if (cfg.primitive != 2) {
            const auto h = download(p.screen[0].data_ptr(),p.screen[0].numel());
            const auto w = screen_weights(p);
            double sum = 0; for (size_t i = 0; i < h.size(); ++i) sum += double(h[i])*w[i];
            return sum;
        }
        auto [rendered,ids,offsets] = render(p);
        auto rgb = download((float*)std::get<0>(std::get<0>(rendered)).data_ptr(),weights.size());
        double sum = 0; for (size_t i = 0; i < rgb.size(); ++i) sum += double(rgb[i])*weights[i];
        if (cfg.depth) {
            auto depth = download(std::get<1>(std::get<0>(rendered)).data_ptr(),C*H*W);
            for (float v : depth) sum += .031 * v;
        }
        return sum;
    }
};

struct Result { std::vector<float> camera; std::vector<Output> existing; };
bool same_existing(const char* case_name, int path, const char* comparison,
                   const Result& a, const Result& b) {
    require(a.existing.size()==b.existing.size(),"existing output count mismatch");
    for (size_t i=0;i<a.existing.size();++i) {
        require(a.existing[i].name==b.existing[i].name,"existing output name mismatch");
        if (!bitwise(a.existing[i].values,b.existing[i].values,a.existing[i].name.c_str())) {
            std::fprintf(stderr,"  case=\"%s\" path=%s comparison=%s\n",case_name,
                         path==0 ? "plain" : path==1 ? "quantgrad" : "fpbo",comparison);
            return false;
        }
    }
    return true;
}
// Compare DISABLED outputs across builds, not enabled vs disabled specializations.
// The reference must come from the pre-pose implementation on the same fixture.
void disabled_baseline(FILE* file, bool write, const char* case_name, int path,
                       const Result& result) {
    for (const auto& output:result.existing) for (size_t i=0;i<output.values.size();++i) {
        uint32_t bits;
        std::memcpy(&bits,&output.values[i],sizeof(bits));
        char expected[512], actual[512];
        const int n=std::snprintf(expected,sizeof(expected),"%s\t%d\t%s\t%zu\t%08x\n",
                                 case_name,path,output.name.c_str(),i,bits);
        require(n>0 && size_t(n)<sizeof(expected),"disabled baseline record too long");
        if (write) {
            require(std::fputs(expected,file)>=0,"cannot write disabled baseline");
        } else if (!std::fgets(actual,sizeof(actual),file) || std::strcmp(actual,expected)!=0) {
            std::fprintf(stderr,"  disabled baseline mismatch: current=%s",expected);
            throw std::runtime_error("disabled existing output differs bitwise from historical baseline");
        }
    }
}
Result backward(Fixture& f, int path, bool enabled, float seed = 0, int only_camera = -1) {
    Memory mem;
    auto p = f.project();
    std::vector<DeviceTensorFloatND> screen;
    std::vector<float> raster_camera(C*16,0);
    std::vector<Output> raster_outputs;
    if (f.cfg.primitive == 2) {
        auto [rendered,ids,offsets] = f.render(p);
        RenderOutput::TensorTuple v_render{
            DeviceTensor3D<float3>(tv(mem.put(f.weights),{C,H,W,3})),
            f.cfg.depth ? DeviceTensor3D<float>(tv(mem.put(std::vector<float>(C*H*W,.031f)),{C,H,W,1}))
                        : DeviceTensor3D<float>{}, DeviceTensor3D<float3>{}};
        auto out = rasterize_to_pixels_3dgut_bwd(N,f.splats,p.screen,p.gaussians,f.vm(),f.intr(),
            f.camera(),"NONE",TorchTensorView{},p.aabb,W,H,offsets,ids,kMacroLog2Default,
            std::get<1>(rendered),std::get<2>(rendered),std::get<0>(rendered),std::nullopt,
            DistortionType::None,DeviceTensor3D<float>{},DeviceTensor3D<float>{},DensifyAccumMode::None,
            DeviceVector<float>{},1.0f,v_render,DeviceTensor3D<float>(tv(mem.zeros(C*H*W),{C,H,W,1})),
            DeviceTensor3D<float>{},std::nullopt,0.0f,std::nullopt,std::nullopt,enabled);
        finish();
        screen = std::get<1>(out);
        capture(raster_outputs,"raster.world",std::get<0>(out));
        for (size_t i=0;i<screen.size();++i)
            raster_outputs.push_back({"raster.screen."+std::to_string(i),
                                      download(screen[i].data_ptr(),screen[i].numel())});
        if (enabled) raster_camera = download(std::get<2>(out).data_ptr(),C*16);
        else require(std::get<2>(out).data_ptr() == nullptr,"disabled raster allocated camera output");
    } else {
        auto w = f.screen_weights(p,only_camera);
        screen.emplace_back(tv(mem.put(w),{p.count,SCR2_STRIDE,1}));
    }
    auto world = mem.world();
    for (int c=0;c<C;++c) for (int k=0;k<12;++k) raster_camera[16*c+k] += seed;
    float* camera_ptr = mem.put(raster_camera);
    DeviceTensor2D<float> camera(tv(camera_ptr,{C,16,1}));
    std::vector<Output> extra;
    if (path == 0) {
        auto fn = f.cfg.primitive == 2 ? projection_3dgut_backward :
            f.cfg.primitive == 1 ? projection_mip_backward : projection_3dgs_backward;
        fn(N,ColorBasis{1,0},f.splats,f.vm(),f.intr(),W,H,f.camera(),"NONE",TorchTensorView{},
           p.cameras,p.gaussians,p.aabb,screen,world,enabled ? &camera : nullptr,
           std::nullopt,std::nullopt,K,32,0);
    } else if (path == 1) {
        GradQuantBuffers q{};
        std::vector<std::pair<void*,size_t>> quant;
        auto packed = [&](int cells,int bits) {
            auto* ptr = mem.put(std::vector<uint8_t>((cells*bits/8+3)/4*4,0));
            quant.emplace_back(ptr,(cells*bits/8+3)/4*4); return ptr;
        };
        auto bounds = [&]() {
            float* ptr = mem.zeros(2); quant.emplace_back(ptr,8); return (float2*)ptr;
        };
        q.means_packed=packed(3,16); q.means_bounds=bounds();
        q.quats_packed=packed(4,16); q.quats_bounds=bounds();
        q.scales_packed=packed(3,16); q.scales_bounds=bounds();
        q.opac_packed=packed(1,16); q.opac_bounds=bounds();
        q.dc_packed=packed(3,16); q.dc_bounds=bounds();
        q.sh_packed=packed(3*K,8); q.sh_bounds=bounds();
        auto fn = f.cfg.primitive == 2 ? projection_3dgut_backward_quantgrad :
            f.cfg.primitive == 1 ? projection_mip_backward_quantgrad : projection_3dgs_backward_quantgrad;
        fn(N,ColorBasis{1,0},f.splats,f.vm(),f.intr(),W,H,f.camera(),"NONE",TorchTensorView{},
           p.cameras,p.gaussians,p.aabb,screen,world,enabled ? &camera : nullptr,q,
           std::nullopt,std::nullopt,K,32,0);
        finish();
        constexpr const char* quant_names[] = {
            "quant.mean.packed","quant.mean.bounds","quant.quat.packed","quant.quat.bounds",
            "quant.scale.packed","quant.scale.bounds","quant.opacity.packed","quant.opacity.bounds",
            "quant.dc.packed","quant.dc.bounds","quant.sh.packed","quant.sh.bounds"};
        for (size_t i=0;i<quant.size();++i) {
            const auto [ptr,bytes] = quant[i];
            // Preserve packed bits (including padding), not decoded float values.
            extra.push_back({quant_names[i],download((float*)ptr,bytes/4)});
        }
    } else {
        auto params = mem.world(), m1 = mem.world(), m2 = mem.world();
        for (int i=0;i<6;++i) backend::memcpy_sync(params[i].data_ptr(),f.splats[i].data_ptr(),
            channels[i]*4,MemcpyKind::DeviceToDevice);
        auto fn = f.cfg.primitive == 2 ? fused_projection_bwd_optimizer_3dgut :
            f.cfg.primitive == 1 ? fused_projection_bwd_optimizer_mip : fused_projection_bwd_optimizer_3dgs;
        DeviceVector<float> score(tv(mem.zeros(N),{N,1}));
        fn(N,ColorBasis{1,0},params,f.vm(),f.intr(),W,H,f.camera(),"NONE",TorchTensorView{},
           p.cameras,p.gaussians,p.aabb,world,screen,m1,m2,std::nullopt,std::nullopt,
           std::nullopt,std::nullopt,NonShQuantState{},SplatVisitState{},ProjectiveDepthOptim{},
           enabled ? &camera : nullptr,f.radii,score,
           .001f,.002f,.003f,.004f,.005f,.006f,.007f,
           10.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f,false,false,1e-4f,int32_t(1),0);
        finish();
        capture(extra,"params",params);
        capture(extra,"adam.first",m1);
        capture(extra,"adam.second",m2);
        extra.push_back({"densify_score",download(score.data_ptr(),N)});
    }
    finish();
    Result out{download(camera_ptr,C*16),{}};
    capture(out.existing,"world",world);
    out.existing.insert(out.existing.end(),extra.begin(),extra.end());
    out.existing.insert(out.existing.end(),raster_outputs.begin(),raster_outputs.end());
    for (int c=0;c<C;++c) for(int k=12;k<16;++k)
        require(out.camera[16*c+k]==0,"camera gradient wrote homogeneous bottom row");
    if (!enabled)
        require(bitwise(out.camera,std::vector<float>(C*16,0),"disabled.camera"),
                "disabled camera output was written");
    return out;
}

void finite_difference(Fixture& f,const std::vector<float>& gradient, bool diagnose = false) {
    // Independent camera rows catch scatter-after-loop bugs; shared split rows
    // prove that both faces chain to ONE physical-image correction.
    for(int camera=0;camera<(f.cfg.split ? 1 : C);++camera) for(int axis=0;axis<6;++axis) {
        double analytic=0;
        for(int c=0;c<C;++c) if(f.cfg.split || c==camera) {
            const auto d=multiply(f.base[c],generator(axis));
            for(int k=0;k<16;++k) analytic+=gradient[16*c+k]*d[k];
        }
        require(std::isfinite(analytic) && std::abs(analytic)>1e-7,"degenerate twist fixture");
        if (diagnose) {
            f.install(f.base);
            std::printf("  fd-diagnostic case=\"%s\" row=%d twist=%d analytic=%.17g objective=%.17g\n",
                        f.cfg.name,camera,axis,analytic,f.objective());
            for(int c=0;c<C;++c) if(f.cfg.split || c==camera) {
                const auto d=multiply(f.base[c],generator(axis));
                for(int k=0;k<12;++k) if(d[k]!=0)
                    std::printf("    chain camera=%d matrix[%d]: gradient=%.17g direction=%.17g term=%.17g\n",
                                c,k,double(gradient[16*c+k]),d[k],gradient[16*c+k]*d[k]);
            }
        }
        // Require a neighboring-step plateau; smaller h amplifies FP32 forward rounding.
        double best=1e30, previous_fd=0, previous_error=0, previous_h=0, best_h=0;
        for(double h : {.016,.008,.004,.002,.001,.0005,.00025}) {
            const bool acceptance_step=h>=.0005;
            if (!diagnose && !acceptance_step) continue;
            double values[2];
            for(int sign=0;sign<2;++sign) {
                auto perturbed=f.base;
                for(int c=0;c<C;++c) if(f.cfg.split || c==camera)
                    perturbed[c]=multiply(f.base[c],exponential(axis,sign ? h : -h));
                f.install(perturbed); values[sign]=f.objective();
            }
            const double fd=(values[1]-values[0])/(2*h);
            const double error=std::abs(fd-analytic)/std::max({1e-3,std::abs(fd),std::abs(analytic)});
            if (acceptance_step && previous_h>0) {
                const double disagreement=std::abs(fd-previous_fd)/
                    std::max({1e-3,std::abs(fd),std::abs(previous_fd)});
                const double pair_error=std::max(error,previous_error);
                if (disagreement<=3e-3 && pair_error<best) {
                    best=pair_error;
                    best_h=h;
                }
                if (diagnose)
                    std::printf("    neighboring h=%.17g,%.17g disagreement=%.17g worst-relative=%.17g\n",
                                previous_h,h,disagreement,pair_error);
            }
            if (diagnose)
                std::printf("    h=%.17g objective-=%.17g objective+=%.17g delta=%.17g fd=%.17g abs-error=%.17g relative=%.17g gate-step=%d\n",
                            h,values[0],values[1],values[1]-values[0],fd,std::abs(fd-analytic),error,int(acceptance_step));
            previous_fd=fd;
            previous_error=error;
            previous_h=h;
        }
        std::printf("  %s row=%d twist=%d fd-relative=%.6g plateau-h=%.6g,%.6g\n",
                    f.cfg.name,camera,axis,best,2*best_h,best_h);
        require(best<=3e-3,"six-twist finite difference mismatch");
    }
    f.install(f.base);
}
} // namespace

int main(int argc, char** argv) {
    try {
        const bool diagnose = argc==2 && std::strcmp(argv[1],"--diagnose-bitwise")==0;
        const bool write_baseline = argc==3 && std::strcmp(argv[1],"--write-disabled-baseline")==0;
        const bool check_baseline = argc==3 && std::strcmp(argv[1],"--check-disabled-baseline")==0;
        const bool diagnose_fd = argc==3 && std::strcmp(argv[1],"--diagnose-fd")==0;
        require(argc==1 || diagnose || diagnose_fd || write_baseline || check_baseline,
                "usage: pose_gradient_test [--diagnose-bitwise | --diagnose-fd CASE | --write-disabled-baseline FILE | --check-disabled-baseline FILE]");
        std::unique_ptr<FILE,int(*)(FILE*)> baseline(nullptr,std::fclose);
        if (write_baseline || check_baseline) {
            baseline.reset(std::fopen(argv[2],write_baseline ? "wb" : "rb"));
            require(baseline!=nullptr,"cannot open disabled baseline file");
        }
        // A covering set, not a Cartesian camera/primitive/storage matrix.
        const Case cases[] = {
            {"plain pinhole",0,false,false,false,false},
            {"packed fisheye",0,true,true,false,false},
            {"mip packed",1,true,false,false,false},
            {"3dgut nodepth",2,false,false,false,false},
            {"3dgut depth fisheye",2,true,true,false,true},
            {"split physical image",0,true,false,true,false},
            {"colour-only camera loop",0,false,false,false,false,true},
        };
        bool found_case=false;
        for(const auto& cfg:cases) {
            if (diagnose_fd && std::strcmp(argv[2],cfg.name)!=0) continue;
            found_case=true;
            Fixture fixture(cfg);
            if (baseline) {
                for (int path=0;path<3;++path)
                    disabled_baseline(baseline.get(),write_baseline,cfg.name,path,
                                      backward(fixture,path,false));
                continue;
            }
            auto plain=backward(fixture,0,true);
            for(int path=0;path<3;++path) {
                auto on=backward(fixture,path,true),off=backward(fixture,path,false);
                // Historical disabled-output identity is the gate; enabled/off identity is diagnostic.
                if (diagnose && !same_existing(cfg.name,path,"on/off",on,off)) {
                    // Measure the disabled baseline itself before blaming optional-output math.
                    for (int repeat=0;repeat<2;++repeat) {
                        auto repeated=backward(fixture,path,false);
                        std::fprintf(stderr,"  disabled repeat=%d: %s\n",repeat,
                            same_existing(cfg.name,path,"off/off",off,repeated) ? "bitwise equal" : "DIFFERENT");
                    }
                    if (cfg.primitive!=2) for (int camera=0;camera<C;++camera) {
                        // Remove competing nonzero atomic contributions without changing kernels.
                        auto isolated_on=backward(fixture,path,true,0,camera);
                        auto isolated_off=backward(fixture,path,false,0,camera);
                        auto repeated_off=backward(fixture,path,false,0,camera);
                        const bool stable=same_existing(cfg.name,path,"isolated off/off",isolated_off,repeated_off);
                        const bool same=same_existing(cfg.name,path,"isolated on/off",isolated_on,isolated_off);
                        std::fprintf(stderr,"  isolated camera=%d: off/off=%s on/off=%s\n",
                                     camera,stable ? "equal" : "DIFFERENT",same ? "equal" : "DIFFERENT");
                    }
                }
                relative(plain.camera,on.camera);
                // A pre-existing sub-batch contribution must survive the call.
                auto accumulated=backward(fixture,path,true,.037f);
                auto expected=plain.camera;
                for(int c=0;c<C;++c) for(int k=0;k<12;++k) expected[16*c+k]+=.037f;
                relative(expected,accumulated.camera);
            }
            finite_difference(fixture,plain.camera,diagnose_fd);
        }
        require(found_case,"unknown finite-difference diagnostic case");
        if (baseline) {
            if (write_baseline)
                require(std::fflush(baseline.get())==0,"cannot flush disabled baseline");
            else
                require(std::fgetc(baseline.get())==EOF && !std::ferror(baseline.get()),
                        "disabled baseline has extra records or a read error");
            std::puts(write_baseline ? "pose_gradient_test: disabled baseline written (not a comparison)"
                                     : "pose_gradient_test: disabled historical baseline PASS");
        } else {
            std::puts("pose_gradient_test: numerical PASS (disabled historical baseline not checked)");
        }
        return 0;
    } catch(const std::exception& error) {
        std::fprintf(stderr,"pose_gradient_test: FAIL: %s\n",error.what());
        return 1;
    }
}
