#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#if !defined(CRISPY_FORCE_SCALAR_GAIN) && (defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2))
#include <emmintrin.h>
#define CRISPY_SSE2_GAIN 1
#endif

// Zero reported latency, no heap allocation. The nonlinear residual is
// antiderivative-averaged; the linear signal remains at the original sample.
namespace crispy {
struct Controls {
    float intensity=.5f, low=.5f, mid=.5f, high=.5f, mix=1.f;
    float multiband=0.f, analog=1.f, drive=3.f, threshold=-24.f, ratio=2.5f, knee=12.f, makeup=5.f;
    float harmonic=0.f; // opt-in; legacy state and default remain original
    float warmth=0.f; // opt-in; original Contour remains unchanged
    float refine=0.f; // optional adaptive harmonic refinement and level matching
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
    int silentSamples=0,silenceStart=1,silenceEnd=2;
    float silenceSlope=1.f;
    Ramp harmonicRamp{},warmRamp{},refineRamp{};
    double levelDry=0.,levelWet=0.,levelGain=1.,levelTarget=1.,levelPole=0.,levelSmooth=0.;
    int levelClock=0,levelInterval=1;
    bool refineActive=false;
    std::array<Split,2> purityLP1{},purityLP2{},purityLP3{};
    std::array<float,2> purityPower{};
    float purityCoef=0.f;
    std::array<Split,2> warmLow{},warmLow2{},warmDC{};
    bool warmActive=false;
    float warmCachedDrive=-1.f;
    float warmLP=0.f,warmHP=0.f,warmPeakFall=0.f,warmRmsPole=0.f,warmGatePole=0.f;
    std::array<float,2> warmPeak{},warmPower{},warmGate{};
    std::array<float,4> warmDrive{},warmScale{};
    float contourDrive=0.f,contourScale=0.f,contourCachedDrive=-1.f;
    float fastPeak=0.f,slowPeak=0.f,fastFall=0.f,slowRise=0.f,slowFall=0.f;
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
        silentSamples=0;silenceStart=std::max(1,int(sampleRate*.012));silenceEnd=std::max(silenceStart+1,int(sampleRate*.024));
        silenceSlope=1.f/float(silenceEnd-silenceStart);
        aLow=coef(200); aHigh=coef(4000); attack=pole(5); releaseFast=pole(55); releaseSlow=pole(150);
        fastFall=pole(12);slowRise=pole(22);slowFall=pole(90);fastPeak=slowPeak=0.f;contourCachedDrive=-1.f;
        harmonicRamp.reset(harmonicValue(c),int(sampleRate*.020));
        warmRamp.reset(warmValue(c),int(sampleRate*.020));
        refineRamp.reset(refineValue(c),int(sampleRate*.020));
        purityCoef=coef(350);levelPole=std::exp(-1.0/(sampleRate*.450));levelSmooth=std::exp(-1.0/(sampleRate*.180));levelInterval=std::max(1,int(sampleRate*.010));resetRefine();
        resetWarm();warmCachedDrive=-1.f;warmLP=coef(230);warmHP=coef(8);warmPeakFall=pole(250);warmRmsPole=pole(100);warmGatePole=pole(80);warmPeak={};warmPower={};warmGate={};
        splitLow={}; splitHigh={}; previous={}; previousDigital={}; previousAnalogRoot={}; previousDrive=-1.f; previousDigitalValid=false;previousAnalogValid=false; envelope.fill(1.f);
        cachedMakeup=-1.f; cachedThreshold=1.f; cachedKnee=-1.f;
        (void) digitalTable(); // immutable lookup is initialized off the audio thread
        auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].reset(v[i],int(sampleRate*.020));
    }
    static float harmonicValue(const Controls& c) noexcept {return std::isfinite(c.harmonic)?std::clamp(c.harmonic,0.f,1.f):0.f;}
    static float warmValue(const Controls& c) noexcept {return std::isfinite(c.warmth)?std::clamp(c.warmth,0.f,1.f):0.f;}
    static float refineValue(const Controls& c) noexcept {return std::isfinite(c.refine)?std::clamp(c.refine,0.f,1.f):0.f;}
    void set(const Controls& c) noexcept { auto v=values(c); for(size_t i=0;i<v.size();++i) ramps[i].set(v[i]); harmonicRamp.set(harmonicValue(c));warmRamp.set(warmValue(c));refineRamp.set(refineValue(c)); }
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
    // Bounded C2 quintic transfer: derivative (1-u^2)^2 in [-1,1],
    // zero outside. Its analytic primitive enables ADAA without oversampling.
    static double contourShape(double u) noexcept {
        const double x=std::clamp(u,-1.,1.),q=x*x;
        return x*(1.+q*(-2./3.+q/5.));
    }
    static double contourPrimitive(double u) noexcept {
        const double a=std::abs(u),x=std::min(a,1.),q=x*x;
        return q*(.5+q*(-1./6.+q/30.))+(8./15.)*std::max(0.,a-1.);
    }
    static float contourAverage(float u,float v) noexcept {
        if(u>=1.f && v>=1.f)return 8.f/15.f;
        if(u<=-1.f && v<=-1.f)return -8.f/15.f;
        const double d=double(u)-double(v);
        if(std::abs(d)<1.e-5)return float(contourShape((double(u)+double(v))*.5));
        // Inside the polynomial knee the divided difference factors exactly.
        // Avoid two primitive evaluations and a divide on typical vocal samples.
        if(std::abs(u)<=1.f && std::abs(v)<=1.f){
            const double x=u,y=v,xx=x*x,yy=y*y;
            return float((x+y)*(.5-(xx+yy)/6.+(xx*xx+xx*yy+yy*yy)/30.));
        }
        return float((contourPrimitive(u)-contourPrimitive(v))/d);
    }
    void updateContour(float drive) noexcept {
        if(std::abs(drive-contourCachedDrive)<=0.f)return;
        contourCachedDrive=drive;
        contourDrive=.9f*std::sqrt(drive)+.065f*drive-.18f;
        // Calibrate nominal .6 input against the legacy Analog curve.
        const float u=.6f*drive;
        contourScale=1.15f*u/std::sqrt(1.f+u*u)/float(contourShape(.6*contourDrive));
    }
    void updateWarm(float drive) noexcept {
        if(std::abs(drive-warmCachedDrive)<=0.f)return;
        warmCachedDrive=drive;
        for(size_t b=0;b<4;++b){const float factor=b==1?.87f:(b==3?.45f:.72f);warmDrive[b]=contourDrive*factor;warmScale[b]=contourScale*float(contourShape(.6*contourDrive)/contourShape(.6*warmDrive[b]));}
    }
    void resetWarm() noexcept {
        warmActive=false;warmLow={};warmLow2={};warmDC={};warmPeak={};warmPower={};warmGate={};
    }
    void resetRefine() noexcept {levelDry=levelWet=0.f;levelGain=levelTarget=1.f;levelClock=0;refineActive=false;purityLP1={};purityLP2={};purityLP3={};purityPower={};}
    float compensate(float dryPower,float wetPower,float amount) noexcept {
        // The linked estimator sees the mixed output before the user's makeup.
        // Slow energy integration avoids tracking waveform periods; silence holds
        // the correction rather than raising noise. 10 ms control-rate updates.
        levelDry=dryPower+(levelDry-dryPower)*levelPole;
        levelWet=wetPower+(levelWet-wetPower)*levelPole;
        if(++levelClock>=levelInterval){levelClock=0;
            if(levelDry>1.e-7f && levelWet>1.e-7f)
                levelTarget=std::clamp(std::sqrt(levelDry/levelWet),.3548134,1.4125375);
        }
        levelGain=levelTarget+(levelGain-levelTarget)*levelSmooth;
        return 1.f+amount*float(levelGain-1.);
    }
    float protectTransient(float peak) noexcept {
        fastPeak=peak>fastPeak?peak:peak+(fastPeak-peak)*fastFall;
        slowPeak=fastPeak+(slowPeak-fastPeak)*(fastPeak>slowPeak?slowRise:slowFall);
        return 1.f-.5f*std::clamp((fastPeak-slowPeak)/std::max(fastPeak,.02f),0.f,1.f);
    }
    // Only consecutive exact-zero input samples count. Quiet audio is never gated.
    // Fade the short filter/DC tail, then discard signal history so knob edits
    // cannot bring a stopped transport's old residual back. Keep gain ramps.
    void silenceOutput(float dryL,float dryR,float& l,float* r) noexcept {
        if(std::abs(dryL)>0.f || std::abs(dryR)>0.f){silentSamples=0;return;}
        if(silentSamples<silenceEnd){
            ++silentSamples;
            if(silentSamples==silenceEnd){
                splitLow={};splitHigh={};previous={};previousDigital={};previousAnalogRoot={};
                previousDigitalValid=previousAnalogValid=false;
                warmLow={};warmLow2={};warmDC={};warmPeak={};warmPower={};warmGate={};
                purityLP1={};purityLP2={};purityLP3={};purityPower={};
            }
        }
        if(silentSamples>=silenceEnd){l=0.f;if(r)*r=0.f;}
        else if(silentSamples>silenceStart){const float fade=float(silenceEnd-silentSamples)*silenceSlope;l*=fade;if(r)*r*=fade;}
    }
    static float reduction(float db,float threshold,float ratio,float knee) noexcept {
        const float slope=1.f-1.f/std::max(1.f,ratio), over=db-threshold;
        if(knee>0.001f && std::abs(over)<knee*.5f) {float d=over+knee*.5f;return slope*d*d/(2.f*knee);}
        return slope*std::max(0.f,over);
    }
    void process(float* left,float* right,int n) noexcept {
        if(n<=0) return;
        const bool stable=refineRamp.remaining==0 && warmRamp.remaining==0 && harmonicRamp.remaining==0 && std::all_of(ramps.begin(),ramps.end(),[](const Ramp& r){return r.remaining==0;});
        // A steady Digital path does not need any contour state or branches.
        // A pending mode/compatibility transition still runs the full path.
        const bool digitalOnly=ramps[6].remaining==0 && ramps[6].current<=0.f
            && harmonicRamp.remaining==0 && warmRamp.remaining==0 && refineRamp.remaining==0;
        const bool useContour=!digitalOnly && (harmonicRamp.remaining>0 || harmonicRamp.current>0.f || warmRamp.remaining>0 || refineRamp.remaining>0);
        if(useContour){
            if(right) dispatch<2,true>(left,right,n,stable);
            else dispatch<1,true>(left,right,n,stable);
        } else {
            fastPeak=slowPeak=0.f;
            if(warmActive)resetWarm();
            if(refineActive)resetRefine();
            if(right) dispatch<2,false>(left,right,n,stable);
            else dispatch<1,false>(left,right,n,stable);
        }
    }
    template<size_t Channels,bool Contour> void dispatch(float* left,float* right,int n,bool stable) noexcept {
        if(ramps[6].remaining==0 && ramps[6].current>=1.f) {
            if(stable){
                if constexpr(Contour){
                    if(harmonicRamp.current>=1.f && warmRamp.current>=1.f && refineRamp.current>=1.f){processImpl<1,Channels,true,true,true>(left,right,n);return;}
                }
                processImpl<1,Channels,true,Contour>(left,right,n);
            } else processImpl<1,Channels,false,Contour>(left,right,n);
        } else if(ramps[6].remaining==0 && ramps[6].current<=0.f) {
            if(stable) processImpl<0,Channels,true,Contour>(left,right,n);
            else processImpl<0,Channels,false,Contour>(left,right,n);
        } else processImpl<-1,Channels,false,Contour>(left,right,n);
    }
    void updateGain(const std::array<float,12>& p) noexcept {
        if(std::abs(p[11]-cachedMakeup)>0.f){cachedMakeup=p[11];cachedGain=std::pow(10.f,p[11]*.05f);}
        if(std::abs(p[8]-cachedThreshold)>0.f || std::abs(p[10]-cachedKnee)>0.f){cachedThreshold=p[8];cachedKnee=p[10];lowerKnee=std::pow(10.f,(p[8]-.5f*p[10])*.05f);upperKnee=std::pow(10.f,(p[8]+.5f*p[10])*.05f);thresholdLinear=std::pow(10.f,p[8]*.05f);}
    }
    // All four linked-band detectors share the same gain-curve parameters.
    // SSE2 computes the dB curve in parallel. The log2 approximation uses
    // range reduction to [sqrt(1/2),sqrt(2)] and the convergent atanh series;
    // exp2 uses a nearest-integer exponent plus a seventh-order polynomial.
    // All arguments are bounded normal floats (peak is floored before log).
