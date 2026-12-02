#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "CelestialSkull.h"
#include "CosmicSurface.h"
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
 void tube(const std::vector<Vec>& p,const std::vector<float>& r,int group,int sides=8,float oval=1.f){int first=int(vertices.size());for(size_t j=0;j<p.size();++j){auto t=unit(p[std::min(j+1,p.size()-1)]-p[j?j-1:0]);auto a=unit(cross(t,std::abs(t.z)<.92f?Vec{0,0,1}:Vec{0,1,0})),b=unit(cross(t,a));for(int i=0;i<sides;++i){float angle=2*pi*float(i)/float(sides),c=std::cos(angle),s=std::sin(angle);vertices.push_back({p[j]+(a*c+b*(s*oval))*r[j],unit(a*c+b*(s/oval)),group});}}join(first,int(p.size()),sides);}
 void shaft(Vec a,Vec b,float radius,int group){std::vector<Vec> p;std::vector<float> r;constexpr float profile[]={.15f,1.05f,.65f,.59f,1.0f,.15f};for(int i=0;i<6;++i){p.push_back(a+(b-a)*(float(i)/5.f));r.push_back(radius*profile[i]);}tube(p,r,group,radius<1.5f?5:8);}
 void ellipsoid(Vec c,Vec r,int group){constexpr int rings=5,sides=8;int first=int(vertices.size());for(int j=0;j<=rings;++j){float t=pi*float(j)/float(rings);for(int i=0;i<sides;++i){float a=2*pi*float(i)/float(sides);Vec n{std::sin(t)*std::cos(a),std::cos(t),std::sin(t)*std::sin(a)};vertices.push_back({c+Vec{n.x*r.x,n.y*r.y,n.z*r.z},unit({n.x/r.x,n.y/r.y,n.z/r.z}),group});}}join(first,rings+1,sides);}
 // Rounded, variable-thickness iliac wings. A polar surface avoids the
 // squared edges of a rectangular patch; the two layers meet at the rim.
 void hip(float sign){constexpr int rings=7,sides=20;int first=int(vertices.size());
   auto shape=[&](float r,float a,float facing){const float sn=std::sin(a),cs=std::cos(a);float x=12.f+8.7f*r*cs*(.86f-.22f*sn),y=23.f+9.8f*r*sn;
       float z=6.f+2.6f*r*cs-3.7f*r*sn+2.f*r*r+facing*(.22f+2.f*std::sqrt(std::max(0.f,1.f-r*r)));
       return Vec{sign*x,y,z};};
   for(int side=0;side<2;++side){const float facing=side?1.f:-1.f;for(int j=0;j<=rings;++j){float r=float(j)/rings;for(int k=0;k<sides;++k){float a=2*pi*float(k)/float(sides);
       auto pos=shape(r,a,facing);auto dr=shape(std::min(1.f,r+.006f),a,facing)-shape(std::max(0.f,r-.006f),a,facing);
       auto da=shape(r,a+.006f,facing)-shape(r,a-.006f,facing);auto n=unit(cross(dr,da));if(r<.01f)n={0,0,facing};if(n.z*facing<0)n=n*(-1.f);vertices.push_back({pos,n,0});}}
       join(first+side*(rings+1)*sides,rings+1,sides);}
   for(int k=0;k<sides;++k){int a=first+rings*sides+k,b=first+rings*sides+(k+1)%sides,c=a+(rings+1)*sides,d=b+(rings+1)*sides;faces.push_back({a,b,c});faces.push_back({b,d,c});}}

};
// A deliberately asymmetrical, suspended figure. The torso, limbs and jaw
// are sculpted in the same coordinate system; joints follow the pose hierarchy.
inline const Mesh& model(){static const auto model=[] {Mesh m;
 for(int i=0;i<23;++i){float t=float(i)/22.f,y=-58+88*t,z=4+8*std::sin(t*pi)-5*t,x=3.2f*std::sin(t*pi);
    float r=2.25f+1.3f*t;m.ellipsoid({x,y,z},{r,1.75f,r*.94f},0);m.ellipsoid({x,y+.7f,z+2.2f},{1.1f,1.4f,1.8f},0);}
 m.tube({{0,-61,4},{1,-54,5},{2,-47,6}},{2.9f,2.5f,2.8f},0,8);
 // Thorax: tapered cage, true ribs meet the sternum and false ribs curve into a costal arch.
 m.tube({{0,-47,-9},{0,-43,-12},{.4f,-37,-13},{1,-28,-15},{1.6f,-19,-14},{2,-11,-12},{2,-8,-11}}, {.8f,2.7f,2.4f,2.1f,1.8f,1.5f,.3f},0,10,.40f);
 for(int side:{-1,1}){float s=float(side);int arm=side<0?1:2,leg=side<0?3:4,fore=arm+4,shin=leg+4;
  for(int rib=0;rib<12;++rib){const float q=float(rib)/11.f,ry=-45.f+float(rib)*3.65f;
   const float rx=6.9f+11.9f*std::sin(pi*(.10f+.87f*q)),rz=6.2f+6.2f*std::sin(pi*(.13f+.76f*q));
   const bool trueRib=rib<7;const float end=trueRib?pi:(rib<10?pi-float(rib-6)*.20f:pi-float(rib-6)*.37f);
   std::vector<Vec> pts;std::vector<float> radii;
   for(int j=0;j<=16;++j){const float t=float(j)/16.f,a=t*end,front=.5f-.5f*std::cos(a),lateral=std::sin(a);
     const float drop=(2.f+3.2f*q)*lateral+(trueRib?8.4f+2.2f*q:5.2f)*front;
     const float endpoint=(trueRib?1.45f:1.8f)+rx*lateral;
     const float sternumZ=-10.4f-3.8f*std::sin(pi*(.13f+.76f*q));
     const float z=(rz+2.5f)*(1.f-front)+sternumZ*front;
     pts.push_back({s*endpoint+1.5f*q,ry+drop,z});radii.push_back((1.24f-.46f*q)*(.66f+.34f*std::sin(pi*t)));}
   m.tube(pts,radii,0,8,.65f);
  }
  m.tube({{s*16,-9,-2},{s*12,-7,-7},{s*8,-7,-10},{s*4,-10,-12},{s*2,-13,-12}}, {.95f,1.1f,1.1f,1.f,.7f},0,8,.70f);
  m.tube({{0,-47,-9},{s*7,-48,-12},{s*14,-50,-10},{s*18,-47,-5},{s*22,-43,0}}, {1.7f,2.15f,1.9f,1.8f,2.f},0,10,.79f);
  m.ellipsoid({s*14,-34,9},{4.4f,9.2f,1.6f},0);
  // Asymmetric suspended arms, right palm turned inward, left hand relaxed.
  Vec sh{s*22,-43,0},el=side<0?Vec{-42,-27,-7}:Vec{38,-16,9},wr=side<0?Vec{-57,-10,-25}:Vec{49,8,-15};
  m.ellipsoid(sh,{3.5f,3.6f,3.2f},arm);m.shaft(sh,el,2.65f,arm);m.ellipsoid(el,{2.7f,2.7f,2.5f},arm);
  Vec off=unit(cross(unit(wr-el),{0,0,1}))*1.3f;
  m.shaft(el+off,wr+off,1.48f,fore);m.shaft(el-off,wr-off,1.27f,fore);m.ellipsoid(wr,{2.6f,1.9f,1.7f},fore);
  Vec hand=unit(wr-el),across=unit(cross(hand,{0,0,1}));
  for(int i=0;i<4;++i){float f=float(i)-1.5f;Vec a=wr+across*(f*1.45f),b=a+hand*4.3f+across*(f*.50f),c=b+hand*(3.2f-.35f*std::abs(f))+Vec{0,0,-1.2f};
    m.shaft(a,b,.77f,fore);m.shaft(b,c,.59f,fore);m.shaft(c,c+hand*2.3f+Vec{0,0,-1.3f},.45f,fore);}
  Vec thumb=wr-across*2.3f+hand*1.1f; m.shaft(thumb,thumb-across*2.5f+hand*3.f,.9f,fore);m.shaft(thumb-across*2.5f+hand*3.f,thumb-across*2.7f+hand*5.4f+Vec{0,0,-1},.65f,fore);
  m.hip(s);m.tube({{s*5,21,7},{s*13,16,12},{s*20,19,9},{s*17,27,4}},{1.45f,1.75f,1.65f,1.1f},0,8,.70f);
  m.tube({{s*16,29,2},{s*17,34,-4},{s*12,40,-9},{s*5,38,-12},{s*2,35,-11},{s*9,32,-5},{s*16,29,2}},{2.6f,2.7f,2.0f,1.6f,1.8f,2.2f,2.6f},0,8,.85f);
  Vec hip{s*13,36,0},knee=side<0?Vec{-25,62,-21}:Vec{17,69,8},ankle=side<0?Vec{-31,88,12}:Vec{9,101,6};
  m.ellipsoid(hip,{3.6f,3.4f,3.2f},leg);m.shaft(hip,knee,3.45f,leg);m.ellipsoid(knee+Vec{0,0,-2.5f},{2.7f,3.4f,2.f},leg);
  m.shaft(knee,ankle,2.1f,shin);m.shaft(knee+Vec{s*2.9f,0,1.6f},ankle+Vec{s*1.8f,0,1.f},1.1f,shin);m.ellipsoid(ankle,{2.6f,2.5f,2.5f},shin);
  for(int i=0;i<5;++i){float x=(float(i)-2.f)*1.23f;Vec a=ankle+Vec{x,1.2f,-2},b=a+Vec{x*.18f,2.8f,-4.7f},c=b+Vec{x*.1f,1.2f,-3.1f-.40f*float(4-i)};m.shaft(a,b,.78f,shin);m.shaft(b,c,.61f,shin);}
 }
 m.ellipsoid({0,25,6},{4.6f,7.6f,3.1f},0);return m;}();return model;}
