#pragma once
#include <JuceHeader.h>
#include <array>
#include <cmath>
#include <cstdint>

namespace crispy::cosmic {
// Deterministic, cached procedural surfaces. No image assets or audio-thread work.
inline float hash(int x,int y) noexcept {
    auto h=std::uint32_t(x)*374761393u+std::uint32_t(y)*668265263u;
    h=(h^(h>>13u))*1274126177u;return float((h^(h>>16u))&0xffffu)/65535.f;
}
inline float noise(float x,float y) noexcept {
    const int ix=int(std::floor(x)),iy=int(std::floor(y));
    float u=x-float(ix),v=y-float(iy);u=u*u*(3.f-2.f*u);v=v*v*(3.f-2.f*v);
    return juce::jmap(v,juce::jmap(u,hash(ix,iy),hash(ix+1,iy)),juce::jmap(u,hash(ix,iy+1),hash(ix+1,iy+1)));
}
inline float fbm(float x,float y) noexcept {
    float sum=0.f,a=.52f;for(int i=0;i<5;++i){sum+=a*noise(x,y);float nx=1.71f*x-1.13f*y;y=1.13f*x+1.71f*y;x=nx;a*=.48f;}return sum;
}
inline juce::Colour rgb(float r,float g,float b) noexcept {
    return juce::Colour::fromFloatRGBA(juce::jlimit(0.f,1.f,r),juce::jlimit(0.f,1.f,g),juce::jlimit(0.f,1.f,b),1.f);
}
inline juce::Image galaxy() {
    constexpr int w=840,h=765;juce::Image im(juce::Image::RGB,w,h,true);
    {juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){
        float u=(float(x)/w-.5f)*2.f,v=(float(y)/h-.39f)*2.f;
        float xx=.89f*u-.456f*v,yy=(.456f*u+.89f*v)*2.7f;
        float r=std::sqrt(xx*xx+yy*yy),a=std::atan2(yy,xx);
        float n=fbm(u*5.4f+17.f,v*5.4f+31.f),m=fbm(u*9.f+7.f*n,v*9.f-5.f*n);
        float cloud=std::pow(juce::jmax(0.f,n-.17f),1.6f)*std::exp(-.66f*(u*u+v*v));
        float arm=std::pow(.5f+.5f*std::cos(2.f*a-5.7f*std::log(r+.16f)+2.5f*(n-.5f)),4.f);
        float disk=std::exp(-1.35f*r)*arm*(.22f+1.15f*m),dust=juce::jlimit(.17f,1.f,(m-.24f)*2.1f);
        float core=.32f*std::exp(-14.f*r*r),haze=.18f*std::exp(-2.3f*r*r);
        float vertical=1.f-.78f*juce::jlimit(0.f,1.f,std::abs(v)*.92f-.37f);
        float hue=fbm(u*2.5f+56.f,v*2.5f+11.f);
        float glow=(disk*dust+core)*vertical;
        float emission=std::pow(juce::jmax(0.f,m-.52f),2.f)*std::exp(-r*.9f);
        pixels.setPixelColour(x,y,rgb(.014f+vertical*cloud*(.14f+.41f*hue)+glow*.68f+haze*.17f+emission*.55f,
            .018f+vertical*cloud*(.19f+.40f*(1.f-hue))+glow*.89f+haze*.23f+emission*.73f,
            .033f+vertical*cloud*(.68f-.24f*hue)+glow*.94f+haze*.37f+emission*.42f));
    }}
    juce::Graphics g(im);juce::Random rng(711339);
    for(int i=0;i<1100;++i){float x=rng.nextFloat()*w,y=rng.nextFloat()*h;float d=.55f+std::pow(rng.nextFloat(),5.f)*2.4f;
        float fade=.30f+.70f*std::exp(-std::pow((y-300.f)/240.f,2.f));
        auto tint=juce::Colour(0xffb8cce9).interpolatedWith(juce::Colour(0xfff2dfb0),rng.nextFloat());
        g.setColour(tint.withAlpha((.12f+.65f*rng.nextFloat())*fade));g.fillEllipse(x,y,d,d);
        if(i%71==0){float radius=5.f+rng.nextFloat()*5.f;juce::ColourGradient glow(tint.withAlpha(.22f*fade),x,y,tint.withAlpha(0.f),x+radius,y,true);g.setGradientFill(glow);g.fillEllipse(x-radius,y-radius,radius*2,radius*2);g.setColour(tint.withAlpha(.38f*fade));g.drawLine(x-radius,y,x+radius,y,.75f);g.drawLine(x,y-radius,x,y+radius,.75f);}
    }
    return im;
}
inline juce::Image planet(int type) {
    constexpr int d=216;juce::Image im(juce::Image::ARGB,d,d,true);
    const std::array<juce::Colour,5> dark{juce::Colour(0xff253e3b),juce::Colour(0xff393657),juce::Colour(0xff4a3024),juce::Colour(0xff324858),juce::Colour(0xff414238)};
    const std::array<juce::Colour,5> light{juce::Colour(0xffb4ca8a),juce::Colour(0xffc8b8fa),juce::Colour(0xffddaa75),juce::Colour(0xff99d3e6),juce::Colour(0xffd9d8bd)};
    juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<d;++y)for(int x=0;x<d;++x){
        float u=(float(x)+.5f-d*.5f)/(d*.49f),v=(float(y)+.5f-d*.5f)/(d*.49f),r2=u*u+v*v;
        if(r2>=1.f)continue;float z=std::sqrt(1.f-r2);
        float longitude=std::atan2(u,z),latitude=std::asin(v);
        float tx=longitude*3.7f+float(type)*11.f,ty=latitude*3.7f;
        float n=fbm(tx,ty),warp=fbm(tx*.8f+12.f,ty*.8f-9.f);
        float bands=.5f+.5f*std::sin(ty*7.5f+warp*6.8f+tx*.38f);
        float detail=type==0||type==2 ? .22f+.58f*bands+.20f*n : juce::jlimit(0.f,1.f,(n-.12f)*1.9f);
        detail=juce::jlimit(0.f,1.f,detail+.18f*(noise(tx*13.f,ty*13.f)-.5f));
        if(type==4)detail*=.65f+.35f*noise(tx*11.f,ty*11.f);
        float sun=juce::jmax(0.f,-.55f*u-.48f*v+.68f*z);
        float shade=.14f+.86f*std::pow(sun,.76f),rim=std::pow(1.f-z,2.4f)*(.18f+.82f*sun);
        auto c=dark[size_t(type)].interpolatedWith(light[size_t(type)],detail);
        c=rgb(c.getFloatRed()*shade+.14f*rim,c.getFloatGreen()*shade+.29f*rim,c.getFloatBlue()*shade+.30f*rim);
        pixels.setPixelColour(x,y,c.withAlpha(juce::jlimit(0.f,1.f,(1.f-std::sqrt(r2))*float(d)*.49f)));
    }
    return im;
}
inline void drawPlanet(juce::Graphics& g,juce::Rectangle<float> b,float value,float start,float end,int type,juce::Colour accent,bool hover) {
    // Five immutable textures are shared by all controls in this process, not regenerated per paint.
    static const std::array<juce::Image,5> worlds{planet(0),planet(1),planet(2),planet(3),planet(4)};
    const auto c=b.getCentre();const float size=juce::jmin(b.getWidth(),b.getHeight()),r=size*.35f,orbit=size*.445f;
    const auto sphere=juce::Rectangle<float>(r*2,r*2).withCentre(c);
    juce::Graphics::ScopedSaveState save(g);
    auto rings=[&](bool foreground){
        if(type!=1 && type!=2)return;
        const float tilt=-.38f,rx=r*1.27f,ry=r*.33f;
        for(int i=0;i<5;++i){float factor=.89f+.035f*float(i);juce::Path band;
            for(int j=0;j<=48;++j){float a=(foreground?0.f:juce::MathConstants<float>::pi)+juce::MathConstants<float>::pi*float(j)/48.f;
                float x=rx*factor*std::cos(a),y=ry*factor*std::sin(a);
                auto p=juce::Point<float>(c.x+x*std::cos(tilt)-y*std::sin(tilt),c.y+x*std::sin(tilt)+y*std::cos(tilt));
                if(j==0)band.startNewSubPath(p);else band.lineTo(p);}
            g.setColour(juce::Colour(type==1?0xffbfbed9:0xffdfc49a).withAlpha((foreground?.44f:.25f)*(i%2==0?1.f:.45f)));
            g.strokePath(band,juce::PathStrokeType(juce::jmax(.4f,size*.009f)));}
    };
    juce::ColourGradient halo(accent.withAlpha(hover?.14f:.065f),c.x,c.y,accent.withAlpha(0.f),c.x+size*.50f,c.y,true);g.setGradientFill(halo);g.fillEllipse(b);
    g.setColour(juce::Colour(0xff06080e).withAlpha(.84f));g.fillEllipse(sphere.expanded(size*.018f).translated(0,size*.025f));
    rings(false);g.setOpacity(1.f);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);g.drawImage(worlds[size_t(type)],sphere);rings(true);
    g.setColour(accent.withAlpha(.25f));g.drawEllipse(sphere,.65f);
    // The orbital arc is the parameter readout; the planet itself remains tactile and legible.
    juce::Path track,active;track.addCentredArc(c.x,c.y,orbit,orbit,0,start,end,true);active.addCentredArc(c.x,c.y,orbit,orbit,0,start,start+(end-start)*value,true);
    g.setColour(juce::Colour(0xff89928b).withAlpha(.31f));g.strokePath(track,juce::PathStrokeType(1.15f));
    g.setColour(accent.withAlpha(hover?.23f:.12f));g.strokePath(active,juce::PathStrokeType(5.f));g.setColour(accent);g.strokePath(active,juce::PathStrokeType(1.7f));
    for(int i=0;i<=10;++i){float a=start+(end-start)*float(i)/10.f,s=std::sin(a),co=std::cos(a);g.setColour(accent.withAlpha(i%5==0?.54f:.23f));g.drawLine(c.x+s*(orbit+2),c.y-co*(orbit+2),c.x+s*(orbit+4.3f),c.y-co*(orbit+4.3f),.8f);}
    float a=start+(end-start)*value;auto p=juce::Point<float>(c.x+orbit*std::sin(a),c.y-orbit*std::cos(a));float moon=juce::jlimit(3.f,6.f,size*.052f);
    g.setColour(accent.withAlpha(.20f));g.fillEllipse(juce::Rectangle<float>(moon*2.7f,moon*2.7f).withCentre(p));g.setColour(juce::Colour(0xfff2f7df));g.fillEllipse(juce::Rectangle<float>(moon,moon).withCentre(p));
}
} // namespace crispy::cosmic
