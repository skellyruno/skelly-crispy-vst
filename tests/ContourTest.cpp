#include "CrispyDSP.h"
#include <iostream>
#include <vector>
#include <random>
#include <cstdlib>
#include <limits>
void check(bool ok,const char* m){if(!ok){std::cerr<<"FAIL "<<m<<'\n';std::exit(1);}}
using crispy::Engine;using crispy::Controls;
constexpr double pi=3.14159265358979323846;
int main(){
    // Independent numerical integration of the bounded transfer, including
    // cross-knee, opposite-sign, coincident and quiet samples.
    std::mt19937 rng(1337);std::uniform_real_distribution<float> u(-5,5);
    double maxError=0;
    for(int k=0;k<4096;++k){float a=u(rng),b=k%3==0?a+1.e-6f:u(rng);if(k%7==0){a*=1.e-6f;b*=1.e-6f;}
        double integral=0;constexpr int N=512;for(int i=0;i<=N;++i){const double x=double(a)+(double(b)-a)*i/N;const double y=std::clamp(x,-1.,1.);const double f=y-2.*y*y*y/3.+y*y*y*y*y/5.;integral+=(i==0||i==N?1:(i%2?4:2))*f;}integral/=3.*N;
        maxError=std::max(maxError,std::abs(integral-Engine::contourAverage(a,b)));}
    check(maxError<1.e-6,"analytic contour integration");
    // Factorization must match the previous double-precision primitive path,
    // including opposite sign, close, knee-boundary and subnormal inputs.
    for(int i=0;i<200000;++i){
        float a=u(rng)*.2f,b=u(rng)*.2f;
        if(i%7==0)b=-a;
        if(i%11==0)b=a+1.e-5f;
        if(i%13==0)a=(i%2?1.f:-1.f);
        if(i%17==0){a*=1.e-20f;b*=1.e-20f;}
        double d=double(a)-double(b);
        float reference=std::abs(d)<1.e-5?float(Engine::contourShape((double(a)+double(b))*.5)):
            float((Engine::contourPrimitive(a)-Engine::contourPrimitive(b))/d);
        check(std::abs(reference-Engine::contourAverage(a,b))<1.e-7f,"factored contour equivalence");
    }
    double minImprove=1.e9,maxH3=0;
    for(int f:{3907,5303,7103})for(float drive:{2.f,3.f,5.f}){
        constexpr int N=48000;double alias[2]{},h3[2]{};Engine e;e.updateContour(drive);
        for(int mode=0;mode<2;++mode){double energy=0;double re[13]{},im[13]{};
            float old=.6f*float(std::sin(-2*pi*f/N));
            for(int i=0;i<N;++i){float x=.6f*float(std::sin(2*pi*f*i/N));double y=(mode?e.contourScale*Engine::contourAverage(x*e.contourDrive,old*e.contourDrive):Engine::averageAnalog(x*drive,old*drive))+.5f*(x-old);old=x;energy+=y*y/N;
                for(int h=1;h*f<N/2;h+=2){re[h]+=y*std::cos(2*pi*f*h*i/N);im[h]+=y*std::sin(2*pi*f*h*i/N);}}
            double fund=2*(re[1]*re[1]+im[1]*im[1])/(double(N)*N),remaining=energy;
            for(int h=1;h*f<N/2;h+=2)remaining-=2*(re[h]*re[h]+im[h]*im[h])/(double(N)*N);
            alias[mode]=std::max(1.e-15,remaining)/fund;h3[mode]=10*std::log10(2*(re[3]*re[3]+im[3]*im[3])/(double(N)*N*fund));}
        minImprove=std::min(minImprove,10*std::log10(alias[0]/alias[1]));maxH3=std::max(maxH3,std::abs(h3[0]-h3[1]));}
    check(minImprove>3.,"moderate-drive mid/high foldback suppression");check(maxH3<1.6,"third harmonic retained");
    for(double rate:{44100.,48000.,96000.,192000.}){
        Controls c;c.harmonic=1;c.multiband=1;c.analog=1;Engine e,f;e.prepare(rate,c);f.prepare(rate,c);
        check(e.protectTransient(.5f)<.6f,"onset guard");for(int i=0;i<int(rate*.25);++i)e.protectTransient(.5f);check(e.protectTransient(.5f)>.99f,"guard recovers on steady peak");e.prepare(rate,c);
        std::vector<float> l(4097),r(4097),q(4097),z(4097);
        for(int block=0;block<20;++block){c.harmonic=float(block%2);c.analog=float((block/3)%2);c.mix=block%4==3?0.f:1.f;c.drive=1.f+block%10;c.multiband=float((block/2)%2);e.set(c);f.set(c);
            for(size_t i=0;i<l.size();++i){l[i]=q[i]=.7f*std::sin(float(i+block*4097)*.07f);r[i]=z[i]=.3f*std::cos(float(i)*.123f);}
            e.process(l.data(),r.data(),int(l.size()));for(size_t i=0;i<q.size();i+=73)f.process(q.data()+i,z.data()+i,int(std::min(size_t(73),q.size()-i)));
            for(size_t i=0;i<l.size();++i)check(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i]-q[i])<2.e-6f&&std::abs(r[i]-z[i])<2.e-6f,"contour stereo/automation block invariance");}
        c.harmonic=1;c.analog=1;c.mix=0;e.prepare(rate,c);float x[]={-.8f,0,.2f,.7f};e.process(x,nullptr,4);check(x[0]==-.8f&&x[1]==0&&x[2]==.2f&&x[3]==.7f,"exact dry with contour");
        c.mix=1;e.prepare(rate,c);float bad[]={std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()};e.process(bad,nullptr,4);for(float v:bad)check(std::isfinite(v),"finite extreme inputs");
    }
    std::cout<<"PASS contour integral error="<<maxError<<" minimum foldback improvement="<<minImprove<<" dB max H3 change="<<maxH3<<" dB; transient recovery, exact dry and automated partition equality\n";
}
