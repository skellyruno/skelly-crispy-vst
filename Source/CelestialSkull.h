#pragma once
#include <JuceHeader.h>
#include <array>
#include <algorithm>
#include <cmath>
#include <vector>
#include "BlenderSkullMesh.h"

namespace crispy::skull3d {
// Blender-sculpted geometry, quantised and embedded in the binary. Native
// orthographic depth rendering; no Blender runtime or files in the plugin.
struct Vec {float x,y,z;};
struct Vertex {Vec p,n;float ao=1.f,visibility=1.f;};
struct Face {int a,b,c;};
struct Model {std::vector<Vertex> vertices;std::vector<Face> faces;};
inline float dot(Vec a,Vec b) noexcept {return a.x*b.x+a.y*b.y+a.z*b.z;}
inline const Model& model(){static const auto mesh=[] {
    Model m; juce::MemoryOutputStream vb,fb;
    if(!juce::Base64::convertFromBase64(vb,skullmesh::vertices)||!juce::Base64::convertFromBase64(fb,skullmesh::faces)) return m;
    if(vb.getDataSize()!=size_t(skullmesh::vertexCount)*11u||fb.getDataSize()!=size_t(skullmesh::faceCount)*6u)return m;
    juce::MemoryInputStream v(vb.getData(),vb.getDataSize(),false), f(fb.getData(),fb.getDataSize(),false);
    m.vertices.reserve(size_t(skullmesh::vertexCount));m.faces.reserve(size_t(skullmesh::faceCount));
    for(int i=0;i<skullmesh::vertexCount;++i){Vertex p{};p.p={v.readShort()*.01f,v.readShort()*.01f,v.readShort()*.01f};p.n={float(int8_t(v.readByte()))/127.f,float(int8_t(v.readByte()))/127.f,float(int8_t(v.readByte()))/127.f};p.ao=float(uint8_t(v.readByte()))/255.f;p.visibility=float(uint8_t(v.readByte()))/255.f;m.vertices.push_back(p);}
    for(int i=0;i<skullmesh::faceCount;++i){Face t{int(uint16_t(f.readShort())),int(uint16_t(f.readShort())),int(uint16_t(f.readShort()))};if(std::max({t.a,t.b,t.c})>=skullmesh::vertexCount)return Model{};m.faces.push_back(t);}return m;
}();return mesh;}
inline float edge(float ax,float ay,float bx,float by,float x,float y){return (bx-ax)*(y-ay)-(by-ay)*(x-ax);}
inline juce::Image render(float yaw,float pitch=0.f){
    constexpr int w=120,h=144;constexpr float scale=3.5f;
    juce::Image image(juce::Image::ARGB,w,h,true);juce::Image::BitmapData px(image,juce::Image::BitmapData::writeOnly);
    std::vector<float> depth(size_t(w*h),1.e8f);
    struct Screen{float x,y,z,lum;};std::vector<Screen> pts;auto& mesh=model();pts.reserve(mesh.vertices.size());
    const float cs=std::cos(yaw),sn=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);auto view=[&](Vec p){const float z=cs*p.z-sn*p.x;return Vec{cs*p.x+sn*p.z,cp*p.y-sp*z,sp*p.y+cp*z};};
    for(auto& v:mesh.vertices){auto p=view(v.p),n=view(v.n);float key=std::max(0.f,dot(n,{-.53f,-.62f,-.58f}));float rim=std::max(0.f,dot(n,{.72f,-.08f,-.53f}));float shade=(.045f+.09f*v.ao)+.78f*key*(.12f+.88f*v.visibility)+.30f*rim*std::pow(1.f-std::min(1.f,std::abs(n.z)),2.f);shade*=.38f+.62f*v.ao;
        // Attenuate occluded inner orbital walls, nose and mouth, not the
        // exterior bone. This preserves face readability at plugin size.
        if(v.p.z<-3.f&&v.p.y>-4.f&&v.p.y<5.f&&std::abs(v.p.x)>2.f&&std::abs(v.p.x)<8.4f )shade*=.53f+.47f*juce::jlimit(0.f,1.f,(-v.p.z-5.f)/4.f);
        pts.push_back({w*.5f+p.x*scale,h*.5f+p.y*scale,p.z,shade});}
    for(auto f:mesh.faces){auto a=pts[size_t(f.a)],b=pts[size_t(f.b)],c=pts[size_t(f.c)];float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);if(std::abs(area)<.0001f)continue;
        int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x}))));int y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(h-1,int(std::ceil(std::max({a.y,b.y,c.y}))));
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){float u=edge(b.x,b.y,c.x,c.y,float(x)+.5f,float(y)+.5f)/area,v=edge(c.x,c.y,a.x,a.y,float(x)+.5f,float(y)+.5f)/area,t=1.f-u-v;if(u<0.f||v<0.f||t<0.f)continue;float z=u*a.z+v*b.z+t*c.z;auto idx=size_t(y*w+x);if(z>=depth[idx])continue;depth[idx]=z;float q=juce::jlimit(0.f,1.f,u*a.lum+v*b.lum+t*c.lum);px.setPixelColour(x,y,juce::Colour::fromFloatRGBA(.039f+.92f*q,.065f+.91f*q,.057f+.86f*q,1.f));}}
    return image;
}
inline void draw(juce::Graphics& g,juce::Point<float> p,float yaw,float opacity){
    constexpr int frames=25;static std::array<juce::Image,frames> cache;
    int index=juce::jlimit(0,frames-1,juce::roundToInt((yaw+.85f)*(frames-1)/1.7f));auto& frame=cache[size_t(index)];if(!frame.isValid())frame=render(-.85f+1.7f*float(index)/float(frames-1),-.18f);
    juce::Graphics::ScopedSaveState guard(g);g.setOpacity(opacity);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImage(frame,juce::Rectangle<float>(42.f,50.4f).withCentre(p));
}
} // namespace crispy::skull3d
