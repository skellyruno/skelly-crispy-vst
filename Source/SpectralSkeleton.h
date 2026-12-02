#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace crispy {
inline juce::Image makeGalaxy()
{
    juce::Image im(juce::Image::RGB,428,480,true); juce::Graphics g(im);
    g.fillAll(juce::Colour(0xff070910));
    juce::Random rng(82543);
    for(int i=0;i<65;++i){const float a=rng.nextFloat()*6.283185f,r=std::pow(rng.nextFloat(),.8f)*235.f;
        const float x=214.f+std::cos(a)*r,y=275.f+std::sin(a)*r*.60f-std::cos(a)*r*.37f;
        const float d=30.f+rng.nextFloat()*95.f;const auto c=juce::Colour(0xff516baf).interpolatedWith(juce::Colour(0xff426e57),rng.nextFloat());
        juce::ColourGradient grad(c.withAlpha(.07f+rng.nextFloat()*.10f),x,y,c.withAlpha(0.f),x+d*.5f,y,true);g.setGradientFill(grad);g.fillEllipse(x-d*.5f,y-d*.5f,d,d);}
    for(int i=0;i<2400;++i){const float t=rng.nextFloat(),a=t*12.f+float(i%3)*2.0944f+(rng.nextFloat()-.5f)*.8f,r=12.f+185.f*t;
        const float xx=std::cos(a)*r, yy=std::sin(a)*r*.34f;const float x=214.f+xx*.88f+yy*.48f,y=318.f-xx*.48f+yy*.88f;
        const float d=.6f+rng.nextFloat()*2.4f;g.setColour(juce::Colour(0xff92aebd).interpolatedWith(juce::Colour(0xffc2e9a5),1.f-t).withAlpha(.12f+.32f*(1.f-t)));g.fillEllipse(x,y,d,d);}
    for(int i=0;i<5;++i){float d=110.f-float(i)*19.f;juce::Colour c(0xffa6c8bd);juce::ColourGradient glow(c.withAlpha(.11f),214,318,c.withAlpha(0.f),214+d*.5f,318,true);g.setGradientFill(glow);g.fillEllipse(214-d*.5f,318-d*.5f,d,d);}
    for(int i=0;i<235;++i){float x=rng.nextFloat()*428.f,y=rng.nextFloat()*480.f,d=.6f+rng.nextFloat()*1.8f;g.setColour(juce::Colour(0xffe0e6d2).withAlpha(.10f+rng.nextFloat()*.48f));g.fillEllipse(x,y,d,d);if(i%31==0){g.setColour(juce::Colour(0xffa3c6e8).withAlpha(.14f));g.drawLine(x-4,y+d*.5f,x+5,y+d*.5f,.6f);g.drawLine(x+d*.5f,y-4,x+d*.5f,y+5,.6f);}}
    return im;
}
struct V3{float x,y,z;};
struct Bone{V3 a,b;float width;int group;};
inline void drawSkeleton(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy)
{
    juce::Graphics::ScopedSaveState save(g);g.reduceClipRegion(area.toNearestInt());
    g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/240.f).translated(area.getX(),area.getY()));
    const float yaw=.46f*std::sin(phase),pitch=.12f*std::cos(phase),bob=5.f*std::sin(phase*2.f);
    const float assembled=juce::jlimit(0.f,1.f,.76f+.27f*std::cos(phase)+.65f*energy);
    const float scatter=(1.f-assembled)*(1.f-assembled);
    auto project=[&](V3 p){float x=p.x*std::cos(yaw)+p.z*std::sin(yaw),z=p.z*std::cos(yaw)-p.x*std::sin(yaw),y=p.y*std::cos(pitch)-z*std::sin(pitch);z=z*std::cos(pitch)+p.y*std::sin(pitch);float k=280.f/(280.f+z);return juce::Point<float>(107.f+x*k,116.f+y*k+bob);};
    auto depth=[&](V3 p){return p.z*std::cos(yaw)-p.x*std::sin(yaw);};
    std::array<Bone,220> bones{};int count=0;
    int group=0;auto add=[&](V3 a,V3 b,float w){if(count<int(bones.size()))bones[size_t(count++)]={a,b,w,group};};
    for(int i=0;i<16;++i){float y=-57.f+float(i)*5.4f;add({-3.f,y,3.f},{3.f,y,3.f},i<4?2.7f:3.5f);if(i<15)add({0,y,3},{0,y+5.4f,3},2.f);}
    for(int side:{-1,1}){float s=float(side);group=1+side;add({0,-47,-4},{s*27,-45,0},3.1f);
        for(int rib=0;rib<7;++rib){group=10+rib+(side>0?10:0);float ry=-43.f+float(rib)*6.1f,rx=19.f+7.f*std::sin(float(rib)*.43f);V3 last{0,ry,7};for(int j=1;j<=8;++j){float t=float(j)/8.f,a=t*3.14159265f;V3 next{s*rx*std::sin(a),ry+6.f*std::sin(a)+2.f*t,7.f-17.f*t};add(last,next,1.75f);last=next;}}
        group=35+side;const float sway=5.f*std::sin(phase+float(side));const float elbow=side<0?41.f:36.f,hand=side<0?49.f:34.f,hy=side<0?17.f:8.f;
        add({s*27,-45,0},{s*elbow,-8,3+sway},4.0f);add({s*elbow,-8,3+sway},{s*hand,hy,-13},2.3f);add({s*(elbow+2),-8,6+sway},{s*(hand+3),hy,-10},1.6f);add({s*hand,hy,-12},{s*(hand+2),hy+6,-13},3.f);
        for(int finger=0;finger<4;++finger)add({s*(hand+finger*1.7f),hy+5,-13},{s*(hand+1+finger*2.f),hy+12+float(finger%2)*2.f,-14},.9f);
        group=40+side;add({0,27,3},{s*17,20,0},4.5f);add({s*17,20,0},{s*21,32,-1},5.f);add({s*21,32,-1},{s*7,43,-2},4.3f);add({s*7,43,-2},{0,40,-3},2.8f);
        group=45+side;const float knee=side<0?22.f:12.f,kz=side<0?-12.f:15.f,foot=side<0?28.f:7.f,fy=side<0?88.f:99.f;
        add({s*14,37,0},{s*knee,65,kz},4.7f);add({s*knee,65,kz},{s*foot,fy,3},3.1f);add({s*(knee+3),66,kz+3},{s*(foot+3),fy,6},1.7f);add({s*foot,fy,3},{s*(foot+5),fy+4,-8},3.6f);
    }
    group=0;add({0,-43,-11},{0,-12,-11},2.9f);
    const auto mist=juce::Colour(0xffa4d1b1);const auto rim=juce::Colour(0xffd8ead0);
    for(int k=0;k<16;++k){juce::Path p;for(int j=0;j<=52;++j){float t=float(j)/52.f,a=t*6.7f+phase*2.f+float(k)*.39f,r=(25.f+float(k)*2.f)*std::sin(3.14159f*t);auto q=project({r*std::cos(a),99.f-186.f*t,r*std::sin(a)});if(j==0)p.startNewSubPath(q);else p.lineTo(q);}g.setColour(mist.withAlpha(.024f+.013f*energy));g.strokePath(p,juce::PathStrokeType(9.f));g.setColour(mist.withAlpha(.045f+.05f*energy));g.strokePath(p,juce::PathStrokeType(.8f));}
    std::sort(bones.begin(),bones.begin()+count,[&](const Bone& a,const Bone& b){return depth(a.a)+depth(a.b)>depth(b.a)+depth(b.b);});
    for(int i=0;i<count;++i){const auto& b=bones[size_t(i)];float a=float(b.group)*2.399963f+phase;V3 delta{std::cos(a)*scatter*110.f,std::sin(a)*scatter*90.f,std::sin(a)*scatter*55.f};auto p=project({b.a.x+delta.x,b.a.y+delta.y,b.a.z+delta.z}),q=project({b.b.x+delta.x,b.b.y+delta.y,b.b.z+delta.z});float w=b.width*280.f/(280.f+depth(b.a));const float opacity=.62f+.34f*assembled;juce::Path shaft;shaft.startNewSubPath(p);shaft.lineTo(q);
        g.setColour(mist.withAlpha(.075f));g.strokePath(shaft,juce::PathStrokeType(w+5.f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xff314b49).withAlpha(opacity));g.strokePath(shaft,juce::PathStrokeType(w+1.1f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour(mist.withAlpha(opacity));g.strokePath(shaft,juce::PathStrokeType(w*.72f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        g.setColour(rim.withAlpha(.68f*opacity));g.drawLine(p.x-.32f,p.y-.35f,q.x-.32f,q.y-.35f,juce::jmax(.45f,w*.19f));
        if(w>3.f){for(auto joint:{p,q}){const float d=w*1.04f;juce::ColourGradient shade(rim.withAlpha(.86f*opacity),joint.x-d*.2f,joint.y-d*.28f,juce::Colour(0xff47645f).withAlpha(opacity),joint.x+d*.45f,joint.y+d*.4f,true);g.setGradientFill(shade);g.fillEllipse(joint.x-d*.5f,joint.y-d*.5f,d,d);}}}
    const auto head=project({0,-76,-1});const float hw=16.f-2.f*std::abs(std::sin(yaw)),hh=18.f;float hx=head.x,hy=head.y;const float fade=.60f+.4f*assembled;
    g.setGradientFill(juce::ColourGradient(mist.withAlpha(.17f),hx,hy,mist.withAlpha(0.f),hx+32.f,hy,true));g.fillEllipse(hx-33,hy-33,66,66);
    g.setGradientFill(juce::ColourGradient(rim.withAlpha(fade),hx-9,hy-16,juce::Colour(0xff47645f).withAlpha(fade),hx+16,hy+17,false));juce::Path cranium;cranium.startNewSubPath(hx,hy-hh);cranium.cubicTo(hx-hw*1.3f,hy-hh,hx-hw*1.1f,hy+2,hx-hw*.85f,hy+7);cranium.lineTo(hx-10,hy+10);cranium.lineTo(hx-9,hy+18);cranium.quadraticTo(hx,hy+23,hx+9,hy+18);cranium.lineTo(hx+10,hy+10);cranium.lineTo(hx+hw*.85f,hy+7);cranium.cubicTo(hx+hw*1.1f,hy+2,hx+hw*1.3f,hy-hh,hx,hy-hh);cranium.closeSubPath();g.fillPath(cranium);
    const float turn=std::sin(yaw)*5.f;g.setColour(juce::Colour(0xff101d23));g.fillEllipse(hx-11+turn,hy-2,8.5f,8.f);g.fillEllipse(hx+2.5f+turn,hy-2,8.5f,8.f);juce::Path nose;nose.addTriangle(hx+turn,hy+6,hx-2.5f+turn,hy+11,hx+2.5f+turn,hy+11);g.fillPath(nose);g.fillRoundedRectangle(hx-8+turn,hy+15,16,2,1);for(int i=0;i<5;++i)g.fillRect(hx-7+turn+float(i)*3.f,hy+17,.7f,4.f);
    g.setColour(rim.withAlpha(.38f));g.strokePath(cranium,juce::PathStrokeType(.55f));
    for(int i=0;i<32;++i){float t=std::fmod(float(i)/32.f+phase*.159155f,1.f),a=float(i)*2.399963f+phase*2.f,r=31.f+24.f*std::sin(t*3.14159f);auto p=project({std::cos(a)*r,100.f-t*190.f,std::sin(a)*r});g.setColour(rim.withAlpha(.18f+.28f*energy));g.fillEllipse(p.x,p.y,1.2f,1.2f);}
}
} // namespace crispy
