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
    std::array<std::array<double,2>,4> previousDigital{};
    std::array<std::array<float,2>,4> previousAnalogRoot{};
    float previousDrive = -1.f;
    bool previousDigitalValid = false, previousAnalogValid = false;
    std::array<float,4> envelope{1,1,1,1};
    float aLow=0,aHigh=0,attack=0,releaseFast=0,releaseSlow=0;
    float cachedMakeup=-1.f,cachedGain=1.f,cachedThreshold=1.f,cachedKnee=-1.f,lowerKnee=0.f,upperKnee=0.f,thresholdLinear=1.f;
    static std::array<float,12> values(const Controls& c) noexcept {
        auto safe=[](float x,float lo,float hi,float fallback){return std::isfinite(x)?std::clamp(x,lo,hi):fallback;};
        return {safe(c.intensity,0,1,.5f),safe(c.low,0,1,.5f),safe(c.mid,0,1,.5f),safe(c.high,0,1,.5f),safe(c.mix,0,1,1),
            safe(c.multiband,0,1,0),safe(c.analog,0,1,1),safe(c.drive,1,10,3),safe(c.threshold,-48,0,-24),safe(c.ratio,1,20,2.5f),safe(c.knee,0,24,12),safe(c.makeup,0,12,5)};
    }
    void prepare(double sampleRate,const Controls& c) noexcept {
        sampleRate=std::isfinite(sampleRate)?std::clamp(sampleRate,8000.0,768000.0):48000.0;
        auto coef=[&](double hz){auto g=std::tan(3.141592653589793*std::min(hz,.45*sampleRate)/sampleRate); return float(g/(1+g));};
        auto pole=[&](double ms){return float(std::exp(-1.0/(sampleRate*ms*.001)));};
        aLow=coef(200); aHigh=coef(4000); attack=pole(5); releaseFast=pole(55); releaseSlow=pole(150);
        splitLow={}; splitHigh={}; previous={}; previousDigital={}; previousAnalogRoot={}; previousDrive=-1.f; previousDigitalValid=false;previousAnalogValid=false; envelope.fill(1.f);
        cachedMakeup=-1.f; cachedThreshold=1.f; cachedKnee=-1.f;
        (void) digitalTable(); // immutable lookup is initialized off the audio thread
        auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].reset(v[i],int(sampleRate*.020));
    }
    void set(const Controls& c) noexcept { auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].set(v[i]); }
    static float shape(float x,float a) noexcept {
        if(a>=1.f) return 1.15f*x/std::sqrt(1.f+x*x);
        if(a<=0.f) return .9866f*std::tanh(x);
        return a*(1.15f*x/std::sqrt(1.f+x*x))+(1.f-a)*(.9866f*std::tanh(x));
    }
    // Hermite interpolation of the even log(cosh) antiderivative. Double
    // precision prevents cancellation on quiet inputs; analytic tails avoid
    // clipping the drive range. The immutable table is initialized in prepare.
    struct Cubic { double a,b,c,d; double eval(double t) const noexcept {return a+t*(b+t*(c+t*d));} };
    struct DigitalTable {
        std::array<Cubic,512> primitive{}, slope{};
        DigitalTable() noexcept {
            const auto hermite=[](double a,double b,double m,double n){return Cubic{a,m,3.*(b-a)-2.*m-n,2.*(a-b)+m+n};};
            const auto f=[](double x){return x+std::log1p(std::exp(-2.*x))-0.6931471805599453094;};
            for(size_t i=0;i<primitive.size();++i){const double x=double(i)/64., y=double(i+1)/64.;
                const double a=std::tanh(x),b=std::tanh(y);
                primitive[i]=hermite(i==0?0.:f(x),f(y),a/64.,b/64.);
                slope[i]=hermite(a,b,(1.-a*a)/64.,(1.-b*b)/64.);
            }
        }
    };
    static const DigitalTable& digitalTable() noexcept {static const DigitalTable table;return table;}
    static double digitalPrimitive(float input) noexcept {
        const double x=std::abs(double(input));
        if(x<.125){const double q=x*x;return q*(.5+q*(-1./12.+q*(1./45.+q*(-17./2520.+q*31./14175.))));}
        if(x>=8.) return x+std::log1p(std::exp(-2.*x))-0.6931471805599453094;
        const double scaled=x*64.;const auto i=size_t(scaled);const double t=scaled-double(i);
        return digitalTable().primitive[i].eval(t);
    }
    // Hermite interpolation of tanh using the existing primitive table slopes.
    // Accurate in the small divided-difference branch without a per-sample libm tanh.
    static double digitalSlope(double input) noexcept {
        const double x=std::abs(input);
        if(x<.125){const double q=x*x;return input*(1.+q*(-1./3.+q*(2./15.+q*(-17./315.+q*62./2835.))));}
        if(x>=8.) return std::copysign(1.,input);
        const double scaled=x*64.;const auto i=size_t(scaled);const double t=scaled-double(i);
        return std::copysign(digitalTable().slope[i].eval(t),input);
    }
    static float digitalAverage(float u,float v,double fu,double fv) noexcept {
        const double d=double(u)-double(v);
        if(std::abs(d)<.015){const double m=(double(u)+double(v))*.5;const double t=digitalSlope(m);
            return float(.9866*(t-t*(1.-t*t)*d*d/12.));}
        return float(.9866*(fu-fv)/d);
    }
    static float averageAnalog(float u,float v) noexcept {
        return 1.15f*(u+v)/(std::sqrt(1.f+u*u)+std::sqrt(1.f+v*v));
    }
    static float antialias(float x,float old,float drive,float analog) noexcept {
        const float u=x*drive,v=old*drive;
        const float a=analog>0.f?averageAnalog(u,v):0.f;
        const float d=analog<1.f?digitalAverage(u,v,digitalPrimitive(u),digitalPrimitive(v)):0.f;
        return analog*a+(1.f-analog)*d+.5f*(x-old);
    }
    static float reduction(float db,float threshold,float ratio,float knee) noexcept {
        const float slope=1.f-1.f/std::max(1.f,ratio), over=db-threshold;
        if(knee>0.001f && std::abs(over)<knee*.5f) {float d=over+knee*.5f;return slope*d*d/(2.f*knee);}
        return slope*std::max(0.f,over);
    }
    void process(float* left,float* right,int n) noexcept {
        if(n<=0) return;
        const bool stable=std::all_of(ramps.begin(),ramps.end(),[](const Ramp& r){return r.remaining==0;});
        if(right) dispatch<2>(left,right,n,stable);
        else dispatch<1>(left,right,n,stable);
    }
    template<size_t Channels> void dispatch(float* left,float* right,int n,bool stable) noexcept {
        if(ramps[6].remaining==0 && ramps[6].current==1.f) {
            if(stable) processImpl<1,Channels,true>(left,right,n);
            else processImpl<1,Channels,false>(left,right,n);
        } else if(ramps[6].remaining==0 && ramps[6].current==0.f) {
            if(stable) processImpl<0,Channels,true>(left,right,n);
            else processImpl<0,Channels,false>(left,right,n);
        } else processImpl<-1,Channels,false>(left,right,n);
    }
    void updateGain(const std::array<float,12>& p) noexcept {
        if(p[11]!=cachedMakeup){cachedMakeup=p[11];cachedGain=std::pow(10.f,p[11]*.05f);}
        if(p[8]!=cachedThreshold || p[10]!=cachedKnee){cachedThreshold=p[8];cachedKnee=p[10];lowerKnee=std::pow(10.f,(p[8]-.5f*p[10])*.05f);upperKnee=std::pow(10.f,(p[8]+.5f*p[10])*.05f);thresholdLinear=std::pow(10.f,p[8]*.05f);}
    }
    template<int Mode,size_t channels,bool Stable> void processImpl(float* left,float* right,int n) noexcept {
        std::array<float,12> p{};
        if constexpr(Stable) {
            for(size_t j=0;j<p.size();++j)p[j]=ramps[j].current;
            updateGain(p);
        }
        for(int i=0;i<n;++i){
            if constexpr(!Stable) {
                for(size_t j=0;j<p.size();++j)p[j]=ramps[j].next();
                updateGain(p);
            }
            float dry[2]={left[i],channels==2?right[i]:0.f};
            float band[4][2]{};
            for(size_t c=0;c<channels;++c){
                if(!std::isfinite(dry[c])) dry[c]=0;
                dry[c]=std::clamp(dry[c],-1.e6f,1.e6f);
                const float l=splitLow[c].low(dry[c],aLow), rest=dry[c]-l;
                const float m=splitHigh[c].low(rest,aHigh);
                band[0][c]=rest; band[1][c]=l; band[2][c]=m; band[3][c]=rest-m;
            }
            float delta[2][2]{};
            const float gain=cachedGain;
            const bool sameDrive=std::abs(p[7]-previousDrive)<=0.f;
            const bool digital=Mode==0 || (Mode<0 && p[6]<1.f), analog=Mode==1 || (Mode<0 && p[6]>0.f);
            for(size_t b=0;b<4;++b){
                float shaped[2]{},peak=0;
                for(size_t c=0;c<channels;++c){
                    const float x=band[b][c];
                    const float u=x*p[7],v=previous[b][c]*p[7];
                    float a=0.f;
                    if(analog){const float root=std::sqrt(1.f+u*u);
                        const float oldRoot=sameDrive&&previousAnalogValid?previousAnalogRoot[b][c]:std::sqrt(1.f+v*v);
                        a=1.15f*(u+v)/(root+oldRoot);previousAnalogRoot[b][c]=root;}
                    float d=0.f;
                    if(digital){const double f=digitalPrimitive(u);
                        const double old=sameDrive&&previousDigitalValid?previousDigital[b][c]:digitalPrimitive(v);
                        d=digitalAverage(u,v,f,old);previousDigital[b][c]=f;}
                    shaped[c]=(digital?(analog?p[6]*a+(1.f-p[6])*d:d):a)+.5f*(x-previous[b][c]);previous[b][c]=x;
                    peak=std::max(peak,std::abs(shaped[c]));
                }
                float target=1.f;
                if(peak>lowerKnee && p[9]>1.f){
                    // Above the knee the dB-domain transfer simplifies to a
                    // linear amplitude power law (one transcendental, not two).
                    if(peak>=upperKnee || p[10]<=.001f)
                        target=std::pow(thresholdLinear/peak,1.f-1.f/p[9]);
                    else {const float db=20.f*std::log10(peak);target=std::pow(10.f,-.05f*reduction(db,p[8],p[9],p[10]));}
                }
                auto& env=envelope[b];
                const float recovery=releaseFast+(releaseSlow-releaseFast)*p[6]*std::clamp((1.f-env)*2.f,0.f,1.f);
                const float coeff=target<env?attack:recovery;
                env=target+(env-target)*coeff;
                for(size_t c=0;c<channels;++c)delta[b==0?0:1][c]+=(shaped[c]*env*gain-band[b][c])*p[b];
            }
            previousDrive=p[7];previousDigitalValid=digital;previousAnalogValid=analog;
            left[i]=dry[0]+p[4]*((1.f-p[5])*delta[0][0]+p[5]*delta[1][0]);
            if constexpr(channels==2)right[i]=dry[1]+p[4]*((1.f-p[5])*delta[0][1]+p[5]*delta[1][1]);
        }
    }
};
}
