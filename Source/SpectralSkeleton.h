#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "CelestialSkull.h"
namespace crispy {
namespace anatomy {
// Immutable anatomical mesh. Software depth buffer and interpolated normals;
// all rendering is confined to the message thread, never the audio callback.
struct Vec {float x{},y{},z{}; Vec operator+(Vec b)const{return{x+b.x,y+b.y,z+b.z};} Vec operator-(Vec b)const{return{x-b.x,y-b.y,z-b.z};} Vec operator*(float s)const{return{x*s,y*s,z*s};}};
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit(Vec a){return a*(1.f/std::sqrt(std::max(1.e-8f,dot(a,a))));}
inline constexpr float pi=3.14159265359f;
struct Vertex{Vec p,n;int group;}; struct Face{int a,b,c;};
struct Mesh {
 std::vector<Vertex> vertices;std::vector<Face> faces;
 void join(int first,int rings,int sides){for(int j=1;j<rings;++j)for(int i=0;i<sides;++i){int a=first+(j-1)*sides+i,b=first+(j-1)*sides+(i+1)%sides,c=a+sides,d=b+sides;faces.push_back({a,b,c});faces.push_back({b,d,c});}}
 void tube(const std::vector<Vec>& p,const std::vector<float>& r,int group,int sides=8,float oval=1.f){int first=int(vertices.size());for(size_t j=0;j<p.size();++j){auto t=unit(p[std::min(j+1,p.size()-1)]-p[j?j-1:0]);auto a=unit(cross(t,std::abs(t.z)<.92f?Vec{0,0,1}:Vec{0,1,0})),b=unit(cross(t,a));for(int i=0;i<sides;++i){float angle=2*pi*i/sides,c=std::cos(angle),s=std::sin(angle);vertices.push_back({p[j]+(a*c+b*(s*oval))*r[j],unit(a*c+b*(s/oval)),group});}}join(first,int(p.size()),sides);}
 void shaft(Vec a,Vec b,float radius,int group){std::vector<Vec> p;std::vector<float> r;constexpr float profile[]={.15f,1.05f,.65f,.59f,1.0f,.15f};for(int i=0;i<6;++i){p.push_back(a+(b-a)*(float(i)/5.f));r.push_back(radius*profile[i]);}tube(p,r,group,radius<1.5f?5:8);}
 void ellipsoid(Vec c,Vec r,int group){constexpr int rings=5,sides=8;int first=int(vertices.size());for(int j=0;j<=rings;++j){float t=pi*j/rings;for(int i=0;i<sides;++i){float a=2*pi*i/sides;Vec n{std::sin(t)*std::cos(a),std::cos(t),std::sin(t)*std::sin(a)};vertices.push_back({c+Vec{n.x*r.x,n.y*r.y,n.z*r.z},unit({n.x/r.x,n.y/r.y,n.z/r.z}),group});}}join(first,rings+1,sides);}
 // Thick, concave iliac wings, sealed around the perimeter.
 void hip(float s){constexpr int rows=6,cols=9,layer=(rows+1)*(cols+1);int first=int(vertices.size());for(int side=0;side<2;++side)for(int j=0;j<=rows;++j)for(int k=0;k<=cols;++k){float t=float(j)/rows,u=float(k)/cols,a=-1.05f+2.1f*u;float x=5+16.8f*std::sin(pi*u)*(1-.50f*t)+2.f*t,y=19+16*t-5.8f*std::sin(pi*u)*(1-t)+2.5f*std::cos(pi*u),z=7+7*std::cos(a)-12*t+(side?1.f:-1.f)*(1.25f+.65f*std::sin(pi*u));vertices.push_back({{s*x,y,z},unit({s*.24f*std::cos(a),-.34f*(1-t),side?1.f:-1.f}),0});}for(int side=0;side<2;++side)for(int j=0;j<rows;++j)for(int k=0;k<cols;++k){int a=first+side*layer+j*(cols+1)+k,b=a+1,c=a+cols+1,d=c+1;faces.push_back({a,b,c});faces.push_back({b,d,c});}auto edge=[&](int a,int b){a+=first;b+=first;faces.push_back({a,b,a+layer});faces.push_back({b,b+layer,a+layer});};for(int k=0;k<cols;++k){edge(k,k+1);edge(rows*(cols+1)+k,rows*(cols+1)+k+1);}for(int j=0;j<rows;++j){edge(j*(cols+1),(j+1)*(cols+1));edge(j*(cols+1)+cols,(j+1)*(cols+1)+cols);}}
};
inline const Mesh& model(){static const auto model=[] {Mesh m;
 for(int i=0;i<21;++i){float t=float(i)/20.f,y=-62+86*t,z=5+5*std::sin(t*pi)-3*t;m.ellipsoid({0,y,z},{2.6f+1.3f*t,1.85f,2.6f},0);m.ellipsoid({0,y+1,z+2.2f},{1.2f,1.5f,2},0);}
 m.shaft({0,-59,5},{0,-46,7},2.8f,0);m.shaft({0,-44,-12},{0,-8,-15},2.6f,0);
 for(int side:{-1,1}){float s=float(side);int arm=side<0?1:2,leg=side<0?3:4,fore=arm+4,shin=leg+4;
  for(int rib=0;rib<12;++rib){float q=float(rib)/11,ry=-45+rib*4.1f,rx=10+16.3f*std::sin(pi*(.10f+.80f*q)),rz=8.4f+5.5f*std::sin(pi*q),end=rib<7?pi:pi-(rib-6)*.22f;std::vector<Vec> p;std::vector<float> r;for(int j=0;j<=12;++j){float t=float(j)/12,a=t*end;p.push_back({s*(2.5f+rx*std::sin(a)),ry+7.2f*std::sin(a)+4.5f*t,rz*std::cos(a)-1});r.push_back((1.48f-.48f*q)*(.70f+.30f*std::sin(pi*t)));}m.tube(p,r,0,6,.85f);}
  m.tube({{0,-48,-11},{s*11,-51,-9},{s*20,-49,-4},{s*28,-45,0}},{1.8f,2.05f,1.8f,2.1f},0);m.ellipsoid({s*19,-35,8},{5.4f,11.2f,1.7f},0);
  Vec sh{s*28,-45,0},el{s*39,-12,-1},wr{s*47,14,-8};m.ellipsoid(sh,{3.4f,3.7f,3.5f},arm);m.shaft(sh,el,2.8f,arm);m.ellipsoid(el,{2.7f,2.8f,2.6f},arm);m.shaft(el+Vec{s*1.4f,0,-1.3f},wr+Vec{s*1.4f,0,-1.3f},1.55f,fore);m.shaft(el+Vec{-s*1.1f,0,1.4f},wr+Vec{-s*1.1f,0,1.4f},1.35f,fore);m.ellipsoid(wr,{2.8f,2.2f,1.5f},fore);
  for(int i=0;i<4;++i){float x=(i-1.5f)*1.65f;Vec a=wr+Vec{s*x,1.8f,0},b=a+Vec{s*1.1f,5.2f,-.4f},c=b+Vec{s*.9f,3.7f-float(std::abs(i-1))*.5f,-1.1f};m.shaft(a,b,.78f,fore);m.shaft(b,c,.62f,fore);m.shaft(c,c+Vec{s*.4f,2.4f,-1},.52f,fore);}m.shaft(wr+Vec{-s*2.1f,1,0},wr+Vec{-s*5.2f,5,-2},.91f,fore);m.shaft(wr+Vec{-s*5.2f,5,-2},wr+Vec{-s*5.7f,8,-3},.70f,fore);
  m.hip(s);m.tube({{s*5,21,7},{s*13,16,12},{s*20,19,9},{s*17,27,4}},{1.65f,1.85f,1.7f,1.2f},0,8,.7f);m.tube({{s*16,29,2},{s*17,34,-4},{s*12,41,-9},{s*5,39,-12},{s*2,35,-11},{s*9,32,-5},{s*16,29,2}},{2.9f,2.8f,2,1.8f,2.1f,2.5f,2.9f},0);
  Vec hip{s*13,36,0},knee{s*(side<0?18.f:12.f),68,side<0?-8.f:5.f},ankle{s*(side<0?23.f:9.f),98,side<0?1.f:7.f};m.ellipsoid(hip,{3.6f,3.4f,3.2f},leg);m.shaft(hip,knee,3.5f,leg);m.ellipsoid(knee+Vec{0,0,-2.8f},{2.9f,3.8f,2},leg);m.shaft(knee,ankle,2.3f,shin);m.shaft(knee+Vec{s*3.1f,0,2},ankle+Vec{s*2.1f,0,1},1.25f,shin);m.ellipsoid(ankle,{2.9f,2.8f,2.8f},shin);for(int i=0;i<5;++i){float x=(i-2.f)*1.35f;Vec a=ankle+Vec{x,1.5f,-2},b=a+Vec{x*.16f,3,-5},c=b+Vec{x*.1f,.8f,-3.5f-.45f*(4-i)};m.shaft(a,b,.88f,shin);m.shaft(b,c,.68f,shin);}}
 m.ellipsoid({0,25,6},{4.8f,8.2f,3.2f},0);return m;}();return model;}
struct Screen{float x,y,z,light;};
inline Vec ry(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x+s*p.z,p.y,c*p.z-s*p.x};}
inline Vec rx(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{p.x,c*p.y-s*p.z,s*p.y+c*p.z};}
inline Vec rz(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
inline float edge(float ax,float ay,float bx,float by,float x,float y){return(bx-ax)*(y-ay)-(by-ay)*(x-ax);}
inline juce::Image render(float yaw,float pitch,float phase,float energy){constexpr int w=256,h=288;constexpr float scale=1.2f;juce::Image im(juce::Image::ARGB,w,h,true);juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);static thread_local std::vector<float> depth(size_t(w*h));std::fill(depth.begin(),depth.end(),1.e9f);auto& mesh=model();static thread_local std::vector<Screen> pts;pts.clear();pts.reserve(mesh.vertices.size());Vec light=unit({-.55f,-.65f,-.85f}),rim=unit({.75f,.1f,-.45f});// Two articulated segments per limb, pivoting around the actual joints.
 const std::array<Vec,9> pivot{{{}, {-28,-45,0},{28,-45,0},{-13,36,0},{13,36,0},{-39,-12,-1},{39,-12,-1},{-18,68,-8},{12,68,5}}};
 const std::array<float,9> swing{{0.f,.15f+.12f*std::sin(phase),-.08f+.10f*std::cos(phase),-.04f+.10f*std::sin(phase+.7f),.04f+.09f*std::cos(phase+.4f),-.17f+.10f*std::cos(phase),.16f+.12f*std::sin(phase),.22f+.13f*std::sin(phase+.4f),-.14f+.10f*std::cos(phase)}};
 struct Rotation {float c,s;Vec p;Vec turn(Vec v)const{return{c*v.x-s*v.y,s*v.x+c*v.y,v.z};}};
 std::array<Rotation,9> limb{};for(size_t i=0;i<limb.size();++i)limb[i]={std::cos(swing[i]),std::sin(swing[i]),pivot[i]};
 const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
 auto camera=[&](Vec v){float z=cy*v.z-sy*v.x;return Vec{cy*v.x+sy*v.z,cp*v.y-sp*z,sp*v.y+cp*z};};
 const float loosen=(1.f-juce::jlimit(0.f,1.f,energy*2.3f))*(.5f+.5f*std::sin(phase*.95f));
 for(auto v:mesh.vertices){size_t i=size_t(v.group);auto p=v.p,n=v.n;
     if(i){auto apply=[&](size_t j){p=limb[j].turn(p-limb[j].p)+limb[j].p;n=limb[j].turn(n);};apply(i);if(i>4)apply(i-4);const size_t parent=i>4?i-4:i;float sign=(parent%2==1)?-1.f:1.f;p.x+=sign*loosen*(parent<=2?1.8f:1.2f);}
     p=camera(p);n=camera(n);float k=280.f/(280.f+p.z),g=1-std::abs(n.z);pts.push_back({w*.5f+p.x*scale*k,h*.5f+p.y*scale*k,p.z,(.19f+.70f*std::max(0.f,dot(n,light))+.16f*g*g*std::max(0.f,dot(n,rim)))*(.9f+.1f*energy)});}
 const auto& shades=[]()->const std::array<juce::Colour,256>& {static const auto lut=[] {std::array<juce::Colour,256> colors{};for(size_t i=0;i<colors.size();++i){float k=float(i)/255.f;colors[i]=juce::Colour::fromFloatRGBA(.12f+.77f*k,.19f+.73f*k,.17f+.65f*k,1.f);}return colors;}();return lut;}();
 for(auto f:mesh.faces){auto a=pts[size_t(f.a)],b=pts[size_t(f.b)],c=pts[size_t(f.c)];float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);if(std::abs(area)<.001f)continue;int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x})))),y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(h-1,int(std::ceil(std::max({a.y,b.y,c.y}))));float inv=1.f/area;for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){float u=edge(b.x,b.y,c.x,c.y,x+.5f,y+.5f)*inv,v=edge(c.x,c.y,a.x,a.y,x+.5f,y+.5f)*inv,t=1-u-v;if(u<0||v<0||t<0)continue;float z=a.z*u+b.z*v+c.z*t;size_t idx=size_t(y*w+x);if(z>=depth[idx])continue;depth[idx]=z;float k=juce::jlimit(0.f,1.f,a.light*u+b.light*v+c.light*t);pixels.setPixelColour(x,y,shades[size_t(juce::roundToInt(k*255.f))]);}}
 return im;}