struct Screen{float x,y,z,light;};
inline Vec ry(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x+s*p.z,p.y,c*p.z-s*p.x};}
inline Vec rx(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{p.x,c*p.y-s*p.z,s*p.y+c*p.z};}
inline Vec rz(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
inline float edge(float ax,float ay,float bx,float by,float x,float y){return(bx-ax)*(y-ay)-(by-ay)*(x-ax);}
inline juce::Image render(float yaw,float pitch,float phase,float energy){constexpr int w=300,h=336;constexpr float scale=1.40f;juce::Image im(juce::Image::ARGB,w,h,true);juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);static thread_local std::vector<float> depth(size_t(w*h));std::fill(depth.begin(),depth.end(),1.e9f);auto& mesh=model();static thread_local std::vector<Screen> pts;pts.clear();pts.reserve(mesh.vertices.size());Vec light=unit({-.57f,-.73f,-.66f}),rim=unit({.78f,-.12f,-.45f});// Two articulated segments per limb, pivoting around the actual joints.
 const std::array<Vec,9> pivot{{{}, {-22,-43,0},{22,-43,0},{-13,36,0},{13,36,0},{-42,-27,-7},{38,-16,9},{-25,62,-21},{17,69,8}}};
 const std::array<float,9> swing{{0.f,.06f+.12f*std::sin(phase),-.11f+.13f*std::cos(phase),.05f+.09f*std::sin(phase+.7f),.04f+.09f*std::cos(phase+.4f),-.10f+.15f*std::cos(phase),.09f+.16f*std::sin(phase),.10f+.15f*std::sin(phase+.4f),-.11f+.12f*std::cos(phase)}};
 struct Rotation {float c,s;Vec p;Vec turn(Vec v)const{return{c*v.x-s*v.y,s*v.x+c*v.y,v.z};}};
 std::array<Rotation,9> limb{};for(size_t i=0;i<limb.size();++i)limb[i]={std::cos(swing[i]),std::sin(swing[i]),pivot[i]};
 const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
 auto camera=[&](Vec v){float z=cy*v.z-sy*v.x;return Vec{cy*v.x+sy*v.z,cp*v.y-sp*z,sp*v.y+cp*z};};
 // Pose joints stay connected: spectral assembly is expressed by opacity, not gaps in the skeleton.
 for(auto v:mesh.vertices){size_t i=size_t(v.group);auto p=v.p,n=v.n;
     if(i){auto apply=[&](size_t j){p=limb[j].turn(p-limb[j].p)+limb[j].p;n=limb[j].turn(n);};apply(i);if(i>4)apply(i-4);}
     // Approximate thoracic self-shadow in anatomical coordinates: the rear rib
     // surfaces are less illuminated than the sternum and anterior rib arcs.
     const float thorax=(i==0 && p.y>-48.f && p.y<8.f)?1.f-.45f*juce::jlimit(0.f,1.f,(p.z+2.f)/16.f):1.f;
     p=camera(p);n=camera(n);float k=280.f/(280.f+p.z),g=1-std::abs(n.z);pts.push_back({w*.5f+p.x*scale*k,h*.5f+p.y*scale*k,p.z,(.12f+.78f*std::max(0.f,dot(n,light))+.31f*g*g*std::max(0.f,dot(n,rim)))*(.91f+.09f*energy)*thorax});}
 const auto& shades=[]()->const std::array<juce::Colour,256>& {static const auto lut=[] {std::array<juce::Colour,256> colors{};for(size_t i=0;i<colors.size();++i){float k=float(i)/255.f;colors[i]=juce::Colour::fromFloatRGBA(.085f+.85f*k,.14f+.83f*k,.12f+.78f*k,1.f);}return colors;}();return lut;}();
 for(auto f:mesh.faces){auto a=pts[size_t(f.a)],b=pts[size_t(f.b)],c=pts[size_t(f.c)];float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);if(std::abs(area)<.001f)continue;int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x})))),y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(h-1,int(std::ceil(std::max({a.y,b.y,c.y}))));float inv=1.f/area;for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){float u=edge(b.x,b.y,c.x,c.y,float(x)+.5f,float(y)+.5f)*inv,v=edge(c.x,c.y,a.x,a.y,float(x)+.5f,float(y)+.5f)*inv,t=1-u-v;if(u<0||v<0||t<0)continue;float z=a.z*u+b.z*v+c.z*t;size_t idx=size_t(y*w+x);if(z>=depth[idx])continue;depth[idx]=z;float k=juce::jlimit(0.f,1.f,a.light*u+b.light*v+c.light*t);const float taper=1.f-.60f*juce::jlimit(0.f,1.f,(float(y)/h-.61f)/.35f);pixels.setPixelColour(x,y,shades[size_t(juce::roundToInt(k*255.f))].withAlpha(taper));}}
 return im;}
