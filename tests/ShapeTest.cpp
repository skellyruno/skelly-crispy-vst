#include "CrispyDSP.h"
#include <array>
#include <iostream>
#include <complex>
#include <cstdlib>
#include <vector>
// Coherent DFT: 7kHz sine has only fundamental and third harmonic below Nyquist.
// All other non-DC energy is folded distortion (no window leakage in this test).
int main(){using crispy::Engine;constexpr int N=4800;constexpr double pi=3.141592653589793;bool passed=true;for(float a:{0.f,1.f}){for(float d:{3.f,8.f}){double energies[2]{};double aliases[2]{};for(int mode=0;mode<2;++mode){std::vector<double> y(N);float old=.6f*float(std::sin(-2*pi*7000/48000));for(int i=0;i<N;++i){float x=.6f*float(std::sin(2*pi*7000*i/48000));y[i]=mode?Engine::antialias(x,old,d,a):Engine::shape(x*d,a);old=x;energies[mode]+=y[i]*y[i]/N;}auto power=[&](int hz){std::complex<double>s{};for(int i=0;i<N;++i)s+=y[i]*std::polar(1.,-2*pi*hz*i/48000);return 2.*std::norm(s)/(N*double(N));};double fundamental=power(7000);aliases[mode]=std::max(1.e-15,energies[mode]-fundamental-power(21000))/fundamental;}double improvement=10*std::log10(aliases[0]/aliases[1]);std::cout<<(a?"Analog":"Digital")<<" drive="<<d<<" alias energy improvement="<<improvement<<" dB\n";passed &= improvement>1.;}}return passed?0:1;}
