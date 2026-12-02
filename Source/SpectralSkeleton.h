#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>

namespace crispy {
struct V3{float x,y,z;};
struct Bone{V3 a,b;float width;int group;};
inline void drawSkeleton(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy)
{
    juce::Graphics::ScopedSaveState save(g);g.reduceClipRegion(area.toNearestInt());
    g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/240.f).translated(area.getX(),area.getY()));
    const float yaw=.14f+.62f*std::sin(phase),pitch=.13f*std::cos(phase),bob=5.f*std::sin(phase*2.f);
    const float assembled=juce::jlimit(0.f,1.f,.74f+.29f*std::cos(phase)+.65f*energy);
    const float scatter=(1.f-assembled)*(1.f-assembled);
    auto project=[&](V3 p){float x=p.x*std::cos(yaw)+p.z*std::sin(yaw),z=p.z*std::cos(yaw)-p.x*std::sin(yaw),y=p.y*std::cos(pitch)-z*std::sin(pitch);z=z*std::cos(pitch)+p.y*std::sin(pitch);float k=280.f/(280.f+z);return juce::Point<float>(107.f+x*k,116.f+y*k+bob);};
    auto depth=[&](V3 p){return p.z*std::cos(yaw)-p.x*std::sin(yaw);};
    std::array<Bone,350> bones{};int count=0;
    int group=0;auto add=[&](V3 a,V3 b,float w){if(count<int(bones.size()))bones[size_t(count++)]={a,b,w,group};};
    for(int i=0;i<16;++i){float y=-57.f+float(i)*5.4f;add({-3.f,y,3.f},{3.f,y,3.f},i<4?3.2f:4.3f);if(i<15)add({0,y,3},{0,y+5.4f,3},2.f);}
    for(int side:{-1,1}){float s=float(side);group=1+side;add({0,-47,-4},{s*13,-50,-5},3.5f);add({s*13,-50,-5},{s*27,-45,0},3.7f);add({s*26,-45,7},{s*13,-27,10},4.2f);
        for(int rib=0;rib<7;++rib){group=10+rib+(side>0?10:0);float ry=-43.f+float(rib)*6.1f,rx=15.f+10.f*std::sin(float(rib)*.39f);V3 last{0,ry,10};for(int j=1;j<=12;++j){float t=float(j)/12.f,a=t*3.14159265f;V3 next{s*rx*std::sin(a),ry+9.0f*std::sin(a)+3.f*t,10.f-23.f*t};add(last,next,2.25f-.65f*t);last=next;}}
        group=35+side;const float sway=5.f*std::sin(phase+float(side));const float elbow=side<0?41.f:36.f,hand=side<0?49.f:34.f,hy=side<0?17.f:8.f;
        add({s*27,-45,0},{s*elbow,-8,3+sway},5.0f);add({s*elbow,-8,3+sway},{s*hand,hy,-13},2.3f);add({s*(elbow+2),-8,6+sway},{s*(hand+3),hy,-10},1.6f);add({s*hand,hy,-12},{s*(hand+2),hy+6,-13},3.f);
        for(int finger=0;finger<4;++finger)add({s*(hand+finger*1.7f),hy+5,-13},{s*(hand+1+finger*2.f),hy+12+float(finger%2)*2.f,-14},.9f);
        group=40+side;add({0,27,3},{s*12,20,3},5.3f);add({s*12,20,3},{s*21,24,0},7.f);add({s*21,24,0},{s*21,32,-1},6.1f);add({s*21,32,-1},{s*7,43,-2},4.3f);add({s*7,43,-2},{0,40,-3},2.8f);
        group=45+side;const float knee=side<0?22.f:12.f,kz=side<0?-12.f:15.f,foot=side<0?28.f:7.f,fy=side<0?88.f:99.f;
        add({s*14,37,0},{s*knee,65,kz},6.2f);add({s*knee,65,kz},{s*foot,fy,3},4.0f);add({s*(knee+3),66,kz+3},{s*(foot+3),fy,6},1.7f);add({s*foot,fy,3},{s*(foot+5),fy+4,-8},3.6f);for(int toe=0;toe<3;++toe)add({s*(foot+3+float(toe)*1.2f),fy+3,-6},{s*(foot+5+float(toe)*1.3f),fy+5,-12},1.2f);
    }
    group=0;add({0,-62,1},{0,-48,1},5.1f);add({0,-43,-13},{0,-12,-13},4.f);
    const auto mist=juce::Colour(0xffa4d1b1);const auto rim=juce::Colour(0xffd8ead0);
    for(int k=0;k<12;++k){juce::Path p;for(int j=0;j<=52;++j){float t=float(j)/52.f,a=t*7.5f+phase*2.f+float(k)*.52f,r=(22.f+float(k)*3.5f)*std::sin(3.14159f*t);auto q=project({r*std::cos(a),99.f-186.f*t,r*std::sin(a)});if(j==0)p.startNewSubPath(q);else p.lineTo(q);}const auto vapor=mist.interpolatedWith(juce::Colour(0xff90a3d8),float(k)/12.f);
        g.setColour(vapor.withAlpha(.021f+.014f*energy));g.strokePath(p,juce::PathStrokeType(14.f));
        g.setColour(vapor.withAlpha(.025f+.019f*energy));g.strokePath(p,juce::PathStrokeType(6.f));
        g.setColour(vapor.withAlpha(.043f+.043f*energy));g.strokePath(p,juce::PathStrokeType(.7f));}
    std::sort(bones.begin(),bones.begin()+count,[&](const Bone& a,const Bone& b){return depth(a.a)+depth(a.b)>depth(b.a)+depth(b.b);});
    for(int i=0;i<count;++i){const auto& b=bones[size_t(i)];float a=float(b.group)*2.399963f+phase;V3 delta{std::cos(a)*scatter*110.f,std::sin(a)*scatter*90.f,std::sin(a)*scatter*55.f};auto p=project({b.a.x+delta.x,b.a.y+delta.y,b.a.z+delta.z}),q=project({b.b.x+delta.x,b.b.y+delta.y,b.b.z+delta.z});float w=b.width*280.f/(280.f+depth(b.a));const float opacity=.62f+.34f*assembled;juce::Path shaft;shaft.startNewSubPath(p);shaft.lineTo(q);
        const auto delta2=q-p;const float length=delta2.getDistanceFromOrigin();
        if(length<.01f)continue;
        const auto normal=juce::Point<float>(-delta2.y/length,delta2.x/length);
        const auto mid=(p+q)*.5f;const float radius=w*.5f;
        const float endRadius=radius*(w>3.f?1.20f:1.f),shaftRadius=radius*(w>3.f?.64f:.92f);
        juce::Path shape;shape.startNewSubPath(p+normal*endRadius);
        shape.cubicTo(p+delta2*.24f+normal*shaftRadius,q-delta2*.24f+normal*shaftRadius,q+normal*endRadius);
        shape.quadraticTo(q+delta2*(endRadius/length),q-normal*endRadius);
        shape.cubicTo(q-delta2*.24f-normal*shaftRadius,p+delta2*.24f-normal*shaftRadius,p-normal*endRadius);
        shape.quadraticTo(p-delta2*(endRadius/length),p+normal*endRadius);shape.closeSubPath();
        g.setColour(mist.withAlpha(.034f));g.strokePath(shaft,juce::PathStrokeType(w+4.2f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        const auto lightSide=normal*((normal.x+normal.y*.7f)<0.f?1.f:-1.f);
        const auto near=mid+lightSide*endRadius,far=mid-lightSide*endRadius;
        juce::ColourGradient shade(juce::Colour(0xffd9eedb).withAlpha(opacity),near.x,near.y,juce::Colour(0xff2b494a).withAlpha(opacity),far.x,far.y,false);
        shade.addColour(.28,juce::Colour(0xffa2d0c1).withAlpha(opacity));shade.addColour(.72,juce::Colour(0xff587f7e).withAlpha(opacity));
        g.setGradientFill(shade);g.fillPath(shape);
        g.setColour(rim.withAlpha(.26f*opacity));g.strokePath(shape,juce::PathStrokeType(.36f));
    }
    const auto head=project({0,-76,-1});const float hw=15.f-2.f*std::abs(std::sin(yaw)),hh=17.5f;float hx=head.x,hy=head.y;const float fade=.60f+.4f*assembled;
    g.setGradientFill(juce::ColourGradient(mist.withAlpha(.17f),hx,hy,mist.withAlpha(0.f),hx+32.f,hy,true));g.fillEllipse(hx-33,hy-33,66,66);
    g.setGradientFill(juce::ColourGradient(rim.withAlpha(fade),hx-8,hy-11,juce::Colour(0xff365552).withAlpha(fade),hx+21,hy+18,true));juce::Path cranium;cranium.startNewSubPath(hx,hy-hh);cranium.cubicTo(hx-hw*1.3f,hy-hh,hx-hw*1.1f,hy+2,hx-hw*.85f,hy+7);cranium.quadraticTo(hx-hw*.95f,hy+11,hx-10,hy+10);cranium.lineTo(hx-9,hy+18);cranium.quadraticTo(hx,hy+23,hx+9,hy+18);cranium.lineTo(hx+10,hy+10);cranium.quadraticTo(hx+hw*.95f,hy+11,hx+hw*.85f,hy+7);cranium.cubicTo(hx+hw*1.1f,hy+2,hx+hw*1.3f,hy-hh,hx,hy-hh);cranium.closeSubPath();g.fillPath(cranium);
    g.setColour(juce::Colour(0xffb7dbca).withAlpha(.24f));g.drawLine(hx-9,hy-10,hx-12,hy-3,1.1f);
    const float turn=std::sin(yaw)*5.f;
    for(int side:{-1,1}){float sign=float(side),cx=hx+turn+sign*6.7f;const float ew=8.3f*(sign*std::sin(yaw)>.1f?.82f:1.f);
        juce::Path socket;socket.startNewSubPath(cx-ew*.57f,hy-4.f);socket.cubicTo(cx-ew*.6f,hy-8.f,cx+ew*.68f,hy-8.f,cx+ew*.62f,hy-2.f);socket.quadraticTo(cx+ew*.44f,hy+6.f,cx,hy+5.f);socket.quadraticTo(cx-ew*.6f,hy+4.f,cx-ew*.57f,hy-4.f);socket.closeSubPath();
        g.setColour(juce::Colour(0xffa7c9ba).withAlpha(.83f));g.strokePath(socket,juce::PathStrokeType(1.6f));
        juce::ColourGradient cavity(juce::Colour(0xff13252b),cx,hy-5,juce::Colour(0xff05090f),cx,hy+6,false);g.setGradientFill(cavity);g.fillPath(socket);
        g.setColour(juce::Colour(0xff617f7a).withAlpha(.65f));g.drawLine(cx-sign*4.f,hy+7,cx+sign*5.f,hy+6,1.6f);
    }
    juce::Path nose;nose.startNewSubPath(hx+turn,hy+3);nose.quadraticTo(hx-4+turn,hy+10,hx-2+turn,hy+11);nose.lineTo(hx+2+turn,hy+11);nose.quadraticTo(hx+4+turn,hy+10,hx+turn,hy+3);nose.closeSubPath();g.setColour(juce::Colour(0xff13232a));g.fillPath(nose);
    g.setColour(juce::Colour(0xff244045));g.fillRoundedRectangle(hx-8+turn,hy+14,16,4,1.4f);
    for(int i=0;i<7;++i){float x=hx-7.3f+turn+float(i)*2.15f;g.setColour(juce::Colour(0xffd4e5d5).withAlpha(.85f));g.fillRoundedRectangle(x,hy+13.4f,1.65f,2.5f,.45f);g.setColour(juce::Colour(0xffa9c3b4));g.fillRoundedRectangle(x,hy+17.0f,1.65f,2.25f,.45f);}
    g.setColour(rim.withAlpha(.38f));g.strokePath(cranium,juce::PathStrokeType(.55f));
    for(int i=0;i<32;++i){float t=std::fmod(float(i)/32.f+phase*.159155f,1.f),a=float(i)*2.399963f+phase*2.f,r=31.f+24.f*std::sin(t*3.14159f);auto p=project({std::cos(a)*r,100.f-t*190.f,std::sin(a)*r});g.setColour(rim.withAlpha(.18f+.28f*energy));g.fillEllipse(p.x,p.y,1.2f,1.2f);}
}
} // namespace crispy
