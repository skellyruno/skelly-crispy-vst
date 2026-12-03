#include "CrispyDSP.h"
#include <complex>
#include <vector>
#include <limits>
#include <iostream>
#include <cstdlib>
using crispy::Engine;using crispy::Controls;
constexpr double pi=3.14159265358979323846;
void check(bool ok,const char* name){if(!ok){std::cerr<<"FAIL "<<name<<'\n';std::exit(1);}}
Controls settings(){Controls c;c.multiband=1;c.harmonic=1;c.warmth=1;c.low=.2f;c.mid=.45f;c.high=.15f;c.mix=.65f;c.drive=3;c.threshold=-19;c.ratio=2;c.knee=12;c.makeup=0;return c;}
double bin(const std::vector<float>& x,int f,int rate){std::complex<double> v{},phase{1.,0.},step=std::polar(1.,-2*pi*f/rate);for(size_t i=x.size()-size_t(rate);i<x.size();++i){v+=double(x[i])*phase;phase*=step;}return std::norm(v);}
std::vector<float> render(int f,int g,float other,int rate,Controls c){Engine e;e.prepare(rate,c);std::vector<float> x(size_t(rate)*5);for(size_t i=0;i<x.size();++i)x[i]=float(.36*std::sin(2*pi*f*i/rate)+other*.36*std::sin(2*pi*g*i/rate));e.process(x.data(),nullptr,int(x.size()));return x;}
double power(const std::vector<float>& x,int rate){double p=0;for(size_t i=x.size()-size_t(rate);i<x.size();++i)p+=double(x[i])*x[i];return p/rate;}
int main(){for(int rate:{44100,48000,96000,192000}){
 auto c=settings();auto old=render(60,0,0,rate,c);c.refine=1;auto rich=render(60,0,0,rate,c);
 double h2=10*std::log10((bin(rich,120,rate)/bin(rich,60,rate))/(bin(old,120,rate)/bin(old,60,rate)));
 check(h2>.6&&h2<.8,"isolated second harmonic enrichment");
 check(std::abs(10*std::log10(power(rich,rate)/(.36*.36*.5)))<.07,"settled RMS level");
 c.makeup=6;auto made=render(60,0,0,rate,c);check(power(made,rate)>power(rich,rate)*1.05,"manual makeup still active");
 c.makeup=0;
 for(auto pair:{std::array<int,2>{43,701},{61,97},{127,181},{1001,1301}}){int f=pair[0],g=pair[1];c.refine=0;auto a=render(f,g,.25f,rate,c);c.refine=1;auto b=render(f,g,.25f,rate,c);auto imd=[&](const auto& x){return (bin(x,g-f,rate)+bin(x,g+f,rate)+bin(x,std::abs(2*f-g),rate)+bin(x,2*g-f,rate))/(bin(x,f,rate)+bin(x,g,rate));};check(imd(b)<=imd(a)*1.13,"mixed-tone distortion bound");}
 // Quiet competing fundamentals are deliberately much harder than equal-level pairs.
 for(auto pair:{std::array<int,2>{41,283},{53,311},{89,233},{41,83}}){int f=pair[0],g=pair[1];c.refine=0;auto a=render(f,g,.1f,rate,c);c.refine=1;auto b=render(f,g,.1f,rate,c);auto imd=[&](const auto& x){return (bin(x,g-f,rate)+bin(x,g+f,rate)+bin(x,std::abs(2*f-g),rate)+bin(x,2*g-f,rate))/(bin(x,f,rate)+bin(x,g,rate));};check(imd(b)<=imd(a)*1.23,"quiet competing tone distortion bound");}
 Engine a,b;c=settings();c.refine=1;a.prepare(rate,c);b.prepare(rate,c);constexpr int N=4097;std::vector<float> l(N),r(N),u(N),v(N);
 for(int block=0;block<24;++block){c.refine=float(block%2);c.warmth=float((block/3)%2);c.harmonic=float((block/5)%2);c.analog=float((block/7)%2);c.mix=block%4==0?0.f:1.f;c.makeup=float(block%13);c.drive=1.f+block%10;a.set(c);b.set(c);for(int i=0;i<N;++i){l[i]=u[i]=.6f*std::sin(float(i+block*N)*.07f);r[i]=v[i]=.3f*std::cos(float(i+block*N)*.123f);}a.process(l.data(),r.data(),N);for(int i=0;i<N;i+=73)b.process(u.data()+i,v.data()+i,std::min(73,N-i));for(int i=0;i<N;++i)check(std::isfinite(l[i])&&std::isfinite(r[i])&&std::abs(l[i]-u[i])<3.e-6f&&std::abs(r[i]-v[i])<3.e-6f,"partition invariance");}
 c=settings();c.refine=1;c.mix=0;a.prepare(rate,c);float dry[]{-.8f,0,.3f,.7f};a.process(dry,nullptr,4);check(dry[0]==-.8f&&dry[1]==0&&dry[2]==.3f&&dry[3]==.7f,"zero mix exact");
 c.mix=1;c.intensity=c.low=c.mid=c.high=0;a.prepare(rate,c);float zero[]{-.8f,0,.3f,.7f};a.process(zero,nullptr,4);check(zero[0]==-.8f&&zero[1]==0&&zero[2]==.3f&&zero[3]==.7f,"zero intensity exact");
 c=settings();c.refine=1;a.prepare(rate,c);float bad[]{std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()};a.process(bad,nullptr,4);for(float x:bad)check(std::isfinite(x),"finite extremes");
 // Linked correction is bounded, slow, and does not boost after silence.
 a.prepare(rate,c);for(int i=0;i<rate*3;++i)a.compensate(.1f,.4f,1.f);check(std::abs(a.levelGain-.5f)<.001f,"linked attenuation");for(int i=0;i<rate*6;++i)a.compensate(0,0,1.f);check(std::abs(a.levelGain-.5f)<.01f,"silence holds gain");
 std::cout<<rate<<" Hz H2 boost "<<h2<<" dB; RMS, mixed-tone, automation, dry, silence PASS\n";
}}
