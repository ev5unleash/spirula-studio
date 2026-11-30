// Production-kernel checks: mask normalization, transpose, and d/du step sweeps.
#include <kernels/loss/ObservationBlur.cuh>
#include <core/HalfFloat.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
using backend::MemcpyKind;
int failures = 0;
void check(bool ok, const char* label) {
    std::printf("%-65s %s\n", label, ok ? "ok" : "FAILED");
    failures += !ok;
}
TorchTensorView view(const void* p, std::vector<int64_t> s, uint32_t bytes = 4) {
    return std::make_tuple((uint64_t)p, bytes, std::move(s));
}
template<class T> T* upload(const std::vector<T>& h) {
    T* p = (T*)backend::device_malloc((h.size()*sizeof(T)+3)/4*4);
    backend::memcpy_sync(p, h.data(), h.size()*sizeof(T), MemcpyKind::HostToDevice);
    return p;
}
template<class T> std::vector<T> download(const T* p, size_t n) {
    std::vector<T> h(n);
    backend::memcpy_sync(h.data(), p, n*sizeof(T), MemcpyKind::DeviceToHost);
    return h;
}
// Exactly representable positive k/64 inputs make the FP16 RGB secants honest.
uint16_t half_k64(int k) {
    if (!k) return 0;
    int e = 0; while ((k >> (e+1)) != 0) ++e;
    return (uint16_t)(((e+9)<<10) | ((k-(1<<e)) << (10-e)));
}
double dot(const std::vector<float>& a, const std::vector<float>& b) {
    double s = 0; for (size_t i=0; i<a.size(); ++i) s += double(a[i])*b[i]; return s;
}
double relative(double a, double b) {
    return std::abs(a-b)/std::max({1e-8, std::abs(a), std::abs(b)});
}
bool close(const std::vector<float>& a, const std::vector<float>& b, double tol) {
    double err=0, scale=0, max_error=0;
    size_t worst=0;
    for (size_t i=0; i<a.size(); ++i) {
        double delta=std::abs(double(a[i])-b[i]);
        err += delta*delta; scale += double(b[i])*b[i];
        if (delta>max_error) { max_error=delta; worst=i; }
    }
    double error=std::sqrt(err/std::max(scale,1e-20));
    if (!(error<=tol))
        std::printf("  relative-L2=%.9g tolerance=%.9g max-abs=%.9g index=%zu actual=%.9g expected=%.9g\n",
                    error,tol,max_error,worst,double(a[worst]),double(b[worst]));
    return error<=tol;
}