struct PoseCache {
    juce::Image frame;float lastPhase=-1.f,lastEnergy=-1.f;
    const juce::Image& get(float yaw,float pitch,float phase,float energy){
        float level=float(juce::roundToInt(juce::jlimit(0.f,1.f,energy)*12.f))/12.f;
        // At 24Hz the pose changes only a fraction of a degree per tick. Reuse
        // near-identical mesh poses while the enclosing vapor and bob still animate each tick.
        if(!frame.isValid() || std::abs(phase-lastPhase)>.039f || std::abs(level-lastEnergy)>.16f){frame=render(yaw,pitch,phase,level);lastPhase=phase;lastEnergy=level;}
        return frame;
    }
};
// Static native procedural volume approximation. Its position, opacity and
// rotation are animated cheaply, while the actual bone pose remains 3D.
inline const juce::Image& apparitionVapor() {
 static const auto im=[] {constexpr int w=240,h=272;juce::Image image(juce::Image::ARGB,w,h,true);
   juce::Image::BitmapData pixels(image,juce::Image::BitmapData::writeOnly);
   for(int y=0;y<h;++y)for(int x=0;x<w;++x){const float u=(float(x)+.5f-w*.5f)/(w*.5f),v=(float(y)+.5f)/h;
     const float envelope=std::sin(pi*v),n=cosmic::fbm(u*5.8f+17.f,v*8.f+11.f);
     const float warp=cosmic::fbm(u*3.4f+5.f,v*5.f-9.f)-.5f;
     const float mid=.25f*std::sin(v*9.8f+1.1f)+.21f*warp;
     const float d1=u-mid-.19f*envelope,d2=u+mid+.25f*envelope;
     const float a=std::exp(-d1*d1/(.022f+.042f*envelope)),b=std::exp(-d2*d2/(.014f+.035f*envelope));
     const float veil=std::pow(juce::jmax(0.f,n-.14f),1.25f)*(.66f*a+.58f*b)*envelope;
     const float detail=cosmic::fbm(u*13.f+n*6.f,v*16.f-warp*6.f);
     const float density=juce::jlimit(0.f,1.f,veil*(.45f+detail*.95f)*1.45f);
     if(density>.006f){auto tint=juce::Colour(0xff438f77).interpolatedWith(juce::Colour(0xffd2eed2),juce::jlimit(0.f,1.f,density*.95f+detail*.16f));pixels.setPixelColour(x,y,tint.withAlpha(density*.70f));}
   }
   return image;}();return im;
}
} // namespace anatomy
inline void drawSkeleton(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy,anatomy::PoseCache& cache){juce::Graphics::ScopedSaveState saved(g);g.reduceClipRegion(area.toNearestInt());g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/240.f).translated(area.getX(),area.getY()));float yaw=-.22f+.21f*std::sin(phase),pitch=.045f+.075f*std::cos(phase),bob=5.f*std::sin(phase*2.f);auto mist=juce::Colour(0xff8dd6b4),pearl=juce::Colour(0xffe5ead4);g.addTransform(juce::AffineTransform::rotation(-.15f+.06f*std::sin(phase),107.f,120.f));
 juce::ColourGradient aura(mist.withAlpha(.15f+.08f*energy),107,121,mist.withAlpha(0.f),187,121,true);g.setGradientFill(aura);g.fillEllipse(28,34,158,174);
 {juce::Graphics::ScopedSaveState fog(g);g.setOpacity(.62f+.19f*energy);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
   auto bounds=juce::Rectangle<float>(28.f+5.f*std::sin(phase),24.f+bob,158.f,216.f);
   g.drawImage(anatomy::apparitionVapor(),bounds);}

 for(int k=0;k<7;++k){juce::Path p;for(int j=0;j<=48;++j){float t=float(j)/48,a=6.8f*t+phase*2+float(k)*.7f,r=(19+float(k)*5.f)*std::sin(anatomy::pi*t),x=107+r*std::cos(a),y=219-200*t+bob+5*std::sin(a);if(j==0)p.startNewSubPath(x,y);else p.lineTo(x,y);}g.setColour(mist.withAlpha(.022f+.012f*energy));g.strokePath(p,juce::PathStrokeType(14));g.setColour(mist.withAlpha(.044f+.025f*energy));g.strokePath(p,juce::PathStrokeType(.75f));}
 const auto& body=cache.get(yaw,pitch,phase,energy);const float reveal=.78f+.22f*juce::jlimit(0.f,1.f,energy*2.6f);g.setOpacity(reveal);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImage(body,{0.f,bob,214.f,240.f});auto head=anatomy::rx(anatomy::ry({0,-79,3},yaw),pitch);float scale=280/(280+head.z);skull3d::draw(g,{107+head.x*scale,120+head.y*scale+bob},yaw,reveal);g.setOpacity(1);
 {juce::Graphics::ScopedSaveState fog(g);g.reduceClipRegion(45,128,124,112);g.setOpacity(.32f+.13f*energy);g.drawImage(anatomy::apparitionVapor(),juce::Rectangle<float>(38.f-4.f*std::sin(phase),20.f+bob,138.f,220.f));}
 // A soft, tapering foreground filament crosses the apparition rather than
 // enclosing it in an artificial frame. The lower body dissolves into it.
 for(int k=0;k<3;++k){juce::Path vapor;for(int j=0;j<=60;++j){float t=float(j)/60.f;float a=phase*1.4f+t*6.5f+float(k)*.55f,r=13.f+34.f*std::sin(anatomy::pi*t);float x=107+r*std::cos(a),y=225-140*t+bob+8.f*std::sin(a);if(j==0)vapor.startNewSubPath(x,y);else vapor.lineTo(x,y);}juce::ColourGradient glow(mist.withAlpha(0.f),107,76,mist.withAlpha(0.f),107,228,false);glow.addColour(.55f,mist.withAlpha(.06f+.035f*energy));glow.addColour(.8f,mist.withAlpha(.035f));g.setGradientFill(glow);g.strokePath(vapor,juce::PathStrokeType(8.f));juce::ColourGradient silk(pearl.withAlpha(0.f),107,76,pearl.withAlpha(0.f),107,228,false);silk.addColour(.62f,pearl.withAlpha(.18f+.12f*energy));g.setGradientFill(silk);g.strokePath(vapor,juce::PathStrokeType(.75f));}
 for(int i=0;i<28;++i){float t=std::fmod(float(i)/28+phase*.159155f,1.f),a=float(i)*2.399963f+phase*2,r=29+30*std::sin(t*anatomy::pi);g.setColour(pearl.withAlpha(.16f+.22f*energy));g.fillEllipse(107+std::cos(a)*r,220-t*204+bob,.9f,.9f);}}
} // namespace crispy
