#pragma once
#include <algorithm>
#include <array>
#include <cmath>

// Zero reported latency, no heap allocation. The nonlinear residual is
// antiderivative-averaged; the linear signal remains at the original sample.
namespace crispy {
struct Controls {
    float intensity=.5f, low=.5f, mid=.5f, high=.5f, mix=1.f;
    float multiband=0.f, analog=1.f, drive=3.f, threshold=-24.f, ratio=2.5f, knee=12.f, makeup=5.f;
};
struct Ramp {
    float current=0, target=0, step=0; int remaining=0, length=1;
    void reset(float x,int n) noexcept { current=target=x; remaining=0; length=std::max(1,n); }
    void set(float x) noexcept { if(std::abs(x-target)<=1.e-7f) return; target=x; remaining=length; step=(target-current)/float(length); }
    float next() noexcept { if(remaining>0) { current+=step; if(--remaining==0) current=target; } return current; }
};
struct Split {
    float z=0;
    float low(float x,float a) noexcept { float v=(x-z)*a, y=v+z; z=y+v; return y; }
};
struct Engine {
    std::array<Ramp,12> ramps{};
    std::array<Split,2> splitLow{},splitHigh{};
    std::array<std::array<float,2>,4> previous{};
    std::array<float,4> envelope{1,1,1,1};
    float aLow=0,aHigh=0,attack=0,releaseFast=0,releaseSlow=0;
    float cachedMakeup=-1.f,cachedGain=1.f,cachedThreshold=1.f,cachedKnee=-1.f,lowerKnee=0.f;
    static std::array<float,12> values(const Controls& c) noexcept {
        return {c.intensity,c.low,c.mid,c.high,c.mix,c.multiband,c.analog,c.drive,c.threshold,c.ratio,c.knee,c.makeup};
    }
    void prepare(double sampleRate,const Controls& c) noexcept {
        sampleRate=std::max(8000.0,sampleRate);
        auto coef=[&](double hz){auto g=std::tan(3.141592653589793*std::min(hz,.45*sampleRate)/sampleRate); return float(g/(1+g));};
        auto pole=[&](double ms){return float(std::exp(-1.0/(sampleRate*ms*.001)));};
        aLow=coef(200); aHigh=coef(4000); attack=pole(5); releaseFast=pole(55); releaseSlow=pole(150);
        splitLow={}; splitHigh={}; previous={}; envelope.fill(1.f);
        cachedMakeup=-1.f; cachedThreshold=1.f; cachedKnee=-1.f;
        auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].reset(v[i],int(sampleRate*.020));
    }
    void set(const Controls& c) noexcept { auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].set(v[i]); }
    static float shape(float x,float a) noexcept {
        if(a>=1.f) return 1.15f*x/std::sqrt(1.f+x*x);
        if(a<=0.f) return .9866f*std::tanh(x);
        return a*(1.15f*x/std::sqrt(1.f+x*x))+(1.f-a)*(.9866f*std::tanh(x));
    }
    static float logCosh(float x) noexcept { x=std::abs(x); return x+std::log1p(std::exp(-2.f*x))-.69314718056f; }
    static float primitive(float x,float a) noexcept {
        if(a>=1.f) return 1.15f*std::sqrt(1.f+x*x);
        if(a<=0.f) return .9866f*logCosh(x);
        return a*1.15f*std::sqrt(1.f+x*x)+(1.f-a)*.9866f*logCosh(x);
    }
    static float antialias(float x,float old,float drive,float analog) noexcept {
        // Evaluate both endpoints at the current drive so automation cannot
        // create an artificial derivative of the parameter itself.
        const float u=x*drive,v=old*drive,d=u-v;
        // Symmetric midpoint fallback avoids cancellation for near-equal inputs.
        // Rationalized analog primitive difference avoids cancellation and division by a tiny delta.
        const float avg=analog>=1.f ? 1.15f*(u+v)/(std::sqrt(1.f+u*u)+std::sqrt(1.f+v*v))
            : std::abs(d)<.015f ? shape((u+v)*.5f,analog) : (primitive(u,analog)-primitive(v,analog))/d;
        // Average only the distortion residual, retain the current linear input.
        // At low drive this is intentionally not a hard half-sample delay.
        return avg+.5f*(x-old);
    }
    static float reduction(float db,float threshold,float ratio,float knee) noexcept {
        const float slope=1.f-1.f/std::max(1.f,ratio), over=db-threshold;
        if(knee>0.001f && std::abs(over)<knee*.5f) {float d=over+knee*.5f;return slope*d*d/(2.f*knee);}
        return slope*std::max(0.f,over);
    }
    void process(float* left,float* right,int n) noexcept {
        const size_t channels=right?2u:1u;
        for(int i=0;i<n;++i){
            std::array<float,12> p; for(size_t j=0;j<p.size();++j)p[j]=ramps[j].next();
            float dry[2]={left[i],right?right[i]:0.f};
            float band[4][2]{};
            for(size_t c=0;c<channels;++c){
                if(!std::isfinite(dry[c])) dry[c]=0;
                dry[c]=std::clamp(dry[c],-1.e6f,1.e6f);
                const float l=splitLow[c].low(dry[c],aLow), rest=dry[c]-l;
                const float m=splitHigh[c].low(rest,aHigh);
                band[0][c]=rest; band[1][c]=l; band[2][c]=m; band[3][c]=rest-m;
            }
            float delta[2][2]{};
            if(std::abs(p[11]-cachedMakeup)>0.f){cachedMakeup=p[11];cachedGain=std::pow(10.f,p[11]*.05f);}
            const float gain=cachedGain;
            if(std::abs(p[8]-cachedThreshold)>0.f || std::abs(p[10]-cachedKnee)>0.f){cachedThreshold=p[8];cachedKnee=p[10];lowerKnee=std::pow(10.f,(p[8]-.5f*p[10])*.05f);}
            for(size_t b=0;b<4;++b){
                float shaped[2]{},peak=0;
                for(size_t c=0;c<channels;++c){
                    const float x=band[b][c];
                    shaped[c]=antialias(x,previous[b][c],p[7],p[6]); previous[b][c]=x;
                    peak=std::max(peak,std::abs(shaped[c]));
                }
                float target=1.f;
                if(peak>lowerKnee && p[9]>1.f){const float db=20.f*std::log10(std::max(peak,1.e-9f));target=std::pow(10.f,-.05f*reduction(db,p[8],p[9],p[10]));}
                auto& env=envelope[b];
                const float recovery=releaseFast+(releaseSlow-releaseFast)*p[6]*std::clamp((1.f-env)*2.f,0.f,1.f);
                const float coeff=target<env?attack:recovery;
                env=target+(env-target)*coeff;
                for(size_t c=0;c<channels;++c)delta[b==0?0:1][c]+=(shaped[c]*env*gain-band[b][c])*p[b];
            }
            left[i]=dry[0]+p[4]*((1.f-p[5])*delta[0][0]+p[5]*delta[1][0]);
            if(right)right[i]=dry[1]+p[4]*((1.f-p[5])*delta[0][1]+p[5]*delta[1][1]);
        }
    }
};
}
