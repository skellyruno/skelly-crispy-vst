#pragma once
#include <JuceHeader.h>
#include "CrispyPlanetData.h"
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
        float core=.35f*std::exp(-13.f*r*r),haze=.20f*std::exp(-2.2f*r*r);
        float vertical=1.f-.78f*juce::jlimit(0.f,1.f,std::abs(v)*.92f-.37f);
        float hue=fbm(u*2.5f+56.f,v*2.5f+11.f);
        float glow=(disk*dust+core)*vertical;
        float emission=std::pow(juce::jmax(0.f,m-.52f),2.f)*std::exp(-r*.9f);
        const float filament=std::pow(juce::jmax(0.f,m-.34f),2.4f)*disk;
        const float lane=juce::jlimit(.28f,1.f,.38f+1.3f*noise(u*19.f+8.f*n,v*19.f-6.f*n));
        const float c=vertical*cloud*lane;
        // Curling dust lanes and emission knots give the nebula a more volumetric appearance.
        const float curl=fbm(u*10.f+5.f*m,v*10.f-5.f*n);
        const float ridge=std::pow(1.f-std::abs(2.f*curl-1.f),6.f)*cloud;
        const float stardust=std::pow(juce::jmax(0.f,m-.38f),2.4f)*std::exp(-.75f*r*r)*(.45f+.55f*arm);
        // Distant tilted spiral, separate scale and warmer core.
        const float su=(u-.29f)*3.1f,sv=(v+.38f)*3.1f;
        const float sx=.83f*su-.56f*sv,sy=(.56f*su+.83f*sv)*2.9f;
        const float sr=std::sqrt(sx*sx+sy*sy),sa=std::atan2(sy,sx);
        const float disk2=std::exp(-2.2f*sr)*std::pow(.5f+.5f*std::cos(2.f*sa-5.2f*std::log(sr+.16f)+1.2f*n),5.f);
        const float centre2=.38f*std::exp(-14.f*sr*sr),galaxy2=.47f*disk2*(.48f+.82f*m)+centre2;
        pixels.setPixelColour(x,y,rgb(.008f+c*(.10f+.17f*hue)+glow*.55f+haze*.12f+emission*.42f+filament*.38f+ridge*.06f+stardust*.28f+galaxy2*.88f,
            .013f+c*(.30f+.15f*hue)+glow*.86f+haze*.30f+emission*.69f+filament*.57f+ridge*.23f+stardust*.38f+galaxy2*.78f,
            .018f+c*(.33f-.10f*hue)+glow*.78f+haze*.28f+emission*.49f+filament*.41f+ridge*.21f+stardust*.23f+galaxy2*.69f));
    }}
    juce::Graphics g(im);juce::Random rng(711339);
    for(int i=0;i<1100;++i){float x=rng.nextFloat()*w,y=rng.nextFloat()*h;float d=.55f+std::pow(rng.nextFloat(),5.f)*2.4f;
        float fade=.30f+.70f*std::exp(-std::pow((y-300.f)/240.f,2.f));
        auto tint=juce::Colour(0xffa7d1c3).interpolatedWith(juce::Colour(0xfff0e6c8),rng.nextFloat());
        g.setColour(tint.withAlpha((.12f+.65f*rng.nextFloat())*fade));g.fillEllipse(x,y,d,d);
        if(i%71==0){float radius=5.f+rng.nextFloat()*5.f;juce::ColourGradient glow(tint.withAlpha(.22f*fade),x,y,tint.withAlpha(0.f),x+radius,y,true);g.setGradientFill(glow);g.fillEllipse(x-radius,y-radius,radius*2,radius*2);g.setColour(tint.withAlpha(.46f*fade));g.drawLine(x-radius,y,x+radius,y,.75f);g.drawLine(x,y-radius,x,y+radius,.75f);}
    }
    return im;
}
// Orthographic sphere/ring renderer: both the near/far ring occlusion and
// ring shadows use the same plane intersection.
inline juce::Image proceduralPlanet(int type) {
    constexpr int d=448;const bool ringed=type==1||type==2;
    const float extent=ringed?1.37f:1.08f;
    juce::Image im(juce::Image::ARGB,d,d,true);
    const std::array<juce::Colour,5> dark{juce::Colour(0xff1c432c),juce::Colour(0xff354f4a),juce::Colour(0xff504331),juce::Colour(0xff1c4a4e),juce::Colour(0xff4b5940)};
    const std::array<juce::Colour,5> light{juce::Colour(0xffc6e8a2),juce::Colour(0xffd6e7db),juce::Colour(0xffe8d09f),juce::Colour(0xffa9e8e5),juce::Colour(0xffd5dfb6)};
    constexpr float lx=-.53f,ly=-.69f,lz=.492f;
    constexpr float nx=.22f,ny=.90f,nz=.375f;
    const float ndl=nx*lx+ny*ly+nz*lz;
    const auto ringTint=type==1?juce::Colour(0xffc4d8c9):juce::Colour(0xffe2cca4);
    juce::Image::BitmapData pixels(im,juce::Image::BitmapData::writeOnly);
    for(int y=0;y<d;++y)for(int x=0;x<d;++x){
        float u=(2.f*(float(x)+.5f)/d-1.f)*extent,v=(2.f*(float(y)+.5f)/d-1.f)*extent,r2=u*u+v*v;
        const float rad=std::sqrt(r2),z=std::sqrt(juce::jmax(0.f,1.f-r2));
        juce::Colour out=juce::Colours::transparentBlack;
        if(rad<1.055f){float rim=std::exp(-std::pow((rad-1.f)/.018f,2.f));float sunward=juce::jlimit(0.f,1.f,-.66f*u-.50f*v+.32f);out=juce::Colour(type==0?0xffa3ff72:0xff9fd8cc).withAlpha(.36f*rim*(.18f+.82f*sunward));}
        if(r2<1.f){
            const float longitude=std::atan2(u,z),latitude=std::asin(v),tx=longitude*3.4f+float(type)*11.f,ty=latitude*3.4f;
            const float n=fbm(tx,ty),warp=fbm(tx*.65f+12.f,ty*.90f-9.f);
            const float vort=fbm(tx*3.2f+5.f*warp,ty*1.9f-4.f*n);
            const float vortexX=tx+1.4f*std::sin(ty*2.0f+warp*4.f), vortexY=ty+.65f*std::sin(tx*2.3f+vort*4.f);
            const float eddy=fbm(vortexX*4.3f,vortexY*3.1f);
            const float fine=fbm(vortexX*8.5f+3.f*eddy,vortexY*7.f-3.f*warp);
            const float bandCoord=ty*4.3f+warp*4.0f+tx*.17f+1.8f*vort+.85f*eddy;
            const float bands=.5f+.5f*std::sin(bandCoord+.65f*std::sin(bandCoord*1.9f));
            const float strata=.5f+.5f*std::sin(ty*18.f+warp*6.f+tx*.25f);
            float detail=type==0||type==2 ? .075f+.48f*bands+.25f*n+.07f*strata+.12f*vort : juce::jlimit(0.f,1.f,(n-.18f)*2.0f+.18f*(vort-.5f));
            detail=juce::jlimit(0.f,1.f,detail+.085f*(fine-.46f)+.09f*(eddy-.5f));
            if(type==4)detail*=.70f+.30f*noise(tx*11.f,ty*11.f);
            const float sun=u*lx+v*ly+z*lz;
            float daylight=juce::jlimit(0.f,1.f,(sun+.035f)/.16f);daylight=daylight*daylight*(3.f-2.f*daylight);
            float shade=.075f+1.07f*std::pow(juce::jmax(0.f,sun),.72f)*daylight;
            if(ringed){const float t=-(nx*u+ny*v+nz*z)/ndl;if(t>0.f){float a=u+t*lx,b=v+t*ly,c=z+t*lz,rr=std::sqrt(a*a+b*b+c*c);if(rr>1.045f&&rr<1.37f){const float penumbra=juce::jlimit(0.f,1.f,juce::jmin(rr-1.045f,1.37f-rr)*32.f);shade*=1.f-penumbra*(.32f+.18f*noise(rr*48.f,0.f));}}}
            const float fresnel=std::pow(1.f-z,3.4f),atmos=fresnel*(.075f+.58f*daylight);
            auto c=dark[size_t(type)].interpolatedWith(light[size_t(type)],detail);
            const float spec=std::pow(juce::jmax(0.f,-.44f*u-.32f*v+.84f*z),type==1?25.f:42.f)*(type==1?.25f:.11f)*daylight;
            shade+=.10f*juce::jmax(0.f,.65f*u+.56f*v+.18f*z);
            const float terrainSlope=(fbm(vortexX*6.f+.09f,vortexY*6.f)-fbm(vortexX*6.f-.09f,vortexY*6.f));
            const float relief=.965f+.075f*fine+.21f*terrainSlope;
            const float curl=fbm(vortexX*2.4f+3.f*warp,vortexY*3.6f-3.f*eddy);
            const float cloud=std::pow(juce::jmax(0.f,curl-.29f),1.1f)*.75f*daylight;
            c=c.interpolatedWith(light[size_t(type)],cloud);
            const float limb=std::pow(1.f-z,4.f)*daylight;
            c=rgb(c.getFloatRed()*shade*relief+.26f*atmos+spec+.12f*limb,c.getFloatGreen()*shade*relief+.51f*atmos+spec*.96f+.20f*limb,c.getFloatBlue()*shade*relief+.39f*atmos+spec*.84f+.15f*limb);
            out=c.withAlpha(juce::jlimit(0.f,1.f,(1.f-rad)*d/(2.f*extent)));
        }
        if(ringed){const float rz=-(nx*u+ny*v)/nz,rr=std::sqrt(r2+rz*rz);
            if(rr>1.065f&&rr<1.35f&&(r2>=1.f||rz>z)){
                const float edge=juce::jlimit(0.f,1.f,juce::jmin(rr-1.065f,1.35f-rr)*80.f);
                const float gap=(1.f-.94f*std::exp(-std::pow((rr-1.24f)/.009f,2.f)))*(1.f-.66f*std::exp(-std::pow((rr-1.13f)/.005f,2.f)));
                // Ring bands are broad enough to survive downsampling to the smaller controls.
                const float grain=.56f+.18f*std::sin(rr*118.f)+.075f*std::sin(rr*240.f)+.055f*noise(rr*170.f,4.f);
                const float t=-(u*lx+v*ly+rz*lz);const bool shadow=t>0.f && (u+t*lx)*(u+t*lx)+(v+t*ly)*(v+t*ly)+(rz+t*lz)*(rz+t*lz)<1.f;
                const auto tint=ringTint.interpolatedWith(juce::Colour(0xff1b332c),shadow?.78f:.17f);
                out=out.overlaidWith(tint.withAlpha(juce::jlimit(0.f,1.f,edge*gap*grain*(shadow?.24f:.92f))));
            }
        }
        if(out.getAlpha())pixels.setPixelColour(x,y,out);
    }
    return im;
}
// True-color Cycles renders, with physical ring shadows and premultiplied alpha
// managed by JUCE. Keep the original deterministic renderer as a defensive fallback.
inline juce::Image blenderPlanet(int type) {
    static const std::array<const char*,5> data {CrispyPlanetData::planet0_png,CrispyPlanetData::planet1_png,CrispyPlanetData::planet2_png,CrispyPlanetData::planet3_png,CrispyPlanetData::planet4_png};
    static const std::array<int,5> sizes {CrispyPlanetData::planet0_pngSize,CrispyPlanetData::planet1_pngSize,CrispyPlanetData::planet2_pngSize,CrispyPlanetData::planet3_pngSize,CrispyPlanetData::planet4_pngSize};
    const auto i=size_t(juce::jlimit(0,4,type));
    return juce::ImageFileFormat::loadFrom(data[i],size_t(sizes[i]));
}
inline juce::Image planet(int type) {
    const auto i=juce::jlimit(0,4,type);auto image=blenderPlanet(i);
    return image.isValid()?image:proceduralPlanet(i);
}
inline juce::Colour roleColour(int type) noexcept {
    constexpr std::array<juce::uint32,5> roles {0xffa3ff39,0xffe0e8dc,0xffdfc48c,0xff8bd5d2,0xffbbc89a};
    return juce::Colour(roles[size_t(juce::jlimit(0,4,type))]);
}
inline void drawPlanet(juce::Graphics& g,juce::Rectangle<float> b,float value,float start,float end,int type,juce::Colour accent,bool hover,float rotation=0.f) {
    // Five immutable textures are shared by all controls in this process, not regenerated per paint.
    static const std::array<juce::Image,5> worlds{planet(0),planet(1),planet(2),planet(3),planet(4)};
    const auto c=b.getCentre();const float size=juce::jmin(b.getWidth(),b.getHeight()),r=size*((type==1||type==2)?.328f:.365f),orbit=size*.455f;
    const auto sphere=juce::Rectangle<float>(r*2,r*2).withCentre(c);
    juce::Graphics::ScopedSaveState save(g);
    juce::ColourGradient halo(accent.withAlpha(hover?.15f:.07f),c.x-r*.24f,c.y-r*.30f,accent.withAlpha(0.f),c.x+size*.49f,c.y,true);g.setGradientFill(halo);g.fillEllipse(b);
    const float extent=(type==1||type==2)?1.37f:1.08f;
    g.setOpacity(1.f);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    juce::ColourGradient shadow(juce::Colour(0xff020504).withAlpha(.63f),c.x,c.y+r*.20f,juce::Colours::transparentBlack,c.x+r*1.3f,c.y,true);
    g.setGradientFill(shadow);g.fillEllipse(sphere.expanded(r*.32f));
    {juce::Graphics::ScopedSaveState planetState(g);
        // Rotate the baked world only, never its value arc or lunar indicator.
        g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
        g.addTransform(juce::AffineTransform::rotation(rotation,c.x,c.y));
        g.setOpacity(1.f);g.drawImage(worlds[size_t(type)],sphere.withSizeKeepingCentre(2*r*extent,2*r*extent));
    }
    // The atmosphere receives the same light direction as the Cycles key; no full-circle neon rim.
    if(type!=1 && type!=2){juce::Path crescent;crescent.addCentredArc(c.x,c.y,r,r,0,-1.43f,.20f,true);
        g.setColour(accent.withAlpha(.10f));g.strokePath(crescent,juce::PathStrokeType(juce::jmax(.8f,size*.017f)));
        g.setColour(juce::Colour(0xffd9eee0).withAlpha(.32f));g.strokePath(crescent,juce::PathStrokeType(juce::jmax(.45f,size*.005f)));}
    // The orbital arc is the parameter readout; the planet itself remains tactile and legible.
    juce::Path track,active;track.addCentredArc(c.x,c.y,orbit,orbit,0,start,end,true);active.addCentredArc(c.x,c.y,orbit,orbit,0,start,start+(end-start)*value,true);
    g.setColour(juce::Colour(0xff7c9988).withAlpha(.35f));g.strokePath(track,juce::PathStrokeType(1.15f));
    juce::Path echo;echo.addCentredArc(c.x,c.y,orbit+1.8f,orbit+1.8f,0,start,end,true);g.setColour(accent.withAlpha(.08f));g.strokePath(echo,juce::PathStrokeType(.65f));
    g.setColour(accent.withAlpha(hover?.24f:.12f));g.strokePath(active,juce::PathStrokeType(4.2f));
    g.setGradientFill(juce::ColourGradient(accent.brighter(.25f),c.x,c.y-orbit,accent.withAlpha(.85f),c.x,c.y+orbit,false));g.strokePath(active,juce::PathStrokeType(1.6f));
    for(int i=0;i<=10;++i){float a=start+(end-start)*float(i)/10.f,s=std::sin(a),co=std::cos(a);g.setColour(accent.withAlpha(i%5==0?.54f:.23f));g.drawLine(c.x+s*(orbit+2),c.y-co*(orbit+2),c.x+s*(orbit+4.3f),c.y-co*(orbit+4.3f),.8f);}
    float a=start+(end-start)*value;auto p=juce::Point<float>(c.x+orbit*std::sin(a),c.y-orbit*std::cos(a));float moon=juce::jlimit(2.6f,5.2f,size*.047f);
    g.setColour(accent.withAlpha(.20f));g.fillEllipse(juce::Rectangle<float>(moon*2.7f,moon*2.7f).withCentre(p));auto lunar=juce::Rectangle<float>(moon,moon).withCentre(p);g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff6fff2),lunar.getX(),lunar.getY(),accent.darker(.65f),lunar.getRight(),lunar.getBottom(),false));g.fillEllipse(lunar);g.setColour(juce::Colours::white.withAlpha(.45f));g.fillEllipse(lunar.reduced(moon*.34f).translated(-moon*.11f,-moon*.13f));
}
} // namespace crispy::cosmic
