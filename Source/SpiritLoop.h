#pragma once
#include <JuceHeader.h>
#include "CrispyPlanetData.h"
#include <cmath>
namespace crispy::cinematic {
constexpr int width=256,height=288,columns=12,rows=8,count=columns*rows;
inline const juce::Image& atlas(){
    static const auto decoded=[] {int size=0;const auto* bytes=CrispyPlanetData::getNamedResource("spirit_loop_png",size);
        auto im=bytes&&size>0?juce::ImageFileFormat::loadFrom(bytes,size_t(size)):juce::Image{};
        if(im.getWidth()!=width*columns||im.getHeight()!=height*rows||im.getFormat()!=juce::Image::ARGB)return juce::Image{};
        return im;}();return decoded;
}
inline juce::Rectangle<int> tile(int i){return {i%columns*width,i/columns*height,width,height};}
struct Playback {
    juce::Image image;int lastFrame=-1,lastFraction=-1;
    const juce::Image& sample(float phase){
        const auto& source=atlas();if(!source.isValid())return image;
        constexpr float cycle=juce::MathConstants<float>::twoPi;
        float p=std::fmod(phase,cycle);if(p<0.f)p+=cycle;
        const float position=p*float(count)/cycle;
        const int index=juce::jlimit(0,count-1,int(position));
        const int fraction=juce::jlimit(0,256,juce::roundToInt((position-float(index))*256.f));
        if(index==lastFrame&&fraction==lastFraction&&image.isValid())return image;
        if(!image.isValid())image=juce::Image(juce::Image::ARGB,width,height,true);
        auto a=tile(index),b=tile((index+1)%count);
        // Interpolate premultiplied ARGB including alpha, avoiding a dark crossfade seam.
        juce::Image::BitmapData first(source,a.getX(),a.getY(),width,height);
        juce::Image::BitmapData next(source,b.getX(),b.getY(),width,height);
        juce::Image::BitmapData target(image,juce::Image::BitmapData::writeOnly);
        for(int y=0;y<height;++y){
            const auto* l=reinterpret_cast<const juce::PixelARGB*>(first.getLinePointer(y));
            const auto* r=reinterpret_cast<const juce::PixelARGB*>(next.getLinePointer(y));
            auto* dst=reinterpret_cast<juce::PixelARGB*>(target.getLinePointer(y));
            for(int x=0;x<width;++x){if(fraction==256)dst[x]=r[x];else {dst[x]=l[x];dst[x].tween(r[x],juce::uint32(fraction));}}
        }
        lastFrame=index;lastFraction=fraction;return image;
    }
};
} // namespace crispy::cinematic
