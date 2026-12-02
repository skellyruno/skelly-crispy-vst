#pragma once
#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace crispy::skull3d {
// Small, analytic CSG sculpture. Camera rays intersect anatomical ellipsoids;
// the eye sockets, nasal cavity and jaw opening actually subtract volume.
// The quantised camera views are cached on the UI thread only.
struct Vec {
    float x,y,z;
    Vec operator+(Vec v) const noexcept {return {x+v.x,y+v.y,z+v.z};}
    Vec operator-(Vec v) const noexcept {return {x-v.x,y-v.y,z-v.z};}
    Vec operator*(float s) const noexcept {return {x*s,y*s,z*s};}
};
inline float dot(Vec a,Vec b) noexcept {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec unit(Vec a) noexcept {return a*(1.f/std::sqrt(juce::jmax(1.e-9f,dot(a,a))));}
struct Shape {Vec c,r;bool cut;};
inline const auto& sculpture() {
    static const auto model=[] {
        std::array<Shape,30> shapes{};size_t i=0;
        auto add=[&](Vec c,Vec r,bool cut=false){shapes[i++]={c,r,cut};};
        add({0,-6,1},{12.5f,14.5f,12.5f});
        add({0,2,-5},{10.8f,9.f,8.5f});
        for(float s:{-1.f,1.f}) {
            add({s*8.5f,2.5f,-6},{4.8f,4.5f,5.5f});
            add({s*6.8f,11.f,-2},{3.f,6.4f,5.f});
        }
        add({0,9,-6},{7.5f,4.f,5.6f});
        add({0,15,-5},{8.6f,4.4f,5.7f});
        // Subtract overlapping cavities from the front; no painted-on eyes.
        for(float s:{-1.f,1.f}) {
            add({s*5.4f,-1.5f,-11.8f},{4.5f,4.4f,7.6f},true);
            add({s*10.6f,7.5f,-7.2f},{3.1f,2.6f,4.8f},true);
        }
        add({0,4.3f,-12.0f},{2.9f,4.1f,7.8f},true);
        add({0,12,-10.4f},{6.7f,2.0f,6.f},true);
        // Individual incisors follow the dental arch, with genuine dark gaps.
        for(int j=0;j<8;++j) {
            const float x=(float(j)-3.5f)*1.65f,z=-11.8f+.052f*x*x;
            add({x,10.6f,z},{.76f,1.28f,1.25f});
            add({x,13.7f,z+.3f},{.73f,1.08f,1.2f});
        }
        return shapes;
    }();
    return model;
}
inline Vec local(Vec p,const Shape& s) noexcept {
    return {(p.x-s.c.x)/s.r.x,(p.y-s.c.y)/s.r.y,(p.z-s.c.z)/s.r.z};
}
inline juce::Image render(float yaw) {
    constexpr int w=100,h=124;
    juce::Image im(juce::Image::ARGB,w,h,true);
    juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);
    const float cs=std::cos(yaw),sn=std::sin(yaw);
    const auto inverse=[&](Vec p){return Vec{p.x*cs-p.z*sn,p.y,p.x*sn+p.z*cs};};
    const Vec d=inverse({0,0,1});
    const Vec light=unit(inverse({-.48f,-.65f,-.78f}));
    const Vec rim=unit(inverse({.78f,.12f,-.2f}));
    struct Event {float t;const Shape* s;int step;};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        Vec o=inverse({(float(x)+.5f-w*.5f)*.32f,(float(y)+.5f-h*.5f)*.32f,-50.f});
        std::array<Event,60> ev{};size_t count=0;
        for(const auto& s:sculpture()) {
            if(s.r.x<=0.f)continue;
            Vec q=local(o,s),v{d.x/s.r.x,d.y/s.r.y,d.z/s.r.z};
            const float a=dot(v,v),b=dot(q,v),c=dot(q,q)-1.f,disc=b*b-a*c;
            if(disc<=0.f)continue;
            const float root=std::sqrt(disc);
            ev[count++]={(-b-root)/a,&s,1};ev[count++]={(-b+root)/a,&s,-1};
        }
        std::sort(ev.begin(),ev.begin()+count,[](Event a,Event b){return a.t<b.t;});
        int positive=0,negative=0;
        for(size_t k=0;k<count;++k) {
            const auto e=ev[k];
            if(e.s->cut)negative+=e.step;else positive+=e.step;
            if(e.t<0.f || positive<=0 || negative>0)continue;
            const Vec p=o+d*e.t,q=local(p,*e.s);
            Vec n=unit({q.x/e.s->r.x,q.y/e.s->r.y,q.z/e.s->r.z});if(e.s->cut)n=n*(-1.f);
            const float lambert=juce::jmax(0.f,dot(n,light));
            const float edge=std::pow(1.f-juce::jlimit(0.f,1.f,-dot(n,d)),2.f);
            const float scatter=juce::jmax(0.f,dot(n,rim));
            const float pore=.95f+.05f*std::sin(p.x*9.f+p.y*12.f)*std::sin(p.z*13.f);
            const float base=(e.s->cut?.10f:.30f)+(e.s->cut?.30f:.63f)*lambert;
            const float reflection=(e.s->cut?.03f:.13f)*edge*scatter;
            const float a=base*pore;
            pixels.setPixelColour(x,y,juce::Colour::fromFloatRGBA(juce::jlimit(0.f,1.f,a*.91f+reflection*.40f),juce::jlimit(0.f,1.f,a*.97f+reflection),juce::jlimit(0.f,1.f,a*.89f+reflection*.86f),1.f));
            break;
        }
    }
    return im;
}
inline void draw(juce::Graphics& g,juce::Point<float> p,float yaw,float opacity) {
    constexpr int frames=25;
    static std::array<juce::Image,frames> cache;
    const int index=juce::jlimit(0,frames-1,juce::roundToInt((yaw+.85f)*(frames-1)/1.7f));
    auto& frame=cache[size_t(index)];
    if(!frame.isValid())frame=render(-.85f+1.7f*float(index)/float(frames-1));
    juce::Graphics::ScopedSaveState guard(g);
    g.setOpacity(opacity);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(frame,juce::Rectangle<float>(32.f,39.68f).withCentre(p));
}
} // namespace crispy::skull3d
