// Sparse nuisance optimizer production checks, including checkpoint-style continuation.
#include <kernels/optim/Optimizer.cuh>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

namespace {
using backend::MemcpyKind;
int failures=0;
void check(bool ok,const char* label) {
    std::printf("%-66s %s\n",label,ok?"ok":"FAILED"); failures+=!ok;
}
TorchTensorView view(const void* p,std::vector<int64_t> shape) {
    return std::make_tuple((uint64_t)p,(uint32_t)4,std::move(shape));
}
template<class T> T* upload(const std::vector<T>& h) {
    T* p=(T*)backend::device_malloc((h.size()*sizeof(T)+3)/4*4);
    backend::memcpy_sync(p,h.data(),h.size()*sizeof(T),MemcpyKind::HostToDevice);return p;
}
template<class T> std::vector<T> download(const T* p,size_t n) {
    std::vector<T> h(n); backend::memcpy_sync(h.data(),p,n*sizeof(T),MemcpyKind::DeviceToHost);return h;
}
template<class T> bool bits(const std::vector<T>& a,const std::vector<T>& b) {
    return a.size()==b.size() && std::memcmp(a.data(),b.data(),a.size()*sizeof(T))==0;
}
struct Snapshot {
    std::vector<float> x,g,m,v;
    std::vector<int32_t> count,horizon;
};
Snapshot initial(int n,int width) {
    Snapshot s;
    s.x.resize(n*width);s.g.resize(n*width);s.m.resize(n*width);s.v.resize(n*width);
    s.count.resize(n);s.horizon.resize(n);
    for(int r=0;r<n;++r) {
        s.count[r]=r%3;s.horizon[r]=r%2?1:11;
        for(int c=0;c<width;++c) {
            int i=r*width+c;s.x[i]=.25f+.03f*i;s.g[i]=.05f*(i%7-3);
            s.m[i]=.001f*(i%3);s.v[i]=.0002f*(i%5);
        }
    }
    return s;
}
struct State {
    int n,width;
    float *x,*g,*m,*v;
    int32_t *counts,*horizons;
    State(const Snapshot& s,int w):n((int)s.count.size()),width(w),
        x(upload(s.x)),g(upload(s.g)),m(upload(s.m)),v(upload(s.v)),counts(upload(s.count)),horizons(upload(s.horizon)) {}
    ~State() {for(void* p:{(void*)x,(void*)g,(void*)m,(void*)v,(void*)counts,(void*)horizons})backend::device_free(p);}
    Snapshot snapshot() const {return {download(x,n*width),download(g,n*width),download(m,n*width),download(v,n*width),
                                       download(counts,n),download(horizons,n)};}
    void step(const std::vector<int32_t>& rows,float linear=0,float quadratic=0,
              float lo=0,float hi=1,float rmax=3,float tmax=3,float grad_scale=1.0f,bool clear=true) {
        int32_t* listed=upload(rows);
        sparse_row_adam_step(view(x,{n,width}),view(g,{n,width}),view(m,{n,width}),view(v,{n,width}),
            view(counts,{n,1}),view(horizons,{n,1}),view(listed,{(int64_t)rows.size(),1}),
            linear,quadratic,lo,hi,rmax,tmax,grad_scale,clear);
        backend::device_synchronize();backend::device_free(listed);
    }
};
void reference(Snapshot& s,int width,const std::vector<int32_t>& rows,float linear,float quadratic,
               float lo,float hi,float rmax,float tmax,float grad_scale,bool clear) {
    std::vector<bool> seen(s.count.size(),false);
    for(int row:rows) {
        if(row<0 || row>=(int)s.count.size() || seen[row])continue;
        seen[row]=true;
        int k=++s.count[row];
        float lr=std::max(.01f,.1f*std::pow(.1f,float(k)/std::max(s.horizon[row],1)));
        const float b1=.9f,b2=.999f;
        float bc1=1-std::pow(b1,float(k)),bc2=1-std::pow(b2,float(k));
        for(int c=0;c<width;++c) {
            int i=row*width+c;
            bool locked=width==6 && (c<3?rmax:tmax)==0;
            if(locked) {s.x[i]=0;continue;}
            float g=s.g[i]*grad_scale+linear+quadratic*s.x[i];
            s.m[i]=b1*s.m[i]+(1-b1)*g;s.v[i]=b2*s.v[i]+(1-b2)*g*g;
            s.x[i]-=lr*(s.m[i]/bc1)/(std::sqrt(s.v[i]/bc2)+1e-15f);
        }
        if(width==1)s.x[row]=std::clamp(s.x[row],lo,hi);
        else for(int block=0;block<2;++block) {
            int i=row*6+block*3;
            float norm=std::sqrt(s.x[i]*s.x[i]+s.x[i+1]*s.x[i+1]+s.x[i+2]*s.x[i+2]);
            float bound=block==0?rmax:tmax,scale=norm>bound?bound/norm:1;
            for(int c=0;c<3;++c)s.x[i+c]*=scale;
        }
        if(clear)for(int c=0;c<width;++c)s.g[row*width+c]=0;
    }
}
bool approximately_equal(const std::vector<float>& a,const std::vector<float>& b) {
    for(size_t i=0;i<a.size();++i)
        if(std::abs(a[i]-b[i])>2e-6f*std::max(1.f,std::abs(b[i])))return false;
    return true;
}
bool equal(const Snapshot& a,const Snapshot& b) {
    return bits(a.x,b.x)&&bits(a.g,b.g)&&bits(a.m,b.m)&&bits(a.v,b.v)&&bits(a.count,b.count)&&bits(a.horizon,b.horizon);
}
bool unchanged_row(const Snapshot& a,const Snapshot& b,int r,int width) {
    for(auto pair:std::vector<std::pair<const std::vector<float>*,const std::vector<float>*>>{
            {&a.x,&b.x},{&a.g,&b.g},{&a.m,&b.m},{&a.v,&b.v}})
        if(std::memcmp(pair.first->data()+r*width,pair.second->data()+r*width,width*4))return false;
    return a.count[r]==b.count[r]&&a.horizon[r]==b.horizon[r];
}
}
int main() {
    try {
        for(int width:{1,6}) {
            auto start=initial(7,width);State state(start,width);
            const std::vector<int32_t> rows={4,1,4,-1,1,4,6};
            state.step(rows,.001f,.002f,0,1,.4f,.5f,1.0f);
            auto got=state.snapshot(),expected=start;
            reference(expected,width,rows,.001f,.002f,0,1,.4f,.5f,1.0f,true);
            check(approximately_equal(got.x,expected.x)&&approximately_equal(got.m,expected.m)&&approximately_equal(got.v,expected.v)&&bits(got.count,expected.count),
                  "row-local Adam reference, duplicates update exactly once");
            bool inactive=true;
            for(int r:{0,2,3,5})inactive &= unchanged_row(start,got,r,width);
            check(inactive,"unlisted row values/gradients/moments/counts bitwise unchanged");
            check(bits(got.horizon,start.horizon),"nominal horizons remain fixed during updates");
            check(bits(got.g,expected.g),"zero_grad clears only listed, deduplicated rows");
            State restored(got,width);
            // Host snapshots restore values, gradients, moments, row counts and horizons.
            // The production checkpoint integration exercises its own serialization separately.
            const std::vector<int32_t> next={6,4,6,0};
            state.step(next,.001f,.002f,0,1,.4f,.5f,1.0f,false);
            restored.step(next,.001f,.002f,0,1,.4f,.5f,1.0f,false);
            check(equal(state.snapshot(),restored.snapshot()),"save/restore continuation is bitwise identical");
            auto before=state.snapshot();state.step({-1,-1},0,0);
            check(equal(before,state.snapshot()),"an anchored-only row list changes no state");
        }
        auto start=initial(2,1);
        start.x={.5f,.5f};start.g={2,2};start.m={0,0};start.v={0,0};start.count={0,0};start.horizon={10,1};
        State count1(start,1);count1.step({0,1},0,0);
        auto first=count1.snapshot();
        check(std::abs(first.x[0]-(.5f-.1f*std::pow(.1f,.1f)))<2e-6 && first.count[0]==1,
              "first observation uses bias-corrected count one");
        check(std::abs(first.x[1]-.49f)<2e-6,"one-update horizon reaches the 0.01 learning-rate floor");
        start.x={.2f,.8f};start.g={0,0};start.horizon={20,20};
        State linear(start,1);linear.step({0,1},.001f,0);
        auto penalty=linear.snapshot();
        check(std::abs(penalty.m[0]-.0001f)<1e-9 && std::abs(penalty.m[1]-.0001f)<1e-9 &&
              std::abs((.2f-penalty.x[0])-(.8f-penalty.x[1]))<2e-6,
              "linear blur penalty adds a constant gradient, not parameter decay");
        {
            auto input=start;input.g={.4f,-.2f};
            State scaled(input,1),penalty_only(input,1);
            scaled.step({0,1},.03f,.4f,0,1,3,3,.25f);
            penalty_only.step({0,1},.03f,.4f,0,1,3,3,0.0f);
            auto got=scaled.snapshot(),penalties=penalty_only.snapshot(),expected=input;
            reference(expected,1,{0,1},.03f,.4f,0,1,3,3,.25f,true);
            bool separated=approximately_equal(got.x,expected.x)&&approximately_equal(got.m,expected.m)&&approximately_equal(got.v,expected.v);
            for(int r=0;r<2;++r) {
                float regularization=.03f+.4f*input.x[r];
                separated &= std::abs(penalties.m[r]-(1-.9f)*regularization)<2e-8f &&
                    std::abs((got.m[r]-penalties.m[r])-(1-.9f)*.25f*input.g[r])<2e-8f;
            }
            check(separated,"grad_scale normalizes data gradients without scaling either penalty");
        }
        start.x={0,1};start.g={10,-10};
        State bounds(start,1);bounds.step({0,1});
        check(bounds.snapshot().x==std::vector<float>({0,1}),"blur coordinate projects exactly to [0,1]");
        auto pose=initial(1,6);pose.x={4,4,4,4,4,4};pose.g=std::vector<float>(6,0);
        pose.m=std::vector<float>(6,0);pose.v=std::vector<float>(6,0);pose.count={0};pose.horizon={10};
        State projection(pose,6);projection.step({0},0,0,0,1,3,2);
        auto projected=projection.snapshot();
        auto norm=[&](int c){return std::sqrt(projected.x[c]*projected.x[c]+projected.x[c+1]*projected.x[c+1]+projected.x[c+2]*projected.x[c+2]);};
        check(std::abs(norm(0)-3)<1e-6 && std::abs(norm(3)-2)<1e-6,"pose projection bounds block norms, not components");
        State rotation_only(pose,6);rotation_only.step({0},0,0,0,1,3,0);
        auto locked=rotation_only.snapshot();
        check(locked.x[3]==0&&locked.x[4]==0&&locked.x[5]==0&&
              locked.m[3]==pose.m[3]&&locked.v[3]==pose.v[3],"zero-baseline translation block stays locked");
    } catch(const std::exception& e) {std::fprintf(stderr,"%s\n",e.what());return 1;}
    std::printf("sparse_row_adam_test: %s\n",failures?"FAILED":"PASSED");return failures?1:0;
}