struct PoseCache {
    juce::Image frame;float lastPhase=-1.f,lastEnergy=-1.f;
    const juce::Image& get(float yaw,float pitch,float phase,float energy){
        float level=float(juce::roundToInt(juce::jlimit(0.f,1.f,energy)*12.f))/12.f;
        if(!frame.isValid() || std::abs(phase-lastPhase)>.00001f || std::abs(level-lastEnergy)>.00001f){frame=render(yaw,pitch,phase,level);lastPhase=phase;lastEnergy=level;}
        return frame;
    }
};
} // namespace anatomy
inline void drawSkeleton(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy,anatomy::PoseCache& cache){juce::Graphics::ScopedSaveState saved(g);g.reduceClipRegion(area.toNearestInt());g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/240.f).translated(area.getX(),area.getY()));float yaw=.03f+.37f*std::sin(phase),pitch=.055f*std::cos(phase),bob=4.f*std::sin(phase*2.f);auto mist=juce::Colour(0xff9dc6b5),pearl=juce::Colour(0xffe5ead4);
 juce::ColourGradient aura(mist.withAlpha(.15f+.08f*energy),107,121,mist.withAlpha(0.f),187,121,true);g.setGradientFill(aura);g.fillEllipse(28,34,158,174);
 for(int k=0;k<9;++k){juce::Path p;for(int j=0;j<=48;++j){float t=float(j)/48,a=6.8f*t+phase*2+k*.7f,r=(19+k*5.f)*std::sin(anatomy::pi*t),x=107+r*std::cos(a),y=219-200*t+bob+5*std::sin(a);if(j==0)p.startNewSubPath(x,y);else p.lineTo(x,y);}g.setColour(mist.withAlpha(.022f+.012f*energy));g.strokePath(p,juce::PathStrokeType(10));g.setColour(mist.withAlpha(.044f+.025f*energy));g.strokePath(p,juce::PathStrokeType(.75f));}
 const auto& body=cache.get(yaw,pitch,phase,energy);const float reveal=.83f+.17f*juce::jlimit(0.f,1.f,energy*2.6f);g.setOpacity(reveal);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImage(body,{0.f,bob,214.f,240.f});auto head=anatomy::rx(anatomy::ry({0,-80,3},yaw),pitch);float scale=280/(280+head.z);skull3d::draw(g,{107+head.x*scale,120+head.y*scale+bob},yaw,reveal);g.setOpacity(1);
 for(int i=0;i<28;++i){float t=std::fmod(float(i)/28+phase*.159155f,1.f),a=i*2.399963f+phase*2,r=29+30*std::sin(t*anatomy::pi);g.setColour(pearl.withAlpha(.16f+.22f*energy));g.fillEllipse(107+std::cos(a)*r,220-t*204+bob,.9f,.9f);}}
} // namespace crispy
