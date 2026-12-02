#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include "CelestialSkull.h"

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
    for(int i=0;i<16;++i){float y=-57.f+float(i)*5.4f;
        const float z=7.f+5.f*std::sin(float(i)*.22f);
        add({-2.7f,y,z},{2.7f,y,z},i<4?3.2f:4.1f);
        if(i<15)add({0,y,z},{0,y+5.4f,7.f+5.f*std::sin(float(i+1)*.22f)},2.6f);}
    // A continuous sternum, set in front of the thoracic spine.
    add({0,-45,-13},{0,-23,-15},3.5f);add({0,-23,-15},{0,-8,-12},2.8f);
    for(int side:{-1,1}){float s=float(side);group=1+side;add({0,-47,-4},{s*13,-50,-5},3.5f);add({s*13,-50,-5},{s*27,-45,0},3.7f);add({s*26,-45,7},{s*22,-34,12},4.1f);add({s*22,-34,12},{s*13,-27,10},3.7f);
        for(int rib=0;rib<7;++rib){group=10+rib+(side>0?10:0);float ry=-43.f+float(rib)*6.1f,rx=14.5f+12.0f*std::sin((float(rib)+.4f)*.34f);V3 last{0,ry,10};for(int j=1;j<=12;++j){float t=float(j)/12.f,a=t*3.14159265f;V3 next{s*rx*std::sin(a),ry+5.f*std::sin(a)+5.f*t,-1.f+13.f*std::cos(a)};add(last,next,2.25f-.50f*t);last=next;}}
        group=35+side;const float sway=5.f*std::sin(phase+float(side));const float elbow=side<0?41.f:36.f,hand=side<0?49.f:34.f,hy=side<0?17.f:8.f;
        add({s*27,-45,0},{s*elbow,-8,3+sway},5.0f);add({s*elbow,-8,3+sway},{s*hand,hy,-13},2.3f);add({s*(elbow+2),-8,6+sway},{s*(hand+3),hy,-10},1.6f);add({s*hand,hy,-12},{s*(hand+2),hy+6,-13},3.f);
        for(int finger=0;finger<4;++finger)add({s*(hand+finger*1.7f),hy+5,-13},{s*(hand+1+finger*2.f),hy+12+float(finger%2)*2.f,-14},.9f);
        group=40+side;
        add({s*17,30,1},{s*14,38,-2},5.8f);
        add({s*14,38,-2},{s*7,43,-9},3.3f);
        add({s*7,43,-9},{0,40,-10},2.6f);
        group=45+side;const float knee=side<0?22.f:13.f,kz=side<0?-12.f:15.f,foot=side<0?29.f:8.f,fy=side<0?88.f:99.f;
        add({s*14,37,0},{s*knee,65,kz},6.2f);add({s*knee-1.6f,65,kz-1.5f},{s*knee+1.8f,66,kz-2.f},4.2f);add({s*knee,65,kz},{s*foot,fy,3},4.0f);add({s*(knee+3),66,kz+3},{s*(foot+3),fy,6},1.7f);add({s*foot,fy,3},{s*(foot+5),fy+4,-8},3.6f);for(int toe=0;toe<3;++toe)add({s*(foot+3+float(toe)*1.2f),fy+3,-6},{s*(foot+5+float(toe)*1.3f),fy+5,-12},1.2f);
    }
    group=0;add({0,-62,1},{0,-48,1},5.1f);add({0,-43,-13},{0,-12,-13},4.f);
    const auto mist=juce::Colour(0xff9dc6b5);const auto rim=juce::Colour(0xffe5ead4);
    for(int k=0;k<12;++k){juce::Path p;for(int j=0;j<=52;++j){float t=float(j)/52.f,a=t*7.5f+phase*2.f+float(k)*.52f,r=(22.f+float(k)*3.5f)*std::sin(3.14159f*t);auto q=project({r*std::cos(a),99.f-186.f*t,r*std::sin(a)});if(j==0)p.startNewSubPath(q);else p.lineTo(q);}const auto vapor=mist.interpolatedWith(juce::Colour(0xff6fae9e),float(k)/12.f);
        g.setColour(vapor.withAlpha(.021f+.014f*energy));g.strokePath(p,juce::PathStrokeType(14.f));
        g.setColour(vapor.withAlpha(.025f+.019f*energy));g.strokePath(p,juce::PathStrokeType(6.f));
        g.setColour(vapor.withAlpha(.043f+.043f*energy));g.strokePath(p,juce::PathStrokeType(.7f));}
    // Paired, concave iliac plates projected in 3D. The gradient is tied
    // to their outer crest, not to a row of inflated cylindrical segments.
    for(int side:{-1,1}) {
        const float sign=float(side),a=float(40+side)*2.399963f+phase;
        const V3 delta{std::cos(a)*scatter*110.f,std::sin(a)*scatter*90.f,std::sin(a)*scatter*55.f};
        auto point=[&](float x,float y,float z){return project({sign*x+delta.x,y+delta.y,z+delta.z});};
        juce::Path ilium;
        ilium.startNewSubPath(point(2,27,5));
        ilium.cubicTo(point(8,16,9),point(20,14,5),point(23,22,0));
        ilium.cubicTo(point(24,28,-2),point(20,34,-3),point(14,37,-1));
        ilium.cubicTo(point(10,31,2),point(8,31,4),point(2,27,5));ilium.closeSubPath();
        const auto lit=point(9,18,4),shadow=point(14,37,-2);
        const float alpha=.57f+.36f*assembled;
        juce::ColourGradient shade(juce::Colour(0xffd8e4cb).withAlpha(alpha),lit.x,lit.y,juce::Colour(0xff354b40).withAlpha(alpha),shadow.x,shadow.y,false);
        shade.addColour(.43,juce::Colour(0xff8fae97).withAlpha(alpha));
        g.setGradientFill(shade);g.fillPath(ilium);
        g.setColour(rim.withAlpha(.23f*alpha));g.strokePath(ilium,juce::PathStrokeType(.55f));
        // The iliac crest catches a narrow highlight while the central opening remains dark.
        juce::Path crest;crest.startNewSubPath(point(3,26,5));crest.cubicTo(point(9,17,8),point(19,15,5),point(22,22,0));
        g.setColour(rim.withAlpha(.40f*alpha));g.strokePath(crest,juce::PathStrokeType(1.1f));
    }
    std::sort(bones.begin(),bones.begin()+count,[&](const Bone& a,const Bone& b){return depth(a.a)+depth(a.b)>depth(b.a)+depth(b.b);});
    for(int i=0;i<count;++i){const auto& b=bones[size_t(i)];float a=float(b.group)*2.399963f+phase;V3 delta{std::cos(a)*scatter*110.f,std::sin(a)*scatter*90.f,std::sin(a)*scatter*55.f};auto p=project({b.a.x+delta.x,b.a.y+delta.y,b.a.z+delta.z}),q=project({b.b.x+delta.x,b.b.y+delta.y,b.b.z+delta.z});float w=b.width*280.f/(280.f+depth(b.a));const float opacity=.62f+.34f*assembled;juce::Path shaft;shaft.startNewSubPath(p);shaft.lineTo(q);
        const auto delta2=q-p;const float length=delta2.getDistanceFromOrigin();
        if(length<.01f)continue;
        const auto normal=juce::Point<float>(-delta2.y/length,delta2.x/length);
        const auto mid=(p+q)*.5f;const float radius=w*.5f;
        const bool jointed=w>3.f && length>7.f;
        const float endRadius=radius*(jointed?1.15f:1.f),shaftRadius=radius*(jointed?.72f:.95f);
        juce::Path shape;shape.startNewSubPath(p+normal*endRadius);
        shape.cubicTo(p+delta2*.24f+normal*shaftRadius,q-delta2*.24f+normal*shaftRadius,q+normal*endRadius);
        shape.quadraticTo(q+delta2*(endRadius/length),q-normal*endRadius);
        shape.cubicTo(q-delta2*.24f-normal*shaftRadius,p+delta2*.24f-normal*shaftRadius,p-normal*endRadius);
        shape.quadraticTo(p-delta2*(endRadius/length),p+normal*endRadius);shape.closeSubPath();
        g.setColour(mist.withAlpha(.034f));g.strokePath(shaft,juce::PathStrokeType(w+4.2f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
        const auto lightSide=normal*((normal.x+normal.y*.7f)<0.f?1.f:-1.f);
        const auto near=mid+lightSide*endRadius,far=mid-lightSide*endRadius;
        juce::ColourGradient shade(juce::Colour(0xffe4e6ce).withAlpha(opacity),near.x,near.y,juce::Colour(0xff233f36).withAlpha(opacity),far.x,far.y,false);
        shade.addColour(.28,juce::Colour(0xffb4d0b8).withAlpha(opacity));shade.addColour(.72,juce::Colour(0xff648879).withAlpha(opacity));
        g.setGradientFill(shade);g.fillPath(shape);
        g.setColour(rim.withAlpha(.17f*opacity));g.strokePath(shape,juce::PathStrokeType(.36f));
    }
    const auto head=project({0,-76,-1});
    const float fade=.60f+.4f*assembled;
    g.setGradientFill(juce::ColourGradient(mist.withAlpha(.14f),head.x,head.y,mist.withAlpha(0.f),head.x+32.f,head.y,true));
    g.fillEllipse(head.x-33,head.y-33,66,66);
    skull3d::draw(g,head,yaw,fade);
    for(int i=0;i<32;++i){float t=std::fmod(float(i)/32.f+phase*.159155f,1.f),a=float(i)*2.399963f+phase*2.f,r=31.f+24.f*std::sin(t*3.14159f);auto p=project({std::cos(a)*r,100.f-t*190.f,std::sin(a)*r});g.setColour(rim.withAlpha(.18f+.28f*energy));g.fillEllipse(p.x,p.y,1.2f,1.2f);}
}
} // namespace crispy
