#pragma once
#include <JuceHeader.h>
#include "CrispyPlanetData.h"
#include <array>
#include <cmath>
#include <vector>

namespace crispy::flow {
// Offline simulated smoke density: 24 frames, each a 56 x 80 x 44 grid.
// In the editor only, interpolate the volume in time and integrate along
// camera rays. Split the optical integral at the skeletal depth buffer.
// No live simulation, GPU context, allocations or work in processBlock.
constexpr int nx=56,ny=80,nz=44,frames=24;
constexpr int cells=nx*ny*nz;
inline const std::vector<uint8_t>& atlas() {
    static const auto a=[] {
        const auto im=juce::ImageFileFormat::loadFrom(CrispyPlanetData::flow_png,CrispyPlanetData::flow_pngSize);
        std::vector<uint8_t> data;
        if(im.getWidth()!=nx*nz||im.getHeight()!=ny*frames)return data;
        data.resize(size_t(cells*frames));
        juce::Image::BitmapData pixels(im,juce::Image::BitmapData::readOnly);
        for(int f=0;f<frames;++f)for(int z=0;z<nz;++z)for(int y=0;y<ny;++y)for(int x=0;x<nx;++x){
            const auto d=pixels.getPixelColour(z*nx+x,f*ny+y).getRed();
            data[size_t(f*cells+(z*ny+y)*nx+x)]=d;
        }
        return data;
    }();return a;
}
inline float phaseIndex(float phase) noexcept {
    constexpr float cycle=6.28318530718f;
    float p=std::fmod(phase,cycle);if(p<0.f)p+=cycle;
    return p*float(frames)/cycle;
}
inline void interpolate(float phase,std::vector<float>& density){
    const auto& a=atlas();if(a.empty()){density.clear();return;}
    density.resize(cells);const float f=phaseIndex(phase);const int i=juce::jlimit(0,frames-1,int(f));const float t=f-float(i);
    const auto* p=a.data()+i*cells;const auto* q=a.data()+((i+1)%frames)*cells;
    static const auto decode=[] {std::array<float,256> v{};for(int n=0;n<256;++n)v[size_t(n)]=float(n*n)/(255.f*255.f);return v;}();
    for(int n=0;n<cells;++n){const float first=decode[p[n]],second=decode[q[n]];density[size_t(n)]=first+(second-first)*t;}
}
struct DensitySample{float value=0.f,gradient=0.f;};
inline DensitySample sampleLit(const float* d,float x,float y,float z) noexcept {
    x=(x+82.f)*float(nx-1)/164.f;y=(y+112.f)*float(ny-1)/228.f;z=(z+68.f)*float(nz-1)/136.f;
    if(x<0.f||y<0.f||z<0.f||x>=nx-1||y>=ny-1||z>=nz-1)return {};
    const int ix=int(x),iy=int(y),iz=int(z);const float u=x-float(ix),v=y-float(iy),w=z-float(iz);
    const auto* p=d+(iz*ny+iy)*nx+ix;
    const auto lerp=[](float a,float b,float t){return a+(b-a)*t;};
    const float a=p[0],b=p[1],c=p[nx],e=p[nx+1],f=p[nx*ny],g=p[nx*ny+1],h=p[nx*ny+nx],i=p[nx*ny+nx+1];
    const float low=lerp(lerp(a,b,u),lerp(c,e,u),v),high=lerp(lerp(f,g,u),lerp(h,i,u),v);
    const float value=lerp(low,high,w);if(value<.065f)return {value,0.f};
    const float dx=lerp(lerp(b-a,e-c,v),lerp(g-f,i-h,v),w);
    const float dy=lerp(lerp(c-a,e-b,u),lerp(h-f,i-g,u),w);
    const float dz=high-low;
    const float gradient=dx*float(nx-1)*5.f/164.f+dy*float(ny-1)*5.f/228.f+dz*float(nz-1)*4.f/136.f;
    return {value,gradient};
}
struct Layers {juce::Image nearImage,farImage;};
inline Layers render(float yaw,float pitch,float phase,float energy,const std::vector<float>* bones){
    constexpr int w=96,h=108;
    Layers result{juce::Image(juce::Image::ARGB,w,h,true),juce::Image(juce::Image::ARGB,w,h,true)};
    static thread_local std::vector<float> density;interpolate(phase,density);if(density.empty())return result;
    const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
    struct Shift{float x,z;};std::array<Shift,256> bend{};
    for(int i=0;i<256;++i){const float t=juce::jlimit(0.f,1.f,(float(i)-128.f+90.f)/200.f);
        bend[size_t(i)]={-6.f*std::cos(t*3.14159265f)+4.5f*std::sin(t*6.2831853f)+3.f*std::sin(phase+t*2.f),3.4f*std::sin(t*3.14159265f)*std::sin(phase+t*3.4f)};}
    const auto* d=density.data();juce::Image::BitmapData front(result.nearImage,juce::Image::BitmapData::writeOnly),back(result.farImage,juce::Image::BitmapData::writeOnly);
    // A fixed, bounded ray march. The two segments retain independent
    // optical transmittance; light is accumulated front-to-back.
    struct Ray {float alpha=0.f,light=0.f;};
    constexpr float step=5.8f;
    static const auto opacity=[] {std::array<float,256> l{};for(int i=0;i<256;++i)l[size_t(i)]=1.f-std::exp(-.24f*float(i)/255.f);return l;}();
    const auto deposit=[&](Ray& ray,float mass,float illumination){float a=opacity[size_t(juce::jlimit(0,255,int(mass*255.f)))];float contribution=(1.f-ray.alpha)*a;ray.light+=contribution*illumination;ray.alpha+=contribution;};
    const auto encode=[](Ray r){if(r.alpha<.002f)return juce::Colours::transparentBlack;const float k=juce::jlimit(0.f,1.f,r.light/r.alpha);
        return juce::Colour(0xff418f80).interpolatedWith(juce::Colour(0xffd6f6df),k).withAlpha(juce::jlimit(0.f,.88f,r.alpha));};
    for(int y=2;y<h-2;++y)for(int x=2;x<w-2;++x){
        float bone=0.f;if(bones){const float z=(*bones)[size_t((y*336/h)*300+x*300/w)];if(z<1.e8f)bone=z;}
        const float xx=(float(x)+.5f-w*.5f)*214.f/float(w),yy=(float(y)+.5f-h*.5f)*240.f/float(h);
        Ray n,f;
        for(float z=-81.f;z<81.f;z+=step){
            const float perspective=1.f+z/280.f;
            const float vx=xx*perspective,vy=yy*perspective;
            const float py=cp*vy+sp*z,pz=-sp*vy+cp*z;
            float px=cy*vx-sy*pz,zz=sy*vx+cy*pz;
            const auto shift=bend[size_t(juce::jlimit(0,255,int(py+128.f)))];px-=shift.x;zz-=shift.z;
            const auto field=sampleLit(d,px,py,zz);const float base=field.value;if(base<.065f)continue;
            // Approximate extinction toward the shared upper-left key light;
            // highlights track the density gradient rather than the camera.
            const float lum=juce::jlimit(0.f,1.f,.22f+1.55f*field.gradient+.46f*base);
            const float mass=juce::jlimit(0.f,1.f,(base-.060f)*(.61f+.42f*energy));
            const float fraction=juce::jlimit(0.f,1.f,(bone-z)/step+.5f);
            if(fraction>0.f)deposit(n,mass*.48f*fraction,lum);
            if(fraction<1.f)deposit(f,mass*(1.f-fraction),lum);
        }
        front.setPixelColour(x,y,encode(n));back.setPixelColour(x,y,encode(f));
    }
    return result;
}
} // namespace crispy::flow
