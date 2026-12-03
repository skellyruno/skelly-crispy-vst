#include "CrispyDSP.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>
void require(bool pass,const char* message){if(!pass){std::cerr<<"FAIL "<<message<<'\n';std::exit(1);}}
int main(){
    using namespace crispy;
    // Gain computer: monotonicity, knee continuity and expected hard-knee slope.
    for(float ratio:{1.f,2.f,4.f,20.f})for(float knee:{0.f,6.f,24.f}){
        float prev=0.f;
        for(int n=0;n<=720;++n){float db=-72.f+.1f*n;float gr=Engine::reduction(db,-24.f,ratio,knee);require(gr>=prev-1e-5f,"monotonic knee");prev=gr;}
        for(float boundary:{-24.f-knee*.5f,-24.f+knee*.5f}){
            float below=Engine::reduction(boundary-.001f,-24.f,ratio,knee),above=Engine::reduction(boundary+.001f,-24.f,ratio,knee);
            require(std::abs(above-below)<.003f,"continuous gain computer");
        }
        require(std::abs(Engine::reduction(0,-24,ratio,knee)-24.f*(1.f-1.f/ratio))<1e-5f,"ratio slope");
    }
    constexpr double pi=3.141592653589793;
    for(double sr:{44100.,48000.,96000.,192000.})for(float analog:{0.f,1.f}){
        Controls c;c.analog=analog;c.multiband=1;c.threshold=-30;c.knee=0;c.ratio=8;c.drive=3;c.makeup=0;
        Engine e;e.prepare(sr,c);
        float lowest=1.f;
        // High-frequency bursts drive the high-band envelope, with a silence recovery interval.
        for(int i=0;i<int(sr*.15);++i){float x=.45f*float(std::sin(2*pi*6000*i/sr));e.process(&x,nullptr,1);lowest=std::min(lowest,e.envelope[3]);}
        require(lowest<.8f,"compressor engages");
        float before=e.envelope[3];
        for(int i=0;i<int(sr*.7);++i){float x=0;e.process(&x,nullptr,1);require(std::isfinite(x),"finite release");}
        require(e.envelope[3]>before && e.envelope[3]>.98f,"compressor recovery");
        // Frequency-selective treatment: single-band protected low frequencies versus high frequencies.
        c.multiband=0;c.ratio=1;c.intensity=.8f;c.makeup=0;
        auto energy=[&](float freq){Engine a;a.prepare(sr,c);double residual=0,original=0;for(int i=0;i<int(sr*.3);++i){float in=.1f*float(std::sin(2*pi*freq*i/sr)),x=in;a.process(&x,nullptr,1);if(i>int(sr*.1)){residual+=double(x-in)*(x-in);original+=double(in)*in;}}return std::sqrt(residual/original);};
        const double bass=energy(40),high=energy(1800);require(bass<high*.5,"bass-selective protection");
        std::cout<<sr<<" Hz "<<(analog?"Analog":"Digital")<<" min envelope="<<lowest<<" recovered="<<e.envelope[3]<<" bass residual="<<bass<<" high residual="<<high<<'\n';
    }
    std::cout<<"PASS knee continuity, ratio slope, program recovery, low frequency protection\n";
}