struct Fixture {
    int B=2, H, W, C, Hm=3, Wm=4;
    bool fp16;
    std::vector<int> integers;
    std::vector<float> image, upstream;
    std::vector<uint8_t> mask;
    std::vector<void*> owned;
    float *d_image32, *d_u, *d_taps, *d_dtaps, *d_out, *d_norm, *d_scratch, *d_du_scratch, *d_g, *d_gin, *d_gu;
    uint16_t* d_image16;
    uint8_t* d_mask;
    int32_t* d_rows;
    float* d_scales;
    template<class T> T* keep(const std::vector<T>& h) { T* p=upload(h); owned.push_back(p); return p; }
    Fixture(int h, int w, int c, bool half, bool fully_masked=false): H(h),W(w),C(c),fp16(half) {
        const int n=B*H*W;
        integers.resize(n*C); image.resize(n*C); upstream.resize(n*C);
        std::vector<uint16_t> halves(n*C);
        for (int i=0;i<n*C;++i) {
            integers[i]=24+(i*17)%65; image[i]=integers[i]/64.0f; halves[i]=half_k64(integers[i]);
            upstream[i]=float((i*31+7)%43-21)/23.0f;
        }
        mask.resize(B*Hm*Wm);
        for (size_t i=0;i<mask.size();++i) mask[i]=fully_masked ? 0 : (i%5 != 1);
        d_image32=keep(image); d_image16=keep(halves); d_mask=keep(mask);
        // Two faces share one row, at different effective observation scales.
        d_rows=keep(std::vector<int32_t>{0,0}); d_scales=keep(std::vector<float>{1,2});
        d_u=keep(std::vector<float>{0}); d_taps=keep(std::vector<float>(B*25));
        d_dtaps=keep(std::vector<float>(B*25)); d_out=keep(std::vector<float>(n*C));
        d_norm=keep(std::vector<float>(n)); d_scratch=keep(std::vector<float>(n*4));
        d_du_scratch=keep(std::vector<float>(n*4)); d_g=keep(upstream);
        d_gin=keep(std::vector<float>(n*C,17)); d_gu=keep(std::vector<float>{0});
    }
    ~Fixture() { for (void* p:owned) backend::device_free(p); }
    TorchTensorView rgb(const void* p, int channels=-1, uint32_t bytes=4) const {
        return view(p,{B,H,W,channels<0?C:channels},bytes);
    }
    TorchTensorView input() const { return fp16 ? rgb(d_image16,-1,2) : rgb(d_image32); }
    TorchTensorView masks() const { return view(d_mask,{B,Hm,Wm,1},1); }
    DeviceTensor2D<float> taps() const { return view(d_taps,{B,25}); }
    DeviceTensor2D<float> dtaps() const { return view(d_dtaps,{B,25}); }
    void set_u(float u) {
        backend::memcpy_sync(d_u,&u,4,MemcpyKind::HostToDevice);
        observation_blur_taps(view(d_u,{1,1}),view(d_rows,{B,1}),view(d_scales,{B,1}),8,taps(),dtaps());
    }
    std::vector<float> forward(float u) {
        set_u(u);
        observation_blur_forward(input(),masks(),taps(),rgb(d_out),rgb(d_norm,1),rgb(d_scratch,4));
        return download(d_out,image.size());
    }
    double objective(float u) { return dot(forward(u),upstream); }
    std::pair<std::vector<float>,float> backward(float u) {
        forward(u);
        float zero=0; backend::memcpy_sync(d_gu,&zero,4,MemcpyKind::HostToDevice);
        observation_blur_backward(input(),masks(),taps(),dtaps(),rgb(d_out),rgb(d_norm,1),rgb(d_g),
            view(d_rows,{B,1}),rgb(d_gin),view(d_gu,{1,1}),rgb(d_scratch,4),rgb(d_du_scratch,4));
        return {download(d_gin,image.size()),download(d_gu,1)[0]};
    }
    bool kept(int b,int y,int x) const {
        int my=int(((2*uint64_t(y)+1)*uint64_t(Hm))/(2*uint64_t(H)));
        int mx=int(((2*uint64_t(x)+1)*uint64_t(Wm))/(2*uint64_t(W)));
        return mask[(b*Hm+my)*Wm+mx]!=0;
    }
    void reference(float u) {
        std::printf("reference B=%d H=%d W=%d C=%d input=FP%d u=%.9g\n",B,H,W,C,fp16?16:32,double(u));
        auto out=forward(u); auto weights=download(d_taps,B*25);
        auto norms=download(d_norm,B*H*W);
        auto analytic=backward(u).first;
        std::vector<float> expected(out.size(),0), adj(out.size(),0);
        int norm_mismatches=0;
        for (int b=0;b<B;++b) for(int y=0;y<H;++y) for(int x=0;x<W;++x) {
            const int p=(b*H+y)*W+x;
            double denom=0; std::vector<double> numerator(C,0);
            for(int yy=std::max(0,y-24);yy<=std::min(H-1,y+24);++yy)
                for(int xx=std::max(0,x-24);xx<=std::min(W-1,x+24);++xx) {
                    if(!kept(b,yy,xx)) continue;
                    double w=double(weights[b*25+std::abs(y-yy)])*weights[b*25+std::abs(x-xx)];
                    denom+=w;
                    for(int c=0;c<C;++c) numerator[c]+=w*image[((b*H+yy)*W+xx)*C+c];
                }
            if (relative(norms[p],denom)>2e-6 && norm_mismatches++<4)
                std::printf("  norm b=%d y=%d x=%d kept=%d actual=%.9g expected=%.9g\n",
                            b,y,x,int(kept(b,y,x)),double(norms[p]),denom);
            for(int c=0;c<C;++c) expected[p*C+c]=denom>1e-8?float(numerator[c]/denom):0;
            if(denom<=1e-8) continue;
            for(int yy=std::max(0,y-24);yy<=std::min(H-1,y+24);++yy)
                for(int xx=std::max(0,x-24);xx<=std::min(W-1,x+24);++xx) {
                    if(!kept(b,yy,xx)) continue;
                    double w=double(weights[b*25+std::abs(y-yy)])*weights[b*25+std::abs(x-xx)]/denom;
                    for(int c=0;c<C;++c) adj[((b*H+yy)*W+xx)*C+c]+=float(w*upstream[p*C+c]);
                }
        }
        check(close(out,expected,2e-6),"normalized border/mixed-mask forward reference");
        check(close(analytic,adj,3e-6),"RGB/scalar transpose reference including denominator");
        observation_blur_adjoint(rgb(d_g),masks(),taps(),rgb(d_norm,1),rgb(d_gin),rgb(d_scratch,4));
        check(close(download(d_gin,image.size()),analytic,0),"standalone scalar/RGB adjoint matches backward");
        int masked_nonzero=0;
        for(int b=0;b<B;++b) for(int y=0;y<H;++y) for(int x=0;x<W;++x)
            if(!kept(b,y,x)) for(int c=0;c<C;++c) {
                float g=analytic[((b*H+y)*W+x)*C+c];
                if(g!=0 && masked_nonzero++<4)
                    std::printf("  masked gradient b=%d y=%d x=%d c=%d actual=%.9g\n",b,y,x,c,double(g));
            }
        check(masked_nonzero==0,"masked input pixels have exactly zero gradient");
        if(u==0) check(out==expected,"identity is exact on kept pixels; unsupported output is zero");
    }
    void sweeps() {
        const double tol=fp16?1e-2:1e-3;
        // A real masked loss has no upstream at masked output centres. At u=0
        // these are unsupported; finite differences must not cross the support
        // cutoff and mistake a newly supported masked output for a derivative.
        for(int b=0;b<B;++b) for(int y=0;y<H;++y) for(int x=0;x<W;++x)
            if(!kept(b,y,x)) for(int c=0;c<C;++c) upstream[((b*H+y)*W+x)*C+c]=0;
        backend::memcpy_sync(d_g,upstream.data(),upstream.size()*4,MemcpyKind::HostToDevice);
        for(float u:{0.0008f,0.04f}) {
            std::printf("central sweep B=%d H=%d W=%d C=%d input=FP%d u=%.9g\n",B,H,W,C,fp16?16:32,double(u));
            auto grad=backward(u);
            check(std::abs(grad.second)>1e-6,"variance finite-difference direction is nondegenerate");
            double best=1;
            // FP32 forward rounding dominates tiny secants at u=.04. Include
            // coarser steps and cancel their O(h^2) truncation with a five-point
            // stencil, without changing the direction or its error tolerance.
            for(float dv:{0.1f,0.03f,0.01f,0.003f,0.001f,0.0003f}) {
                float h=dv/64;
                bool smooth=u-2*h>0 && u+2*h<1;
                for(float knot:{0.25f/64,0.25f/16})
                    smooth &= !(u-2*h<=knot && u+2*h>=knot);
                if(!smooth) continue;
                double fp=objective(u+h),fm=objective(u-h);
                double fpp=objective(u+2*h),fmm=objective(u-2*h);
                double central=(fp-fm)/(2*h);
                double fd=(8*(fp-fm)-(fpp-fmm))/(12*h),error=relative(fd,grad.second);
                std::printf("  h=%.9g central=%.9g five-point=%.9g analytic=%.9g relative=%.9g\n",
                            double(h),central,fd,double(grad.second),error);
                best=std::min(best,error);
            }
            check(best<=tol,"variance d/du central step sweep (both knot regions)");
            bool all=true;
            for(int step:{4,2,1}) {
                std::vector<float> plus=image,minus=image,direction(image.size());
                std::vector<uint16_t> hp(image.size()),hm(image.size());
                float h=step/64.0f;
                for(size_t i=0;i<image.size();++i) {
                    int sign=(i%3==0)?-1:1; direction[i]=float(sign);
                    plus[i]+=h*sign; minus[i]-=h*sign;
                    hp[i]=half_k64(integers[i]+step*sign); hm[i]=half_k64(integers[i]-step*sign);
                }
                if(fp16) backend::memcpy_sync(d_image16,hp.data(),hp.size()*2,MemcpyKind::HostToDevice);
                else backend::memcpy_sync(d_image32,plus.data(),plus.size()*4,MemcpyKind::HostToDevice);
                double fp=objective(u);
                if(fp16) backend::memcpy_sync(d_image16,hm.data(),hm.size()*2,MemcpyKind::HostToDevice);
                else backend::memcpy_sync(d_image32,minus.data(),minus.size()*4,MemcpyKind::HostToDevice);
                double fm=objective(u);
                double ad=dot(grad.first,direction);
                all &= std::abs(ad)>1e-6 && relative((fp-fm)/(2*h),ad)<=tol;
            }
            check(all,"FP32/FP16 RGB adjoint finite-difference step sweep");
            if(fp16) {
                std::vector<uint16_t> h(image.size()); for(size_t i=0;i<h.size();++i) h[i]=half_k64(integers[i]);
                backend::memcpy_sync(d_image16,h.data(),h.size()*2,MemcpyKind::HostToDevice);
            } else backend::memcpy_sync(d_image32,image.data(),image.size()*4,MemcpyKind::HostToDevice);
        }
        // Three-point forward differences respect the derivative discontinuity at v0.
        for(float u:{0.0f,0.25f/64,0.25f/16}) {
            float ad=backward(u).second;
            double f0=objective(u),best=1;
            for(float dv:{0.01f,0.003f,0.001f}) {
                float h=dv/64;
                double fd=(-3*f0+4*objective(u+h)-objective(u+2*h))/(2*h);
                best=std::min(best,relative(fd,ad));
            }
            check(std::abs(ad)>1e-6 && best<=tol,"one-sided zero/right-knot d/du step sweep");
        }
        // Each face's effective variance reaches the knot at its own u.
        for(float knot:{0.25f/64,0.25f/16}) {
            float left=backward(knot-1e-7f).second;
            double f0=objective(knot),best=1;
            for(float dv:{0.01f,0.003f,0.001f}) {
                float h=dv/64;
                double fd=(3*f0-4*objective(knot-h)+objective(knot-2*h))/(2*h);
                best=std::min(best,relative(fd,left));
            }
            check(std::abs(left)>1e-6 && best<=tol,"one-sided left-knot d/du step sweep");
        }
    }
};
}
int main() {
    try {
        for(bool half:{false,true}) {
            Fixture f(9,11,3,half); f.reference(0); f.reference(.04f); f.reference(1); f.sweeps();
            Fixture scalar(5,8,1,half); scalar.reference(.04f);
        }
        for(auto dims:std::vector<std::pair<int,int>>{{1,1},{1,7},{7,1},{5,8}}) {
            Fixture f(dims.first,dims.second,3,false); f.reference(.04f);
        }
        Fixture zero(5,7,3,false,true);
        auto output=zero.forward(.04f); auto grads=zero.backward(.04f);
        check(std::all_of(output.begin(),output.end(),[](float v){return v==0;}),"fully masked image gives zero output");
        check(std::all_of(grads.first.begin(),grads.first.end(),[](float v){return v==0;}) && grads.second==0,
              "unsupported pixels give exactly zero RGB and variance gradient");
        // Per-face scaling belongs in the taps, with a fixed full-resolution support.
        Fixture f(3,4,1,false); f.set_u(.04f);
        auto taps=download(f.d_taps,50); auto derivatives=download(f.d_dtaps,50);
        check(taps[25]>taps[0],"downscaled face has smaller effective sigma");
        for(int b=0;b<2;++b) {
            double sum=taps[b*25],ds=derivatives[b*25];
            for(int d=1;d<25;++d) {sum+=2*taps[b*25+d];ds+=2*derivatives[b*25+d];}
            check(std::abs(sum-1)<2e-6 && std::abs(ds)<2e-5,"normalized runtime taps and zero-sum tap derivatives");
        }
        // No-mask path still normalizes truncated kernels at every border.
        std::vector<float> constant(f.image.size(),.75f);
        backend::memcpy_sync(f.d_image32,constant.data(),constant.size()*4,MemcpyKind::HostToDevice);
        const TorchTensorView no_mask{};
        observation_blur_forward(f.input(),no_mask,f.taps(),f.rgb(f.d_out),f.rgb(f.d_norm,1),f.rgb(f.d_scratch,4));
        auto unmasked=download(f.d_out,constant.size());
        check(close(unmasked,constant,2e-6),"absent mask preserves a constant through image borders");
        bool rejected=false;
        try {
            observation_blur_adjoint(f.rgb(f.d_g),no_mask,f.taps(),f.rgb(f.d_norm,1),f.rgb(f.d_g),f.rgb(f.d_scratch,4));
        } catch(const std::runtime_error&) {rejected=true;}
        check(rejected,"adjoint rejects aliased input/output gradients");
    } catch(const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
    std::printf("observation_blur_test: %s\n",failures?"FAILED":"PASSED");
    return failures?1:0;
}
