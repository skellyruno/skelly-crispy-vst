#include "CrispyDSP.h"
#include <iostream>
#include <limits>
#include <random>
#include <cstdlib>
void check(bool pass,const char* msg){if(!pass){std::cerr<<"FAIL "<<msg<<'\n';std::exit(1);}}
int main(){using namespace crispy;
    std::mt19937 rng(13017);std::uniform_real_distribution<float> unif(0,1);
    double worst=0,err2=0;int n=0;
    Engine e; Controls c;
    for(float threshold:{-48.f,-36.f,-24.f,-6.f,0.f})for(float ratio:{1.f,1.01f,2.f,4.f,20.f})for(float knee:{0.f,.0005f,.001f,.00101f,.01f,1.f,12.f,24.f}){
        c.threshold=threshold;c.ratio=ratio;c.knee=knee;
        auto p=Engine::values(c);e.prepare(48000,c);e.updateGain(p);
        for(int i=0;i<1024;++i){
            float peaks[4]={std::pow(10.f,(-180.f+300.f*unif(rng))*.05f),std::pow(10.f,(threshold+(unif(rng)-.5f)*std::max(.002f,2.f*knee))*.05f),std::pow(10.f,(-60.f+72.f*unif(rng))*.05f),0.f};
            float targets[4]{};e.computeTargets(peaks,targets,p);
            for(int j=0;j<4;++j){
                double peak=peaks[j],expected=1.;
                if(peak>double(e.lowerKnee)&&ratio>1.f){double db=20.*std::log10(peak),over=db-threshold,slope=1.-1./ratio;double red=slope*std::max(0.,over);if(knee>.001f && std::abs(over)<.5*knee){double d=over+.5*knee;red=slope*d*d/(2.*knee);}expected=std::pow(10.,-.05*red);}
                double err=std::abs(expected-targets[j]);worst=std::max(worst,err);err2+=err*err;++n;
                check(std::isfinite(targets[j])&&targets[j]>=0.f&&targets[j]<=1.f,"finite attenuation only");
            }
        }
    }
    std::cout<<"Gain curve points="<<n<<" max error="<<worst<<" rms="<<std::sqrt(err2/n)<<'\n';
    check(worst<8.e-6,"independent double reference");
}
