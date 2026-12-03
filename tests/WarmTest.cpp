#include "CrispyDSP.h"
#include <complex>
#include <iostream>
#include <limits>
#include <vector>
#include <cstdlib>
using crispy::Controls;using crispy::Engine;
constexpr double pi=3.14159265358979323846;
void check(bool ok,const char* what){if(!ok){std::cerr<<"FAIL "<<what<<'\n';std::exit(1);}}
Controls fixture(){Controls c;c.multiband=1;c.harmonic=1;c.warmth=1;c.low=.2f;c.mid=.45f;c.high=.15f;c.mix=.65f;c.drive=3;c.threshold=-19;c.ratio=2;c.knee=12;c.makeup=0;return c;}
double bin(const std::vector<float>& x,int f,int rate){std::complex<double> v{},phase{1.,0.},step=std::polar(1.,-2*pi*f/rate);for(size_t i=x.size()/2;i<x.size();++i){v+=double(x[i])*phase;phase*=step;}return std::norm(v);}
std::vector<float> render(int f,int g,int rate,float w){auto c=fixture();c.warmth=w;Engine e;e.prepare(rate,c);std::vector<float> x(size_t(rate)*2);for(size_t i=0;i<x.size();++i)x[i]=float((g?.3:.5)*std::sin(2*pi*f*i/rate)+(g?.3*std::sin(2*pi*g*i/rate):0.));e.process(x.data(),nullptr,int(x.size()));return x;}
int main(){
    for(int rate:{44100,48000,96000,192000}){
        for(auto pair:{std::array<int,2>{61,97},{127,181},{1001,1301},{61,1301}}){int f=pair[0],g=pair[1];auto old=render(f,g,rate,0),warm=render(f,g,rate,1);
            auto imd=[&](const auto& x){double v=bin(x,g-f,rate)+bin(x,f+g,rate)+bin(x,std::abs(2*f-g),rate)+bin(x,2*g-f,rate)+bin(x,2*f+g,rate)+bin(x,2*g+f,rate);return v/(bin(x,f,rate)+bin(x,g,rate));};
            check(imd(warm)<imd(old)*.9,"selected two-tone intermod reduction");}
        auto old=render(60,0,rate,0),warm=render(60,0,rate,1);double h2=10*std::log10(bin(warm,120,rate)/bin(warm,60,rate));
        check(h2>-42&&h2< -24,"bounded second harmonic");check(std::abs(10*std::log10(bin(warm,60,rate)/bin(old,60,rate)))<.4,"fundamental retention");
        auto c=fixture();Engine a,b;a.prepare(rate,c);b.prepare(rate,c);
        constexpr int N=4097;std::vector<float> l(N),r(N),u(N),v(N);
        for(int block=0;block<20;++block){c.warmth=float(block%2);c.harmonic=float((block/3)%2);c.analog=float((block/5)%2);c.mix=block%4==0?0.f:1.f;c.drive=1.f+block%10;c.multiband=float((block/2)%2);a.set(c);b.set(c);
            for(int i=0;i<N;++i){l[i]=u[i]=.7f*std::sin(float(i+block*N)*.07f);r[i]=v[i]=.3f*std::cos(float(i+block*N)*.123f);}a.process(l.data(),r.data(),N);for(int i=0;i<N;i+=73)b.process(u.data()+i,v.data()+i,std::min(73,N-i));
            for(int i=0;i<N;++i)check(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i]-u[i])<2.e-6f&&std::abs(r[i]-v[i])<2.e-6f,"warm stereo automation/partition invariance");}
        c=fixture();c.mix=0;a.prepare(rate,c);float dry[]{-.8f,0,.3f,.7f};a.process(dry,nullptr,4);check(dry[0]==-.8f&&dry[1]==0&&dry[2]==.3f&&dry[3]==.7f,"exact dry");
        c.mix=1;a.prepare(rate,c);float bad[]{std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()};a.process(bad,nullptr,4);for(float x:bad)check(std::isfinite(x),"finite extreme input");
        std::vector<float> silence(size_t(rate)*2);a.prepare(rate,c);for(int i=0;i<rate;++i)silence[size_t(i)]=.5f*float(std::sin(2*pi*60*i/rate));a.process(silence.data(),nullptr,int(silence.size()));check(std::abs(silence.back())<1.e-5f,"DC and filter tail decay");
        std::cout<<rate<<" Hz H2="<<h2<<" dBc; intermod, automation, dry and DC tests PASS\n";
    }
}
