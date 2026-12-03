#include "CrispyDSP.h"
#include <iostream>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <limits>
void check(bool x,const char* m){if(!x){std::cerr<<"FAIL "<<m<<'\n';std::exit(1);}}
// The generic path is a reference for the optimized steady-state dispatch.
// Long and irregular block partitions must preserve all ramp/history state.
void checkDispatch(){
    using namespace crispy;
    for(double rate:{44100.,48000.,96000.,192000.})for(int channels:{1,2})for(int mode:{0,1}){
        Controls c;c.analog=float(mode);c.multiband=1.f;Engine fast,reference;
        fast.prepare(rate,c);reference.prepare(rate,c);
        constexpr int N=4097;std::vector<float> a(N),b(N),l(N),r(N);
        for(int block=0;block<12;++block){
            if(block%3==1){c.analog=1.f-c.analog;c.multiband=1.f-c.multiband;c.mix=.24f;c.drive=7.f;c.threshold=-36.f;c.ratio=8.f;c.knee=0.f;c.makeup=3.f;c.intensity=.18f;c.low=.12f;c.mid=.7f;c.high=.27f;}
            if(block%3==2){c.mix=1.f;c.drive=2.f;c.threshold=-18.f;c.ratio=1.f;c.knee=13.f;c.makeup=0.f;}
            fast.set(c);reference.set(c);
            for(int i=0;i<N;++i){a[i]=l[i]=.4f*std::sin(float(i+block*N)*.187f)+.08f*std::sin(float(i)*.021f);b[i]=r[i]=.6f*a[i]+.1f*std::sin(float(i)*.273f);}
            fast.process(a.data(),channels==2?b.data():nullptr,N);
            for(int i=0;i<N;i+=73){int n=std::min(73,N-i);if(channels==2)reference.processImpl<-1,2,false>(l.data()+i,r.data()+i,n);else reference.processImpl<-1,1,false>(l.data()+i,nullptr,n);}
            for(int i=0;i<N;++i){check(a[i]==l[i],"optimized/generic dispatch left");if(channels==2)check(b[i]==r[i],"optimized/generic dispatch right");}
        }
    }
    std::cout<<"PASS steady/automated dispatch exact equality, mono/stereo, 4 rates\n";
}
// Check the unified steady-state specialization and Digital bypass against
// the generic per-sample implementation, including hidden legacy controls.
void checkUnifiedDispatch(){
    using namespace crispy;
    constexpr int N=4097;
    for(double rate:{44100.,48000.,96000.,192000.})for(int channels:{1,2}){
        Controls c;c.harmonic=c.warmth=c.refine=1.f;c.multiband=1.f;
        Engine fast,reference;fast.prepare(rate,c);reference.prepare(rate,c);
        std::vector<float> a(N),b(N),l(N),r(N);
        for(int block=0;block<40;++block){
            // Several blocks at each setting guarantee the ramps settle at
            // 192 kHz too, so both fast and transition paths are exercised.
            if(block%4==0){
                const int phase=block/4;
                c.analog=(phase%3==1)?0.f:1.f;
                c.harmonic=(phase==4)?0.f:1.f;
                c.warmth=(phase==6)?0.f:1.f;
                c.refine=(phase==8)?0.f:1.f;
                c.drive=1.f+float(phase);c.multiband=float(phase%2);
                c.mix=phase==9?0.f:1.f;c.makeup=float(phase%6);
                c.threshold=-6.f-float(phase*4);c.ratio=1.f+float(phase);
                c.knee=float(phase*2);
            }
            fast.set(c);reference.set(c);
            for(int i=0;i<N;++i){
                a[i]=l[i]=.4f*std::sin(float(i+block*N)*.071f)+.12f*std::cos(float(i)*.019f);
                b[i]=r[i]=.5f*a[i]+.1f*std::sin(float(i)*.243f);
            }
            fast.process(a.data(),channels==2?b.data():nullptr,N);
            for(int i=0;i<N;i+=113){const int n=std::min(113,N-i);
                if(channels==2)reference.processImpl<-1,2,false,true>(l.data()+i,r.data()+i,n);
                else reference.processImpl<-1,1,false,true>(l.data()+i,nullptr,n);
            }
            for(int i=0;i<N;++i){check(a[i]==l[i],"unified/generic dispatch left");if(channels==2)check(b[i]==r[i],"unified/generic dispatch right");}
        }
    }
    std::cout<<"PASS unified Analog/Digital dispatch and legacy transitions exact equality, 4 rates\n";
}
// Stopped playback must stay silent even while every sound control is moved.
// A short grace/fade preserves the filter transition; no quiet-signal gate.
void checkStoppedSilence(){
    using namespace crispy;
    for(double rate:{44100.,48000.,96000.,192000.})for(int mode:{0,1})for(int channels:{1,2}){
        Controls c;c.analog=float(mode);c.harmonic=c.warmth=c.refine=1.f;
        c.drive=9.f;c.makeup=12.f;c.multiband=1.f;Engine e,f;e.prepare(rate,c);f.prepare(rate,c);
        constexpr int N=128;float l[N]{},r[N]{},q[N]{},z[N]{};
        auto move=[&](int b){c.drive=1.f+float(b%91)*.1f;c.makeup=float(b%13);c.intensity=float(b%11)*.1f;
            c.low=float((b+3)%11)*.1f;c.mid=float((b+5)%11)*.1f;c.high=float((b+7)%11)*.1f;
            c.mix=float(b%7+4)*.1f;c.multiband=float(b%2);c.ratio=1.f+float(b%20);c.threshold=-float(b%49);c.knee=float(b%25);
            e.set(c);f.set(c);};
        for(int b=0;b<64;++b){move(b);std::fill_n(l,N,0.f);std::fill_n(r,N,0.f);e.process(l,channels==2?r:nullptr,N);
            for(int i=0;i<N;++i)check(l[i]==0.f&&(channels==1||r[i]==0.f),"cold silence under automation");}
        c=Controls{};c.analog=float(mode);c.harmonic=c.warmth=c.refine=1.f;c.drive=9.f;c.makeup=12.f;c.multiband=1.f;
        e.prepare(rate,c);f.prepare(rate,c);
        for(int b=0;b<int(rate/N);++b){for(int i=0;i<N;++i){l[i]=q[i]=.6f*std::sin(float(6.283185307*60*(b*N+i)/rate));r[i]=z[i]=l[i]*.7f;}
            e.process(l,channels==2?r:nullptr,N);f.process(q,channels==2?z:nullptr,N);}
        for(int b=0;b<int(rate*.3/N);++b){move(b);std::fill_n(l,N,0.f);std::fill_n(r,N,0.f);std::fill_n(q,N,0.f);std::fill_n(z,N,0.f);
            e.process(l,channels==2?r:nullptr,N);f.process(q,channels==2?z:nullptr,37);f.process(q+37,channels==2?z+37:nullptr,N-37);
            for(int i=0;i<N;++i){check(l[i]==q[i]&&(channels==1||r[i]==z[i]),"silence fade partition equality");
                if(b*N+i>=int(rate*.024))check(l[i]==0.f&&(channels==1||r[i]==0.f),"stopped silence after 24 ms");}}
        c.mix=0.f;e.set(c);for(int b=0;b<int(rate*.03/N)+1;++b){std::fill_n(l,N,0.f);std::fill_n(r,N,0.f);e.process(l,channels==2?r:nullptr,N);}
        std::fill_n(l,N,1.e-8f);std::fill_n(r,N,-1.e-8f);e.process(l,channels==2?r:nullptr,N);
        for(int i=0;i<N;++i)check(l[i]==1.e-8f&&(channels==1||r[i]==-1.e-8f),"quiet audio exact dry after silence");
    }
    std::cout<<"PASS stopped silence automation, 24 ms tail, quiet input, mono/stereo, four rates\n";
}
int main(){checkDispatch();checkUnifiedDispatch();checkStoppedSilence();using namespace crispy;float maxNull=0,maxStereo=0,maxPartition=0;constexpr int N=32768;for(double sr:{44100.,48000.,96000.,192000.}){std::vector<float>x(N),l(N),r(N),q(N);for(int i=0;i<N;++i)x[i]=.43f*std::sin(float(2*3.141592653589793*997*i/sr))+.11f*std::sin(float(2*3.141592653589793*80*i/sr));for(float mode:{0.f,1.f}){Controls c;c.multiband=mode;c.mix=0;Engine e;e.prepare(sr,c);l=r=x;e.process(l.data(),r.data(),N);for(int i=0;i<N;++i)maxNull=std::max(maxNull,std::abs(l[i]-x[i]));c.mix=1;c.intensity=c.low=c.mid=c.high=0;e.prepare(sr,c);l=r=x;e.process(l.data(),r.data(),N);for(int i=0;i<N;++i)maxNull=std::max(maxNull,std::abs(l[i]-x[i]));c.intensity=c.low=c.mid=c.high=.8f;c.drive=8;c.ratio=9;c.knee=0;e.prepare(sr,c);l=r=x;q=x;e.process(l.data(),r.data(),N);Engine f;f.prepare(sr,c);for(int i=0;i<N;i+=127)f.process(q.data()+i,nullptr,std::min(127,N-i));for(int i=0;i<N;++i){check(std::isfinite(l[i]),"finite");maxStereo=std::max(maxStereo,std::abs(l[i]-r[i]));maxPartition=std::max(maxPartition,std::abs(l[i]-q[i]));}c.mix=0;c.multiband=1-mode;c.analog=0;e.set(c);e.process(l.data(),r.data(),N);for(int i=0;i<N;++i)maxStereo=std::max(maxStereo,std::abs(l[i]-r[i]));}}check(maxNull==0,"dry and zero intensity exact null");check(maxStereo==0,"stereo automation equality");check(maxPartition==0,"block invariance");check(Engine::reduction(-24,-24,4,0)==0,"zero knee");{Controls c;Engine e;e.prepare(192000,c);float a[]={0,std::numeric_limits<float>::infinity(),std::numeric_limits<float>::quiet_NaN(),std::numeric_limits<float>::max(),-std::numeric_limits<float>::max()};e.process(a,nullptr,5);for(float x:a)check(std::isfinite(x),"nonfinite input guard");}std::cout<<"PASS null="<<maxNull<<" stereo="<<maxStereo<<" partition="<<maxPartition<<" rates=4 oversized=32768\n";Controls c;c.multiband=1;c.drive=8;Engine e;e.prepare(48000,c);std::vector<float>l(48000),r(48000);for(int i=0;i<48000;++i)l[i]=r[i]=.4f*std::sin(i*.1f);auto start=std::chrono::steady_clock::now();for(int i=0;i<10;++i)e.process(l.data(),r.data(),48000);std::cout<<"10 seconds synthetic stereo render: "<<std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count()<<" sec\n";}
