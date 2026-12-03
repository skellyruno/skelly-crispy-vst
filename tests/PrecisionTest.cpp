#include "CrispyDSP.h"
#include <iostream>
#include <limits>
#include <vector>
#include <random>
#include <cstdlib>
#include <iomanip>
using crispy::Engine;
void require(bool ok,const char* s){if(!ok){std::cerr<<"FAIL "<<s<<'\n';std::exit(1);}}
// Independent double reference and legacy float formula for quiet/normal/high-drive signals.
double primitive(double x){x=std::abs(x);if(x<.125){double q=x*x;return q*(.5+q*(-1./12.+q*(1./45.+q*(-17./2520.+q*31./14175.))));}return x+std::log1p(std::exp(-2*x))-.6931471805599453094;}
float oldPrimitive(float x){x=std::abs(x);if(x<.125){double q=x*x;return q*(.5+q*(-1./12.+q*(1./45.+q*(-17./2520.+q*31./14175.))));}return x+std::log1p(std::exp(-2.f*x))-.69314718056f;}
int main(){std::mt19937 rng(811);std::uniform_real_distribution<float> unit(-1,1);double worst=0;for(float scale:{.00001f,.0001f,.001f,.01f,.1f,1.f,10.f}){double oldError=0,newError=0;for(int i=0;i<40000;++i){const float u=unit(rng)*scale,v=unit(rng)*scale,d=u-v;const double exact=.9866*(std::abs(double(d))<1.e-7?std::tanh((double(u)+v)*.5):(primitive(u)-primitive(v))/double(d));const double old=.9866f*(std::abs(d)<.015f?std::tanh((u+v)*.5f):(oldPrimitive(u)-oldPrimitive(v))/d);const double now=Engine::digitalAverage(u,v,Engine::digitalPrimitive(u),Engine::digitalPrimitive(v));oldError+=(old-exact)*(old-exact);newError+=(now-exact)*(now-exact);worst=std::max(worst,std::abs(now-exact));}std::cout<<"scale="<<scale<<" old RMS error="<<std::sqrt(oldError/40000)<<" new RMS error="<<std::sqrt(newError/40000)<<'\n';require(newError<=oldError*1.05+4.e-12,"precision regression");}require(worst<2.e-5,"maximum antiderivative error");
// Stable modes and automation crossing both cached primitive branches. Compare
// sample partitions through the mode transition, including switching back.
for(double rate:{44100.,48000.,96000.,192000.}){crispy::Controls c;c.multiband=1;c.analog=0;Engine a,b;a.prepare(rate,c);b.prepare(rate,c);std::vector<float> l(4096),r(4096);for(int block=0;block<16;++block){c.analog=float(block%2);c.drive=1.f+float(block%10);c.mix=float(block%4)/3.f;a.set(c);b.set(c);for(size_t i=0;i<l.size();++i)l[i]=r[i]=unit(rng)*.2f;a.process(l.data(),nullptr,int(l.size()));for(size_t i=0;i<r.size();i+=73)b.process(r.data()+i,nullptr,int(std::min(size_t(73),r.size()-i)));for(size_t i=0;i<l.size();++i){require(std::isfinite(l[i]),"finite automation");require(std::abs(l[i]-r[i])<1.e-6f,"automation cache partition");}}}
{crispy::Controls c;c.drive=std::numeric_limits<float>::quiet_NaN();c.makeup=std::numeric_limits<float>::infinity();Engine e;e.prepare(48000,c);float x[1024]{};e.process(x,nullptr,1024);for(float y:x)require(std::isfinite(y),"malformed parameter guard");}
std::cout<<"PASS independent reference, cache automation, malformed controls; worst="<<worst<<'\n';}