#if defined(CRISPY_SSE2_GAIN)
    static __m128 choose(__m128 mask,__m128 yes,__m128 no) noexcept {
        return _mm_or_ps(_mm_and_ps(mask,yes),_mm_andnot_ps(mask,no));
    }
    static __m128 log2Positive(__m128 x) noexcept {
        const __m128 one=_mm_set1_ps(1.f);
        const auto bits=_mm_castps_si128(x);
        const auto exponent=_mm_sub_epi32(_mm_srli_epi32(bits,23),_mm_set1_epi32(127));
        __m128 m=_mm_castsi128_ps(_mm_or_si128(_mm_and_si128(bits,_mm_set1_epi32(0x007fffff)),_mm_set1_epi32(0x3f800000)));
        const auto high=_mm_cmpgt_ps(m,_mm_set1_ps(1.41421356237f));
        m=choose(high,_mm_mul_ps(m,_mm_set1_ps(.5f)),m);
        const auto e=_mm_add_ps(_mm_cvtepi32_ps(exponent),_mm_and_ps(high,one));
        const auto z=_mm_div_ps(_mm_sub_ps(m,one),_mm_add_ps(m,one));
        const auto q=_mm_mul_ps(z,z);
        auto p=_mm_set1_ps(1.f/9.f);
        for(float c:{1.f/7.f,1.f/5.f,1.f/3.f,1.f}) p=_mm_add_ps(_mm_set1_ps(c),_mm_mul_ps(q,p));
        return _mm_add_ps(e,_mm_mul_ps(_mm_mul_ps(_mm_set1_ps(2.88539008178f),z),p));
    }
    static __m128 exp2Bounded(__m128 x) noexcept {
        // Explicit round-to-nearest with truncation, independent of MXCSR rounding mode.
        const auto negative=_mm_cmplt_ps(x,_mm_setzero_ps());
        const auto e=_mm_cvttps_epi32(_mm_add_ps(x,choose(negative,_mm_set1_ps(-.5f),_mm_set1_ps(.5f))));
        const auto f=_mm_mul_ps(_mm_sub_ps(x,_mm_cvtepi32_ps(e)),_mm_set1_ps(.6931471805599453f));
        auto p=_mm_set1_ps(1.f/5040.f);
        for(float c:{1.f/720.f,1.f/120.f,1.f/24.f,1.f/6.f,.5f,1.f,1.f}) p=_mm_add_ps(_mm_set1_ps(c),_mm_mul_ps(f,p));
        return _mm_mul_ps(p,_mm_castsi128_ps(_mm_slli_epi32(_mm_add_epi32(e,_mm_set1_epi32(127)),23)));
    }
