#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include "CelestialSkull.h"
#include "CosmicSurface.h"
#include "SpiritFlow.h"
#include "SpiritLoop.h"
namespace crispy {
namespace anatomy {
// Immutable anatomical mesh. Software depth buffer and interpolated normals;
// all rendering is confined to the message thread, never the audio callback.
struct Vec {float x{},y{},z{}; Vec operator+(Vec b)const{return{x+b.x,y+b.y,z+b.z};} Vec operator-(Vec b)const{return{x-b.x,y-b.y,z-b.z};} Vec operator*(float s)const{return{x*s,y*s,z*s};}};
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline Vec cross(Vec a,Vec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline Vec unit(Vec a){return a*(1.f/std::sqrt(std::max(1.e-8f,dot(a,a))));}
inline constexpr float pi=3.14159265359f;
struct Vertex{Vec p,n;int group;float ao=1.f,visibility=1.f;}; struct Face{int a,b,c;};
struct Mesh {
 std::vector<Vertex> vertices;std::vector<Face> faces;
 void join(int first,int rings,int sides){for(int j=1;j<rings;++j)for(int i=0;i<sides;++i){int a=first+(j-1)*sides+i,b=first+(j-1)*sides+(i+1)%sides,c=a+sides,d=b+sides;faces.push_back({a,b,c});faces.push_back({b,d,c});}}
 void tube(const std::vector<Vec>& p,const std::vector<float>& r,int group,int sides=8,float oval=1.f){int first=int(vertices.size());for(size_t j=0;j<p.size();++j){auto t=unit(p[std::min(j+1,p.size()-1)]-p[j?j-1:0]);auto a=unit(cross(t,std::abs(t.z)<.92f?Vec{0,0,1}:Vec{0,1,0})),b=unit(cross(t,a));for(int i=0;i<sides;++i){float angle=2*pi*float(i)/float(sides),c=std::cos(angle),s=std::sin(angle);vertices.push_back({p[j]+(a*c+b*(s*oval))*r[j],unit(a*c+b*(s/oval)),group});}}join(first,int(p.size()),sides);}
 void shaft(Vec a,Vec b,float radius,int group){std::vector<Vec> p;std::vector<float> r;constexpr float profile[]={.15f,1.05f,.65f,.59f,1.0f,.15f};for(int i=0;i<6;++i){p.push_back(a+(b-a)*(float(i)/5.f));r.push_back(radius*profile[i]);}tube(p,r,group,radius<1.5f?5:8);}
 void ellipsoid(Vec c,Vec r,int group){constexpr int rings=5,sides=8;int first=int(vertices.size());for(int j=0;j<=rings;++j){float t=pi*float(j)/float(rings);for(int i=0;i<sides;++i){float a=2*pi*float(i)/float(sides);Vec n{std::sin(t)*std::cos(a),std::cos(t),std::sin(t)*std::sin(a)};vertices.push_back({c+Vec{n.x*r.x,n.y*r.y,n.z*r.z},unit({n.x/r.x,n.y/r.y,n.z/r.z}),group});}}join(first,rings+1,sides);}
 // Rounded, variable-thickness iliac wings. A polar surface avoids the
 // squared edges of a rectangular patch; the two layers meet at the rim.
 void hip(float sign){constexpr int rings=7,sides=20;int first=int(vertices.size());
   auto shape=[&](float r,float a,float facing){const float sn=std::sin(a),cs=std::cos(a);float x=10.8f+6.9f*r*cs*(.86f-.22f*sn),y=24.f+8.0f*r*sn;
       float z=6.f+2.6f*r*cs-3.7f*r*sn+2.f*r*r+facing*(.20f+1.35f*std::sqrt(std::max(0.f,1.f-r*r)));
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
    float r=1.92f+1.14f*t;m.ellipsoid({x,y,z},{r,1.45f,r*.94f},0);m.ellipsoid({x,y+.7f,z+2.2f},{1.1f,1.4f,1.8f},0);}
 m.tube({{0,-68,4},{.5f,-63,3},{1.1f,-58,4},{1.6f,-53,5},{2,-47,6}},{1.9f,2.1f,2.2f,2.2f,2.4f},0,8);
 // Thorax: tapered cage, true ribs meet the sternum and false ribs curve into a costal arch.
 m.tube({{0,-47,-9},{0,-43,-12},{.4f,-37,-13},{1,-28,-15},{1.6f,-19,-14},{2,-11,-12},{2,-8,-11}}, {.7f,1.9f,1.8f,1.7f,1.5f,1.2f,.3f},0,10,.40f);
 for(int side:{-1,1}){float s=float(side);int arm=side<0?1:2,leg=side<0?3:4,fore=arm+4,shin=leg+4;
  for(int rib=0;rib<12;++rib){const float q=float(rib)/11.f,ry=-45.f+float(rib)*3.65f;
   const float rx=5.0f+10.0f*std::sin(pi*(.10f+.87f*q)),rz=5.4f+5.4f*std::sin(pi*(.13f+.76f*q));
   const bool trueRib=rib<7;const float end=trueRib?pi:(rib<10?pi-float(rib-6)*.20f:pi-float(rib-6)*.37f);
   std::vector<Vec> pts;std::vector<float> radii;
   for(int j=0;j<=16;++j){const float t=float(j)/16.f,a=t*end,front=.5f-.5f*std::cos(a),lateral=std::sin(a);
     const float drop=(3.5f+4.4f*q)*lateral+(trueRib?8.4f+2.5f*q:5.7f)*front;
     const float endpoint=(trueRib?1.45f:1.8f)+rx*lateral;
     const float sternumZ=-10.4f-3.8f*std::sin(pi*(.13f+.76f*q));
     const float z=(rz+2.5f)*(1.f-front)+sternumZ*front;
     pts.push_back({s*endpoint+1.5f*q,ry+drop,z});radii.push_back((.84f-.34f*q)*(.66f+.34f*std::sin(pi*t)));}
   m.tube(pts,radii,0,8,.65f);
  }
  m.tube({{s*12,-9,-2},{s*9.3f,-7,-7},{s*6.8f,-7,-10},{s*4,-10,-12},{s*2,-13,-12}}, {.78f,.9f,.9f,.8f,.55f},0,8,.70f);
  m.tube({{0,-47,-9},{s*4,-48,-11},{s*8,-48.3f,-11.9f},{s*12,-48.4f,-11.f},{s*16,-47.4f,-8.f},{s*19,-45.2f,-4.f},{s*22,-43,0}}, {1.25f,1.55f,1.62f,1.6f,1.5f,1.45f,1.6f},0,10,.79f);
  m.ellipsoid({s*14,-34,9},{4.4f,9.2f,1.6f},0);
  // Asymmetric suspended arms, right palm turned inward, left hand relaxed.
  Vec sh{s*22,-43,0},el=side<0?Vec{-39,-25,-12}:Vec{37,-17,13},wr=side<0?Vec{-47,-5,-29}:Vec{51,1,-7};
  m.ellipsoid(sh,{3.0f,3.1f,2.8f},arm);m.shaft(sh,el,2.15f,arm);m.ellipsoid(el,{2.35f,2.35f,2.1f},arm);
  Vec off=unit(cross(unit(wr-el),{0,0,1}))*1.3f;
  m.shaft(el+off,wr+off,1.48f,fore);m.shaft(el-off,wr-off,1.27f,fore);m.ellipsoid(wr,{2.6f,1.9f,1.7f},fore);
  Vec hand=unit(wr-el),across=unit(cross(hand,{0,0,1}));
  for(int i=0;i<4;++i){float f=float(i)-1.5f;Vec a=wr+across*(f*1.45f),b=a+hand*4.3f+across*(f*.50f),c=b+hand*(3.2f-.35f*std::abs(f))+Vec{0,0,-1.2f};
    m.shaft(a,b,.77f,fore);m.shaft(b,c,.59f,fore);m.shaft(c,c+hand*2.3f+Vec{0,0,-1.3f},.45f,fore);}
  Vec thumb=wr-across*2.3f+hand*1.1f; m.shaft(thumb,thumb-across*2.5f+hand*3.f,.9f,fore);m.shaft(thumb-across*2.5f+hand*3.f,thumb-across*2.7f+hand*5.4f+Vec{0,0,-1},.65f,fore);
  m.hip(s);m.tube({{s*5,21,7},{s*13,16,12},{s*20,19,9},{s*17,27,4}},{1.45f,1.75f,1.65f,1.1f},0,8,.70f);
  m.tube({{s*16,29,2},{s*17,34,-4},{s*12,40,-9},{s*5,38,-12},{s*2,35,-11},{s*9,32,-5},{s*16,29,2}},{2.6f,2.7f,2.0f,1.6f,1.8f,2.2f,2.6f},0,8,.85f);
  Vec hip{s*13,36,0},knee=side<0?Vec{-23,66,-17}:Vec{17,69,8},ankle=side<0?Vec{-25,96,-6}:Vec{9,101,6};
  m.ellipsoid(hip,{3.6f,3.4f,3.2f},leg);m.shaft(hip,knee,3.45f,leg);m.ellipsoid(knee+Vec{0,0,-2.5f},{2.7f,3.4f,2.f},leg);
  m.shaft(knee,ankle,2.1f,shin);m.shaft(knee+Vec{s*2.9f,0,1.6f},ankle+Vec{s*1.8f,0,1.f},1.1f,shin);m.ellipsoid(ankle,{2.6f,2.5f,2.5f},shin);
  for(int i=0;i<5;++i){float x=(float(i)-2.f)*1.23f;Vec a=ankle+Vec{x,1.2f,-2},b=a+Vec{x*.18f,2.8f,-4.7f},c=b+Vec{x*.1f,1.2f,-3.1f-.40f*float(4-i)};m.shaft(a,b,.78f,shin);m.shaft(b,c,.61f,shin);}
 }
 m.ellipsoid({0,25,6},{4.6f,7.6f,3.1f},0);
 // Integrate the original Blender skull in the same anatomical mesh and
 // depth buffer as the torso. Its head transform pivots at the neck.
 const auto& skull=skull3d::model();const int first=int(m.vertices.size());
 for(const auto& v:skull.vertices)m.vertices.push_back({{v.p.x,v.p.y,v.p.z},{v.n.x,v.n.y,v.n.z},9,v.ao,v.visibility});
 for(const auto& f:skull.faces)m.faces.push_back({first+f.a,first+f.b,first+f.c});
 return m;}();return model;}
struct Screen{float x,y,z,light,alpha;};
inline Vec ry(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x+s*p.z,p.y,c*p.z-s*p.x};}
inline Vec rx(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{p.x,c*p.y-s*p.z,s*p.y+c*p.z};}
inline Vec rz(Vec p,float a){float c=std::cos(a),s=std::sin(a);return{c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
// The bone and vapor paths share the same articulated three-dimensional pose.
struct SpiritPose {
    std::array<Vec,9> pivot{{{}, {-22,-43,0},{22,-43,0},{-13,36,0},{13,36,0},{-39,-25,-12},{37,-17,13},{-23,66,-17},{17,69,8}}};
    struct Joint {float cx=1.f,sx=0.f,cz=1.f,sz=0.f;Vec turn(Vec v)const {Vec a{v.x,cx*v.y-sx*v.z,sx*v.y+cx*v.z};return{cz*a.x-sz*a.y,sz*a.x+cz*a.y,a.z};}};
    std::array<Joint,9> joints{};
    explicit SpiritPose(float phase) {
        const std::array<float,9> roll{{0.f,.03f+.15f*std::sin(phase+.6f),-.09f+.16f*std::sin(phase-1.1f),.05f+.11f*std::sin(phase+.7f),.03f+.13f*std::sin(phase-1.4f),-.12f+.19f*std::sin(phase-1.2f),.10f+.17f*std::sin(phase+1.4f),.10f+.18f*std::sin(phase-.5f),-.10f+.16f*std::sin(phase+1.f)}};
        const std::array<float,9> pitch{{0.f,.09f*std::sin(phase-.3f),.13f*std::sin(phase+.8f),.12f*std::sin(phase+.4f),.10f*std::sin(phase-1.4f),.14f*std::sin(phase+.1f),.17f*std::sin(phase-1.2f),.16f*std::sin(phase+1.3f),.14f*std::sin(phase-.7f)}};
        for(size_t i=0;i<joints.size();++i)joints[i]={std::cos(pitch[i]),std::sin(pitch[i]),std::cos(roll[i]),std::sin(roll[i])};
    }
    Vec point(Vec p,int group)const {if(group>0&&group<9){auto apply=[&](int i){p=joints[size_t(i)].turn(p-pivot[size_t(i)])+pivot[size_t(i)];};apply(group);if(group>4)apply(group-4);}return p;}
    Vec normal(Vec n,int group)const {if(group>0&&group<9){n=joints[size_t(group)].turn(n);if(group>4)n=joints[size_t(group-4)].turn(n);}return n;}
};
inline Vec spiritBend(Vec p,float phase){const float t=juce::jlimit(0.f,1.f,(p.y+90.f)/200.f);p.x+=-6.f*std::cos(t*pi)+4.5f*std::sin(t*pi*2.f)+3.f*std::sin(phase+t*2.f);p.z+=3.4f*std::sin(t*pi)*std::sin(phase+t*3.4f);return p;}
inline std::vector<float>& boneDepth(){static thread_local std::vector<float> d(size_t(300*336));return d;}
inline float edge(float ax,float ay,float bx,float by,float x,float y){return(bx-ax)*(y-ay)-(by-ay)*(x-ax);}
inline juce::Image render(float yaw,float pitch,float phase,float energy){constexpr int w=300,h=336;constexpr float scale=1.40f;juce::Image im(juce::Image::ARGB,w,h,true);juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);auto& depth=boneDepth();std::fill(depth.begin(),depth.end(),1.e9f);auto& mesh=model();static thread_local std::vector<Screen> pts;pts.clear();pts.reserve(mesh.vertices.size());Vec light=unit({-.57f,-.73f,-.66f}),rim=unit({.78f,-.12f,-.45f});// Two articulated segments per limb, pivoting around the actual joints.
 const SpiritPose pose(phase);
 const float cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
 auto camera=[&](Vec v){float z=cy*v.z-sy*v.x;return Vec{cy*v.x+sy*v.z,cp*v.y-sp*z,sp*v.y+cp*z};};
 // Pose joints stay connected: spectral assembly is expressed by opacity, not gaps in the skeleton.
 for(auto v:mesh.vertices){size_t i=size_t(v.group);auto p=v.p,n=v.n;
     if(i==9){
         // A slightly upward, three-quarter gaze independent of the chest.
         const float look=.24f+.17f*std::sin(phase-.65f),lift=-.22f+.07f*std::cos(phase+.4f);
         // Use the same 3D camera for head and body, so the jaw meets the
         // neck in every pose rather than floating as a separate sprite.
         p=rz(rx(ry((p-Vec{0,10.f,0})*1.14f+Vec{0,10.f,0},look),lift),-.10f+.08f*std::sin(phase+.3f))+Vec{0,-75.8f,4.f};n=rz(rx(ry(n,look),lift),-.10f+.08f*std::sin(phase+.3f));
     }else if(i){p=pose.point(p,int(i));n=pose.normal(n,int(i));}
     // Approximate thoracic self-shadow in anatomical coordinates: the rear rib
     // surfaces are less illuminated than the sternum and anterior rib arcs.
     const float thorax=(i==0 && p.y>-48.f && p.y<8.f)?1.f-.83f*juce::jlimit(0.f,1.f,(p.z+2.f)/16.f):1.f;
     // Thin transmitting bones and a continuous anatomical dissolution below the pelvis.
     const float dissolve=juce::jlimit(0.f,1.f,(p.y-32.f)/82.f);
     const float armFade=i==5||i==6?juce::jlimit(0.f,1.f,(p.y+10.f)/32.f):0.f;
     const bool pelvis=i==0&&p.y>14.f&&p.y<41.f;
     p=camera(spiritBend(p,phase));n=camera(n);float k=280.f/(280.f+p.z),g=1-std::abs(n.z);
     const float alpha=(i==9?(.68f+.29f*g):(.37f+.57f*g+.06f*energy))*(pelvis?(.48f+.43f*g):1.f)*(1.f-.49f*dissolve*dissolve*(3.f-2.f*dissolve))*(1.f-.26f*armFade);
     // Preserve deeply occluded orbital cavities while matching the spectral
     // ivory/teal rim of the ribs. The skull receives the same scene light.
     const float key=std::max(0.f,dot(n,light)),edgeLight=g*g*std::max(0.f,dot(n,rim));
     const float l=i==9?(.09f+.13f*v.ao+.81f*key*(.12f+.88f*v.visibility)+.49f*edgeLight)*(.34f+.66f*v.ao):(.15f+.75f*key+.96f*g*g+.36f*edgeLight)*thorax;
     pts.push_back({w*.5f+p.x*scale*k,h*.5f+p.y*scale*k,p.z,l,alpha});}
 const auto& shades=[]()->const std::array<juce::Colour,256>& {static const auto lut=[] {std::array<juce::Colour,256> colors{};for(size_t i=0;i<colors.size();++i){float k=float(i)/255.f;colors[i]=juce::Colour::fromFloatRGBA(.035f+.93f*k,.14f+.83f*k,.14f+.78f*k,1.f);}return colors;}();return lut;}();
 for(auto f:mesh.faces){auto a=pts[size_t(f.a)],b=pts[size_t(f.b)],c=pts[size_t(f.c)];if(a.alpha<.004f&&b.alpha<.004f&&c.alpha<.004f)continue;float area=edge(a.x,a.y,b.x,b.y,c.x,c.y);if(std::abs(area)<.001f)continue;int x0=std::max(0,int(std::floor(std::min({a.x,b.x,c.x})))),x1=std::min(w-1,int(std::ceil(std::max({a.x,b.x,c.x})))),y0=std::max(0,int(std::floor(std::min({a.y,b.y,c.y})))),y1=std::min(h-1,int(std::ceil(std::max({a.y,b.y,c.y}))));float inv=1.f/area;for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){float u=edge(b.x,b.y,c.x,c.y,float(x)+.5f,float(y)+.5f)*inv,v=edge(c.x,c.y,a.x,a.y,float(x)+.5f,float(y)+.5f)*inv,t=1-u-v;if(u<0||v<0||t<0)continue;float z=a.z*u+b.z*v+c.z*t;size_t idx=size_t(y*w+x);if(z>=depth[idx])continue;depth[idx]=z;float k=juce::jlimit(0.f,1.f,a.light*u+b.light*v+c.light*t);const float taper=juce::jlimit(0.f,1.f,a.alpha*u+b.alpha*v+c.alpha*t);pixels.setPixelColour(x,y,shades[size_t(juce::roundToInt(k*255.f))].withAlpha(taper));}}
 return im;}
// Blur only the silhouette alpha at half resolution, and only when the
// pose is refreshed. This adds a real soft spectral edge without a second
// geometry render or per-pixel work on the audio thread.
inline juce::Image spectralBloom(const juce::Image& body) {
    constexpr int w=150,h=168;
    std::array<float,w*h> alpha{}, horizontal{};
    {juce::Image::BitmapData src(body,juce::Image::BitmapData::readOnly);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){float a=0.f;
            for(int j=0;j<2;++j)for(int k=0;k<2;++k)a+=float(src.getPixelColour(2*x+k,2*y+j).getAlpha());
            alpha[size_t(y*w+x)]=a/(4.f*255.f);}}
    constexpr std::array<float,7> kernel{.07f,.12f,.19f,.24f,.19f,.12f,.07f};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){float a=0.f;for(int k=-3;k<=3;++k)a+=alpha[size_t(y*w+juce::jlimit(0,w-1,x+k))]*kernel[size_t(k+3)];horizontal[size_t(y*w+x)]=a;}
    juce::Image bloom(juce::Image::ARGB,w,h,true);juce::Image::BitmapData dst(bloom,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){float a=0.f;for(int k=-3;k<=3;++k)a+=horizontal[size_t(juce::jlimit(0,h-1,y+k)*w+x)]*kernel[size_t(k+3)];
        if(a>.004f)dst.setPixelColour(x,y,juce::Colour(0xff8de9cb).withAlpha(juce::jlimit(0.f,.58f,a*1.20f)));}
    return bloom;
}
struct MistLayers {juce::Image nearImage,farImage;};
inline MistLayers volumeMist(float yaw,float pitch,float phase,float energy,const std::vector<float>* depth=nullptr);
inline void wrappedMist(juce::Graphics&,float,float,float,float,float,bool);
inline void drawVapor(juce::Graphics&,juce::Rectangle<float>,float,float,bool);
struct PoseCache {
    cinematic::Playback playback;
    juce::Image frame,bloom,nearMist,farMist,composite;float lastPhase=-1.f,lastEnergy=-1.f,lastYaw=-1.f,lastPitch=-1.f;
    const juce::Image& get(float yaw,float pitch,float phase,float energy){
        const float level=float(juce::roundToInt(juce::jlimit(0.f,1.f,energy)*12.f))/12.f;
        // The bone mesh and the depth-split wrapping sheets share a pose
        // cache. A meter repaint does not rerasterize near-identical geometry.
        if(!frame.isValid() || std::abs(phase-lastPhase)>.041f || std::abs(level-lastEnergy)>.16f || std::abs(yaw-lastYaw)>.022f || std::abs(pitch-lastPitch)>.020f){
            frame=render(yaw,pitch,phase,level);bloom=spectralBloom(frame);
            auto layers=volumeMist(yaw,pitch,phase,level,&boneDepth());
            farMist=layers.farImage;nearMist=layers.nearImage;
            // Compose once at the native skeletal raster resolution. The
            // editor reuses this image on meter-only and repeated paints.
            composite=juce::Image(juce::Image::ARGB,300,336,true);
            juce::Graphics cg(composite);cg.addTransform(juce::AffineTransform::scale(300.f/214.f,336.f/240.f));
            cg.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            cg.drawImage(farMist,{0.f,0.f,214.f,240.f});
            drawVapor(cg,{57.f+4.f*std::sin(phase),1.f,101.f,90.f},phase+2.1f,.065f+.055f*level,false);
            cg.setOpacity(.56f+.11f*level);cg.drawImage(bloom,{0.f,0.f,214.f,240.f});
            cg.setOpacity(.88f+.12f*level);cg.drawImage(frame,{0.f,0.f,214.f,240.f});
            cg.setOpacity(1.f);drawVapor(cg,{12.f+3.f*std::sin(phase),4.f,190.f,232.f},phase,.06f+.04f*level,true);
            cg.drawImage(nearMist,{0.f,0.f,214.f,240.f});
            drawVapor(cg,{30.f+4.f*std::sin(phase),110.f,154.f,130.f},phase+1.6f,.06f+.05f*level,true);
            lastPhase=phase;lastEnergy=level;lastYaw=yaw;lastPitch=pitch;
        }
        return frame;
    }
};
// Depth-separated, animated vapor sheets. Each density frame is cached;
// no per-pixel noise evaluation occurs during repeated editor paints.
inline constexpr int vaporFrames=8;
inline juce::Image makeVapor(float phase,bool foreground) {
    constexpr int w=280,h=320;juce::Image image(juce::Image::ARGB,w,h,true);
    juce::Image::BitmapData px(image,juce::Image::BitmapData::writeOnly);
    const auto jade=juce::Colour(0xff529d8c), ivory=juce::Colour(0xffd7f3dd);
    for(int y=0;y<h;++y) {
        const float v=(float(y)+.5f)/h, envelope=std::pow(std::sin(pi*v),.70f);
        const float fall=juce::jlimit(0.f,1.f,(v-.48f)/.46f);
        const float radius=(.21f+.33f*std::sin(pi*v))*(1.f-.37f*fall);
        for(int x=0;x<w;++x){
            const float u=(float(x)+.5f-w*.5f)/(w*.5f);
            const float warp=cosmic::fbm(u*3.4f+8.f,v*5.f-4.f)-.5f;
            const float micro=cosmic::fbm(u*11.f+warp*4.f,v*14.f+std::sin(phase)*.08f);
            const float flow=.11f*std::sin(v*8.f-1.f)+.15f*warp;
            float density=0.f,edgeLight=0.f;
            for(int j=0;j<3;++j){
                const float f=float(j), angle=phase+v*8.8f+f*2.0943951f,z=std::sin(angle);
                const float depthWeight=foreground?.5f+.5f*z:.5f-.5f*z;
                const float center=flow+radius*std::cos(angle)+.035f*std::sin(v*23.f+f*2.f+phase);
                const float thickness=(.044f+.045f*envelope)*(1.f-.20f*fall),d=(u-center)/thickness;
                density+=depthWeight*(.18f*std::exp(-d*d*.21f)+.40f*std::exp(-d*d*.95f))*(.60f+.40f*micro);
                edgeLight+=depthWeight*std::exp(-std::pow((d-(z>0.f?.8f:-.8f))*1.8f,2.f))*.23f;
            }
            const float tail=std::exp(-std::pow((v-.76f)/.23f,2.f));
            const float fog=std::exp(-std::pow((u-flow)/(.31f+.12f*envelope),2.f))*.22f*micro;
            const float frontVeil=foreground?(.40f+.30f*tail):.83f;
            const float alpha=juce::jlimit(0.f,.74f,frontVeil*envelope*(density*(.66f+.48f*tail)+fog*.60f+edgeLight*.98f)*(.45f+.75f*micro));
            if(alpha>.004f){const auto tint=jade.interpolatedWith(ivory,juce::jlimit(0.f,.87f,.10f+edgeLight*1.45f+micro*.27f));px.setPixelColour(x,y,tint.withAlpha(alpha));}
        }
    }return image;
}
inline const std::array<juce::Image,vaporFrames>& vaporBank(bool foreground){
    auto build=[](bool front){std::array<juce::Image,vaporFrames> bank;for(int i=0;i<vaporFrames;++i)bank[size_t(i)]=makeVapor(2.f*pi*float(i)/float(vaporFrames),front);return bank;};
    if(foreground){static const auto bank=build(true);return bank;}static const auto bank=build(false);return bank;
}
inline void drawVapor(juce::Graphics& g,juce::Rectangle<float> bounds,float phase,float opacity,bool foreground){
    const auto& bank=vaporBank(foreground);const float frame=std::fmod(phase+2.f*pi,2.f*pi)*float(vaporFrames)/(2.f*pi);
    const int i=int(frame)%vaporFrames;const float blend=frame-std::floor(frame);
    juce::Graphics::ScopedSaveState state(g);g.setOpacity(opacity*(1.f-blend));g.drawImage(bank[size_t(i)],bounds);
    g.setOpacity(opacity*blend);g.drawImage(bank[size_t((i+1)%vaporFrames)],bounds);
}
// Advected Gaussian volume elements integrate optical depth along the view
// ray, with soft near/far transmission against the actual bone depth buffer.
// The thin, pose-following Gaussian filaments supplement the baked fluid
// volume, which is ray-integrated separately with the same bone depth.
inline Vec posePoint(Vec p,int group,float phase){return SpiritPose(phase).point(p,group);}
inline MistLayers volumeMist(float yaw,float pitch,float phase,float energy,const std::vector<float>* bones) {
    constexpr int w=214,h=240;
    struct Density {float optical=0.f, scatter=0.f;};
    std::vector<Density> near(size_t(w*h)),far(size_t(w*h));
    const SpiritPose pose(phase);
    const auto camera=[&](Vec p){return rx(ry(spiritBend(p,phase),yaw),pitch);};
    const auto project=[](Vec p){float k=280.f/(280.f+p.z);return juce::Point<float>{107.f+p.x*k*(214.f*1.40f/300.f),120.f+p.y*k};};
    struct Coil{Vec a,b;float r0,r1,turns,offset,width;int group;};
    const std::array<Coil,10> coils{{
        {{0,-65,3},{2,36,3},31.f,23.f,1.16f,.1f,5.8f,0},
        {{0,-33,2},{1,100,1},39.f,28.f,1.36f,2.1f,6.1f,0},
        {{-22,-43,0},{-39,-25,-12},7.f,9.f,.84f,1.3f,3.3f,1},
        {{22,-43,0},{37,-17,13},8.f,7.f,.76f,2.4f,3.2f,2},
        {{-39,-25,-12},{-50,1,-30},8.f,5.f,.90f,1.7f,3.1f,5},
        {{37,-17,13},{53,8,-9},9.f,5.f,.80f,.9f,3.0f,6},
        {{-13,36,0},{-23,66,-17},11.f,8.f,.91f,.5f,4.3f,3},
        {{-23,66,-17},{-25,100,-6},9.f,6.f,1.04f,1.2f,3.8f,7},
        {{13,36,0},{17,69,8},11.f,8.f,.88f,2.8f,4.0f,4},
        {{17,69,8},{9,107,1},11.f,6.f,1.18f,2.3f,4.2f,8}
    }};

    // LUT avoids an exponential per projected volume sample.
    static const auto kernel=[] {std::array<float,256> k{};for(size_t i=0;i<k.size();++i)k[i]=std::exp(-3.51125f*float(i)/255.f);return k;}();
    auto splat=[&](Vec p,Vec flow,float referenceDepth,float radius,float mass,float illumination){
        auto center=project(p);auto tangent=project(p+flow*2.f)-center;const float length=std::max(.001f,tangent.getDistanceFromOrigin());tangent=tangent/length;
        const float sigma=radius*280.f/(280.f+p.z),along=2.65f*sigma*1.65f,across=2.65f*sigma*.58f;
        const float ux=tangent.x,uy=tangent.y,rx=std::sqrt(along*along*ux*ux+across*across*uy*uy),ry=std::sqrt(along*along*uy*uy+across*across*ux*ux);
        const float alongInv=1.f/(along*along),acrossInv=1.f/(across*across);
        const int x0=std::max(0,int(center.x-rx)),x1=std::min(w-1,int(center.x+rx)+1),y0=std::max(0,int(center.y-ry)),y1=std::min(h-1,int(center.y+ry)+1);
        for(int y=y0;y<=y1;++y){const float dy=float(y)+.5f-center.y;for(int x=x0;x<=x1;++x){const float dx=float(x)+.5f-center.x,q=dx*ux+dy*uy,r=-dx*uy+dy*ux,d2=q*q*alongInv+r*r*acrossInv;if(d2>1.f)continue;
            const float t=mass*kernel[size_t(juce::jlimit(0,255,int(d2*255.f)))];float split=referenceDepth;
            if(bones){const int bx=x*300/w,by=y*336/h;const float z=(*bones)[size_t(by*300+bx)];if(z<1.e8f)split=z;}
            float f=juce::jlimit(0.f,1.f,.5f+(split-p.z)/std::max(2.f,radius*2.6f));f=f*f*(3.f-2.f*f);
            auto deposit=[&](Density& d,float m){d.optical+=m;d.scatter+=m*illumination;};
            auto k=size_t(y*w+x);deposit(near[k],t*f);deposit(far[k],t*(1.f-f));
        }}
    };
    const auto light=unit({-.6f,-.3f,-.6f});
    for(size_t ci=0;ci<coils.size();++ci){const auto& coil=coils[ci];const auto a=pose.point(coil.a,coil.group),b=pose.point(coil.b,coil.group),axis=unit(b-a);
        auto u=unit(cross(axis,{0,0,1})),v=unit(cross(axis,u));
        constexpr int count=36;
        for(int j=0;j<=count;++j){const float t=float(j)/count,env=std::pow(std::max(0.f,std::sin(pi*t)),.65f),angle=phase+coil.offset+t*2.f*pi*coil.turns;
            const float seed=float(ci)*8.51f;const float turbulence=cosmic::fbm(t*5.5f+std::cos(phase)*.36f+seed,std::sin(phase)*.52f+seed*.51f);
            const float curl=.38f*std::sin(t*17.f+std::sin(phase)*1.3f+seed)+.19f*std::sin(t*32.f+phase+seed);
            const float radius=(coil.r0+(coil.r1-coil.r0)*t)*(1.f+.20f*(turbulence-.5f)+.08f*std::cos(angle*3.f));
            const Vec origin=a+(b-a)*t;const float ref=camera(origin).z;
            for(int sheet=0;sheet<4;++sheet){const bool filament=sheet==3;const float offset=filament?.37f:(float(sheet)-1.f),ang=angle+curl+offset*(.12f+.20f*env);
                const Vec radial=u*std::cos(ang)+v*std::sin(ang);
                const float stretch=radius+offset*coil.width*(.38f+.24f*std::sin(t*20.f+phase+seed));
                auto point=camera(origin+radial*stretch+axis*(offset*coil.width*.27f));
                const float width=coil.width*(.36f+.64f*env)*(filament?.19f:sheet==1?.48f:.88f)*(.82f+.34f*turbulence);
                const float density=env*(.40f+.75f*turbulence)*(.78f+.42f*energy)*(coil.group==0?.036f:.067f)*(filament?1.75f:sheet==1?1.12f:.48f);
                const float glow=juce::jlimit(0.f,1.f,.27f+.30f*env+.37f*std::max(0.f,dot(radial,light))+.15f*(sheet==1)+.22f*filament);
                const auto tangent=unit((b-a)+(u*(-std::sin(ang))+v*std::cos(ang))*(stretch*2.f*pi*coil.turns));
                splat(point,rx(ry(tangent,yaw),pitch),ref,width,density,glow);
            }
        }
    }
    auto encode=[&](const std::vector<Density>& volume,bool front){juce::Image im(juce::Image::ARGB,w,h,true);juce::Image::BitmapData dst(im,juce::Image::BitmapData::writeOnly);
        const auto jade=juce::Colour(0xff63b9ab),pearl=juce::Colour(0xffe8f3db);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){const auto& d=volume[size_t(y*w+x)];if(d.optical<.002f)continue;
            const float alpha=(1.f-std::exp(-d.optical*(front?.95f:1.24f)))*(front?.60f:.80f);
            const float scatter=juce::jlimit(0.f,1.f,d.scatter/d.optical);
            if(alpha>.003f)dst.setPixelColour(x,y,jade.interpolatedWith(pearl,scatter*.76f).withAlpha(alpha));}
        return im;};
    auto front=encode(near,true),back=encode(far,false);
    auto simulated=flow::render(yaw,pitch,phase,energy,bones);
    // Fine limb-following threads supplement, rather than substitute for,
    // the advected fluid. Both use the same front/back depth convention.
    {juce::Graphics g(front);g.setOpacity(.63f);g.drawImage(simulated.nearImage,front.getBounds().toFloat());}
    {juce::Graphics g(back);g.setOpacity(.98f);g.drawImage(simulated.farImage,back.getBounds().toFloat());}
    return {front,back};
}
inline void wrappedMist(juce::Graphics& g,float yaw,float pitch,float phase,float bob,float energy,bool front){auto v=volumeMist(yaw,pitch,phase,energy,nullptr);g.drawImage(front?v.nearImage:v.farImage,{0.f,bob,214.f,240.f});}
} // namespace anatomy
inline void drawSkeleton(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy,anatomy::PoseCache& cache){
    juce::Graphics::ScopedSaveState saved(g);g.reduceClipRegion(area.toNearestInt());g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/240.f).translated(area.getX(),area.getY()));
    const float yaw=.21f+.19f*std::sin(phase),pitch=-.08f+.095f*std::cos(phase+.35f),bob=4.2f*std::sin(phase)+1.2f*std::sin(phase*2.f);
    const auto mist=juce::Colour(0xff8dd6b4),pearl=juce::Colour(0xffe5ead4);
    g.addTransform(juce::AffineTransform::rotation(-.09f+.085f*std::sin(phase+.4f),107.f,120.f));
    juce::ColourGradient aura(mist.withAlpha(.085f+.065f*energy),107,103,mist.withAlpha(0.f),193,122,true);g.setGradientFill(aura);g.fillEllipse(20,12,174,210);
    juce::ColourGradient crown(pearl.withAlpha(.11f+.05f*energy),97,44+bob,pearl.withAlpha(0.f),137,94+bob,true);g.setGradientFill(crown);g.fillEllipse(39,3+bob,132,116);
    const auto bounds=juce::Rectangle<float>(12.f+3.f*std::sin(phase),4.f+bob,190.f,232.f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    // Shared baked geometry/volume playback; live phase, lighting and particles.
    const auto& baked=cache.playback.sample(phase);
    if(baked.isValid()){
        g.setOpacity(.87f+.13f*energy);g.drawImage(baked,{0.f,bob,214.f,240.f});
    }else{
        anatomy::drawVapor(g,bounds,phase,.10f+.05f*energy,false);
        cache.get(yaw,pitch,phase,energy);
        g.setOpacity(1.f);g.drawImage(cache.composite,{0.f,bob,214.f,240.f});
    }
    for(int i=0;i<24;++i){const float t=std::fmod(float(i)/24.f+phase*.159155f,1.f),a=phase+t*8.8f+float(i)*2.399963f,r=(22.f+28.f*std::sin(anatomy::pi*t))*(.9f-.65f*t*t);g.setColour(pearl.withAlpha((.10f+.20f*energy)*std::sin(anatomy::pi*t)));g.fillEllipse(107+std::cos(a)*r,16+t*216+bob,.8f,.8f);}
}
} // namespace crispy