#endif
    void computeTargets(const float* peaks,float* targets,const std::array<float,12>& p) const noexcept {
#if defined(CRISPY_SSE2_GAIN)
        const __m128 one=_mm_set1_ps(1.f),zero=_mm_setzero_ps();
        const auto peak=_mm_loadu_ps(peaks);
        const auto active=_mm_cmpgt_ps(peak,_mm_set1_ps(lowerKnee));
        if(p[9]<=1.f || _mm_movemask_ps(active)==0){_mm_storeu_ps(targets,one);return;}
        const auto db=_mm_mul_ps(log2Positive(_mm_max_ps(peak,_mm_set1_ps(1.e-9f))),_mm_set1_ps(6.020599913279624f));
        const auto over=_mm_sub_ps(db,_mm_set1_ps(p[8]));
        auto reductionDb=_mm_max_ps(over,zero);
        if(p[10]>.001f){
            const auto half=_mm_set1_ps(.5f*p[10]);
            const auto kneeMask=_mm_and_ps(_mm_cmpgt_ps(over,_mm_sub_ps(zero,half)),_mm_cmplt_ps(over,half));
            const auto d=_mm_add_ps(over,half);
            reductionDb=choose(kneeMask,_mm_mul_ps(_mm_mul_ps(d,d),_mm_set1_ps(.5f/p[10])),reductionDb);
        }
        const auto target=exp2Bounded(_mm_mul_ps(reductionDb,_mm_set1_ps(-.1660964047443681f*(1.f-1.f/p[9]))));
        _mm_storeu_ps(targets,choose(active,target,one));
#else
        for(size_t b=0;b<4;++b){const float peak=peaks[b];targets[b]=1.f;
            if(peak>lowerKnee && p[9]>1.f){
                if(peak>=upperKnee || p[10]<=.001f) targets[b]=std::min(1.f,std::pow(thresholdLinear/peak,1.f-1.f/p[9]));
                else targets[b]=std::pow(10.f,-.05f*reduction(20.f*std::log10(peak),p[8],p[9],p[10]));
            }
        }
#endif
    }
    template<int Mode,size_t channels,bool Stable,bool Contour=true,bool Unified=false> void processImpl(float* left,float* right,int n) noexcept {
        std::array<float,12> p{};
        float cContour=0.f,cWarmth=0.f,cRefine=0.f,cWarmBlend=0.f,cBlend=0.f,amount=0.f;
        auto character=[&]() noexcept {
            if constexpr(Contour){
                cContour=(Stable?harmonicRamp.current:harmonicRamp.next())*p[6];
                cWarmth=(Stable?warmRamp.current:warmRamp.next())*cContour;
                cRefine=(Stable?refineRamp.current:refineRamp.next())*cWarmth;
                if(cRefine>0.f)refineActive=true;else if(refineActive)resetRefine();
                if(cContour>0.f){updateContour(p[7]);cWarmBlend=cWarmth/cContour;cBlend=cContour/p[6];}
                else fastPeak=slowPeak=0.f;
                if(cWarmth>0.f){updateWarm(p[7]);warmActive=true;}else if(warmActive)resetWarm();
                if(cRefine>0.f){const float activity=(1.f-p[5])*p[0]+p[5]*std::max({p[1],p[2],p[3]});amount=cRefine*std::min(1.f,8.f*p[4]*activity);}
            }
        };
        if constexpr(Stable) {
            for(size_t j=0;j<p.size();++j)p[j]=ramps[j].current;
            updateGain(p);character();
        }
        for(int i=0;i<n;++i){
            if constexpr(!Stable) {
                for(size_t j=0;j<p.size();++j)p[j]=ramps[j].next();
                updateGain(p);character();
            }
            const float contour=Unified?1.f:cContour,warmth=Unified?1.f:cWarmth,refine=Unified?1.f:cRefine;
            const float warmBlend=Unified?1.f:cWarmBlend,blend=Unified?1.f:cBlend;
            float dry[2]={left[i],channels==2?right[i]:0.f};
            float band[4][2]{};
            for(size_t c=0;c<channels;++c){
                if(!std::isfinite(dry[c])) dry[c]=0;
                dry[c]=std::clamp(dry[c],-1.e6f,1.e6f);
                const float l=splitLow[c].low(dry[c],aLow), rest=dry[c]-l;
                const float m=splitHigh[c].low(rest,aHigh);
                band[0][c]=rest; band[1][c]=l; band[2][c]=m; band[3][c]=rest-m;
            }
            float transientMix=1.f;
            if constexpr(Contour) if(contour>0.f)transientMix=1.f-contour*(1.f-protectTransient(std::max(std::abs(dry[0]),std::abs(dry[1]))));
            float delta[2][2]{},makeupPart[2][2]{};
            const float gain=cachedGain;
            const bool sameDrive=std::abs(p[7]-previousDrive)<=0.f;
            const bool digital=Mode==0 || (Mode<0 && p[6]<1.f), analog=Mode==1 || (Mode<0 && p[6]>0.f);
            const bool legacyAnalog=!Unified && analog && contour<p[6];
            float allShaped[4][2]{},peaks[4]{},targets[4]{};
            for(size_t b=0;b<4;++b){
                auto& shaped=allShaped[b];float peak=0;
                for(size_t c=0;c<channels;++c){
                    const float x=band[b][c];
                    const float u=x*p[7],v=previous[b][c]*p[7];
                    float a=0.f;
                    if(legacyAnalog){const float root=std::sqrt(1.f+u*u);
                        const float oldRoot=sameDrive&&previousAnalogValid?previousAnalogRoot[b][c]:std::sqrt(1.f+v*v);
                        a=1.15f*(u+v)/(root+oldRoot);previousAnalogRoot[b][c]=root;}
                    if constexpr(Contour) if(contour>0.f){
                        float alt=0.f;
                        if(warmBlend<1.f)alt=contourScale*contourAverage(x*contourDrive,previous[b][c]*contourDrive);
                        if(warmBlend>0.f){const float warm=warmScale[b]*contourAverage(x*warmDrive[b],previous[b][c]*warmDrive[b]);alt=warmBlend>=1.f?warm:alt+warmBlend*(warm-alt);}
                        a=legacyAnalog?a+blend*(alt-a):alt;
                    }
                    float d=0.f;
                    if(digital){const double f=digitalPrimitive(u);
                        const double old=sameDrive&&previousDigitalValid?previousDigital[b][c]:digitalPrimitive(v);
                        d=digitalAverage(u,v,f,old);previousDigital[b][c]=f;}
                    shaped[c]=(digital?(analog?p[6]*a+(1.f-p[6])*d:d):a)+.5f*(x-previous[b][c]);previous[b][c]=x;
                    peak=std::max(peak,std::abs(shaped[c]));
                }
                peaks[b]=peak;
            }
            computeTargets(peaks,targets,p);
            for(size_t b=0;b<4;++b){
                const float target=targets[b];const auto& shaped=allShaped[b];
                auto& env=envelope[b];
                const float recovery=releaseFast+(releaseSlow-releaseFast)*p[6]*std::clamp((1.f-env)*2.f,0.f,1.f);
                const float coeff=target<env?attack:recovery;
                env=target+(env-target)*coeff;
                for(size_t c=0;c<channels;++c){
                    delta[b==0?0:1][c]+=(shaped[c]*env*gain-band[b][c])*p[b]*transientMix;
                    if constexpr(Contour) if(refine>0.f && gain>1.f)makeupPart[b==0?0:1][c]+=shaped[c]*env*(gain-1.f)*p[b]*transientMix;
                }
            }
            if constexpr(Contour) if(warmth>0.f)for(size_t c=0;c<channels;++c){
                const float low=warmLow2[c].low(warmLow[c].low(dry[c],warmLP),warmLP);
                const float q=std::min(1.f,low*low*contourDrive*contourDrive);
                const float even=q*(2.f-q);
                const float centered=even-warmDC[c].low(even,warmHP);
                // Even-order coloration is local to the fundamental region; never square broadband audio.
                const float power=low*low;
                auto& peak=warmPeak[c];peak=std::max(power,peak*warmPeakFall);
                auto& mean=warmPower[c];mean=power+(mean-power)*warmRmsPole;
                const float confidence=mean>1.e-8f?std::clamp((2.50f-peak/std::max(mean,1.e-8f))*2.5f,0.f,1.f):0.f;
                auto& gate=warmGate[c];gate=confidence+(gate-confidence)*warmGatePole;
                // Boost the even component only for the most coherent fundamentals.
                // The gate is already slowly smoothed; taper hard on mixed material.
                float rich=1.f;
                if(refine>0.f){
                    const float hp=dry[c]-purityLP1[c].low(dry[c],purityCoef);
                    const float hp2=hp-purityLP2[c].low(hp,purityCoef);
                    const float hh=hp2-purityLP3[c].low(hp2,purityCoef);
                    auto& upper=purityPower[c];upper=hh*hh+(upper-hh*hh)*warmRmsPole;
                    const float purity=std::clamp((.0025f-upper/std::max(mean,1.e-8f))/.002f,0.f,1.f);
                    rich+=refine*.085f*std::clamp((gate-.80f)*5.f,0.f,1.f)*purity;
                }
                const float added=0.13f*contourScale*centered*warmth*transientMix*gate*rich;
                delta[0][c]+=p[0]*added;delta[1][c]+=p[1]*added;
            }
            previousDrive=p[7];previousDigitalValid=digital;previousAnalogValid=legacyAnalog;
            left[i]=dry[0]+p[4]*((1.f-p[5])*delta[0][0]+p[5]*delta[1][0]);
            if constexpr(channels==2)right[i]=dry[1]+p[4]*((1.f-p[5])*delta[0][1]+p[5]*delta[1][1]);
            if constexpr(Contour) if(refine>0.f){
                float dryPower=0.f,wetPower=0.f;
                for(size_t c=0;c<channels;++c){const float y=c==0?left[i]:right[i];const float unmade=y-p[4]*((1.f-p[5])*makeupPart[0][c]+p[5]*makeupPart[1][c]);dryPower+=dry[c]*dry[c];wetPower+=unmade*unmade;}
                const float correction=compensate(dryPower,wetPower,amount);
                left[i]*=correction;if constexpr(channels==2)right[i]*=correction;
            }
            silenceOutput(dry[0],dry[1],left[i],channels==2?right+i:nullptr);
        }
    }
};
}

#if defined(CRISPY_SSE2_GAIN)
#undef CRISPY_SSE2_GAIN
#endif
