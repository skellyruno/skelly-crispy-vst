#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iostream>
#include <chrono>
#include "CelestialSkull.h"
#include "SpectralSkeleton.h"
#include "CosmicSurface.h"
#if CRISPY_QUICK4
#include <quick4/AudioAB.h>
#endif
#if CRISPY_SKELLCORE
#include <SkellCore/HeadlessUIRenderer.h>
#endif
int main(int argc,char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    CrispAudioProcessor processor; processor.prepareToPlay(48000,512);
    auto out=juce::File(argc>1?juce::String(argv[1]):juce::File::getCurrentWorkingDirectory().getFullPathName());out.createDirectory();
    // Offline authoring mode; exact native renderer and depth-composited poses.
    if(argc>2 && juce::String(argv[2])=="--bake-spirit"){
        using namespace crispy::cinematic;
        juce::Image atlasImage(juce::Image::ARGB,width*columns,height*rows,true);
        juce::Graphics g(atlasImage);g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        crispy::anatomy::PoseCache pose;
        for(int i=0;i<count;++i){const float phase=juce::MathConstants<float>::twoPi*float(i)/float(count);
            pose.get(.21f+.19f*std::sin(phase),-.08f+.095f*std::cos(phase+.35f),phase,.65f);
            g.drawImage(pose.composite,tile(i).toFloat());
        }
        auto file=out.getChildFile("spirit_loop.png");file.deleteFile();juce::FileOutputStream stream(file);
        const bool written=stream.openedOk()&&juce::PNGImageFormat().writeImageToStream(atlasImage,stream);
        std::cout<<"Native cinematic bake "<<(written?"PASS":"FAIL")<<" frames="<<count<<" dimensions="<<atlasImage.getWidth()<<"x"<<atlasImage.getHeight()<<"\n";
        return written?0:1;
    }
    if(argc>2 && juce::String(argv[2])=="--menus"){
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        editor->addToDesktop(juce::ComponentPeer::windowHasTitleBar|juce::ComponentPeer::windowHasCloseButton);
        editor->setTopLeftPosition(80,80);editor->setVisible(true);editor->toFront(true);
        auto tick=[](int ms){juce::MessageManager::getInstance()->runDispatchLoopUntil(ms);};
        auto capture=[&](const char* name,juce::Component& c){auto image=c.createComponentSnapshot(c.getLocalBounds(),true,1.f);auto file=out.getChildFile(name);file.deleteFile();juce::FileOutputStream stream(file);return stream.openedOk()&&juce::PNGImageFormat().writeImageToStream(image,stream);};
        auto captureMenu=[&](const char* name,int selection=0){tick(250);bool written=false;auto& desktop=juce::Desktop::getInstance();
            juce::Component::SafePointer<juce::Component> popup;
            for(int i=0;i<desktop.getNumComponents();++i){auto* c=desktop.getComponent(i);if(c!=editor.get()&&c->isShowing()&&c->getWidth()>90&&c->getHeight()>60){written |= capture(name,*c);popup=c;}}
            if(selection!=0 && popup!=nullptr){
                if(selection==2)popup->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
                if(popup!=nullptr)popup->keyPressed(juce::KeyPress(juce::KeyPress::returnKey));
            }
            else juce::PopupMenu::dismissAllActiveMenus();
            tick(150);juce::PopupMenu::dismissAllActiveMenus();tick(100);return written;};
        tick(600);juce::ComboBox* combo=nullptr;juce::Button* settings=nullptr;juce::Button* logo=nullptr;juce::Slider* intensity=nullptr;
        for(int i=0;i<editor->getNumChildComponents();++i){auto* c=editor->getChildComponent(i);if(auto* b=dynamic_cast<juce::Button*>(c)){if(b->getButtonText()=="Settings")settings=b;if(b->getButtonText()=="SkellCore icon theme")logo=b;}
            if(auto* box=dynamic_cast<juce::ComboBox*>(c))combo=box;
            if(auto* slider=dynamic_cast<juce::Slider*>(c))if(slider->isVisible()&&slider->getProperties().contains("cosmicPlanet")&&int(slider->getProperties()["cosmicPlanet"])==0)intensity=slider;}
        if(!combo||!settings||!logo||!intensity)return 1;
        bool ok=capture("idle_before.png",*editor);tick(1500);ok &=capture("idle_after.png",*editor);
        intensity->setValue(85.,juce::sendNotificationSync);tick(70);ok &=capture("knob_reaction.png",*editor);
        combo->showPopup();ok &=captureMenu("preset_menu.png");settings->triggerClick();ok &=captureMenu("settings_menu.png",1);
        const bool motionMenuOk=!processor.displayMotion.load();ok &=motionMenuOk;
        logo->triggerClick();ok &=captureMenu("icon_theme_menu.png",2);
        const bool themeMenuOk=processor.displaySkin.load()==2;ok &=themeMenuOk;
        std::cout<<"Real popup keyboard selection motion="<<motionMenuOk<<" theme="<<themeMenuOk<<"\n";
        tick(120);ok &=capture("ivory_icon.png",*editor);
        processor.displaySkin.store(3);tick(120);ok &=capture("obsidian_icon.png",*editor);
        tick(200);ok &=capture("motion_off_before.png",*editor);tick(1000);ok &=capture("motion_off_after.png",*editor);
        editor->removeFromDesktop();std::cout<<"Native menus and motion capture "<<(ok?"PASS":"FAIL")<<"\n";return ok?0:1;
    }
    // Verify the combined Analog defaults and actual processor output against
    // the previously tested full Refine engine; Digital remains the old path.
    auto combined=[](CrispAudioProcessor& p){
        return p.apvts.getRawParameterValue("harmonicMode")->load()>.5f &&
               p.apvts.getRawParameterValue("warmthMode")->load()>.5f &&
               p.apvts.getRawParameterValue("refineMode")->load()>.5f;
    };
    if(!combined(processor)){std::cerr<<"unified Analog defaults FAIL\n";return 1;}
    auto verifyEngine=[&](CrispAudioProcessor& p, crispy::Controls controls){
        for(double rate:{44100.,48000.,96000.,192000.}){
            p.prepareToPlay(rate,257);crispy::Engine reference;reference.prepare(rate,controls);
            juce::AudioBuffer<float> a(2,257),b(2,257);juce::MidiBuffer midi;
            for(int block=0;block<40;++block){
                for(int i=0;i<257;++i)for(int ch=0;ch<2;++ch){
                    const float x=.32f*std::sin(float(block*257+i)*.071f)+.12f*std::cos(float(block*257+i)*.019f+float(ch));
                    a.setSample(ch,i,x);b.setSample(ch,i,x);
                }
                p.processBlock(a,midi);reference.process(b.getWritePointer(0),b.getWritePointer(1),257);
                for(int ch=0;ch<2;++ch)for(int i=0;i<257;++i)
                    if(std::abs(a.getSample(ch,i)-b.getSample(ch,i))>2.e-6f)return false;
            }
        }
        return true;
    };
    crispy::Controls unified;unified.harmonic=unified.warmth=unified.refine=1.f;
    if(!verifyEngine(processor,unified)){std::cerr<<"unified Analog audio FAIL\n";return 1;}
    processor.apvts.getParameter("analogMode")->setValueNotifyingHost(0.f);
    crispy::Controls digital;digital.analog=0.f;
    if(!verifyEngine(processor,digital)){std::cerr<<"Digital compatibility FAIL\n";return 1;}
    processor.apvts.getParameter("analogMode")->setValueNotifyingHost(1.f);
    processor.prepareToPlay(48000,512);
    std::cout<<"unified Analog and Digital audio PASS (4 rates)\n";
    // State persistence and all existing parameter IDs are checked before opening the real editor.
    juce::MemoryBlock state;
    auto* drive=processor.apvts.getParameter("drive"); drive->setValueNotifyingHost(drive->convertTo0to1(7.f));
    processor.displaySkin.store(3);processor.displayMotion.store(false);
    processor.getStateInformation(state);CrispAudioProcessor recalled;recalled.setStateInformation(state.getData(),int(state.getSize()));
    if(recalled.displaySkin.load()!=3||recalled.displayMotion.load()){std::cerr<<"display state recall FAIL\n";return 1;}
    processor.displaySkin.store(1);processor.displayMotion.store(true);
    if(std::abs(recalled.apvts.getRawParameterValue("drive")->load()-7.f)>.001f || recalled.getParameters().size()!=15){std::cerr<<"state FAIL\n";return 1;}
    // Old states must clear the new opt-in even when recalled over an active contour.
    auto old=processor.apvts.copyState();auto oldRefine=old.getChildWithProperty("id","refineMode");
    if(!oldRefine.isValid()){std::cerr<<"missing refine state\n";return 1;}
    old.removeChild(oldRefine,nullptr);
    juce::MemoryBlock warmOnly;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),warmOnly);
    auto oldContour=old.getChildWithProperty("id","harmonicMode");
    if(!oldContour.isValid()){std::cerr<<"missing contour state\n";return 1;}
    auto oldWarm=old.getChildWithProperty("id","warmthMode");
    if(!oldWarm.isValid()){std::cerr<<"missing warmth state\n";return 1;}
    old.removeChild(oldWarm,nullptr);
    juce::MemoryBlock contourOnly;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),contourOnly);
    old.removeChild(oldContour,nullptr);juce::MemoryBlock legacy;juce::AudioProcessor::copyXmlToBinary(*old.createXml(),legacy);
    auto* harmonic=processor.apvts.getParameter("harmonicMode");harmonic->setValueNotifyingHost(1.f);
    auto* warm=processor.apvts.getParameter("warmthMode");warm->setValueNotifyingHost(1.f);
    auto* refine=processor.apvts.getParameter("refineMode");refine->setValueNotifyingHost(1.f);
    processor.getStateInformation(state);recalled.setStateInformation(state.getData(),int(state.getSize()));
    if(recalled.apvts.getRawParameterValue("refineMode")->load()<.5f){std::cerr<<"refine state FAIL\n";return 1;}
    recalled.setStateInformation(warmOnly.getData(),int(warmOnly.getSize()));
    if(recalled.apvts.getRawParameterValue("refineMode")->load()>.5f){std::cerr<<"warm state migration FAIL\n";return 1;}
    recalled.setStateInformation(state.getData(),int(state.getSize()));
    if(recalled.apvts.getRawParameterValue("harmonicMode")->load()<.5f||recalled.apvts.getRawParameterValue("warmthMode")->load()<.5f){std::cerr<<"new state FAIL\n";return 1;}
    recalled.setStateInformation(contourOnly.getData(),int(contourOnly.getSize()));
    if(recalled.apvts.getRawParameterValue("warmthMode")->load()>.5f){std::cerr<<"contour state migration FAIL\n";return 1;}
    recalled.setStateInformation(legacy.getData(),int(legacy.getSize()));
    if(recalled.apvts.getRawParameterValue("harmonicMode")->load()>.5f||recalled.apvts.getRawParameterValue("warmthMode")->load()>.5f){std::cerr<<"legacy state FAIL\n";return 1;}
    if(recalled.apvts.getRawParameterValue("refineMode")->load()>.5f){std::cerr<<"legacy refine state FAIL\n";return 1;}
    crispy::Controls legacyAudio;legacyAudio.drive=7.f;
    if(!verifyEngine(recalled,legacyAudio)){std::cerr<<"legacy Analog audio FAIL\n";return 1;}
    harmonic->setValueNotifyingHost(1.f);warm->setValueNotifyingHost(1.f);refine->setValueNotifyingHost(1.f);std::cout<<"state PASS (15 parameters, legacy/contour/warm migration, refine recall)\n";
    drive->setValueNotifyingHost(drive->convertTo0to1(3.f));
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());editor->setVisible(true);
    auto* mb=processor.apvts.getParameter("multiband");
    juce::AudioBuffer<float> signal(2,512);juce::MidiBuffer midi;
    bool ok=true;
    int analogButtons=0;
    for(int i=0;i<editor->getNumChildComponents();++i)if(auto* button=dynamic_cast<juce::ToggleButton*>(editor->getChildComponent(i))){
        const auto name=button->getButtonText();
        if(name=="ANALOG MODE")++analogButtons;
        if(name=="HARMONIC"||name=="WARM"||name=="REFINE")ok=false;
    }
    ok &= analogButtons==1;
    std::cout<<"single Analog control "<<(ok?"PASS":"FAIL")<<"\n";
    // The sculpture must be an actual transparent, non-flat 3D view. Compare
    // two camera poses, and verify role accents use the exact Studio color.
    const auto front=crispy::skull3d::render(0.f), angled=crispy::skull3d::render(.60f);
    int solidPixels=0, changedPixels=0, minLight=255,maxLight=0;
    for(int y=0;y<front.getHeight();++y)for(int x=0;x<front.getWidth();++x){
        auto a=front.getPixelAt(x,y),b=angled.getPixelAt(x,y);
        if(a.getAlpha()>0){++solidPixels;minLight=std::min(minLight,int(a.getGreen()));maxLight=std::max(maxLight,int(a.getGreen()));}
        if(a!=b)++changedPixels;
    }
    const auto& sculpt=crispy::skull3d::model();
    const bool meshValid=sculpt.vertices.size()==size_t(crispy::skullmesh::vertexCount)
        && sculpt.faces.size()==size_t(crispy::skullmesh::faceCount) && sculpt.vertices.size()>1000 && sculpt.faces.size()<10000;
    int occluded=0;for(auto v:sculpt.vertices)if(v.ao<.8f&&v.visibility<.5f)++occluded;
    std::cout<<"Blender mesh and baked occlusion "<<(meshValid&&occluded>20?"PASS":"FAIL")<<" vertices="<<sculpt.vertices.size()<<" faces="<<sculpt.faces.size()<<" occluded="<<occluded<<"\n";
    ok &= meshValid && occluded>20;
    const bool sculptureOk=solidPixels>2000 && solidPixels<front.getWidth()*front.getHeight()*9/10
        && changedPixels>1000 && maxLight-minLight>65 && front.getPixelAt(0,0).getAlpha()==0;
    const bool paletteOk=crispy::cosmic::roleColour(0).getARGB()==0xffa3ff39u
        && crispy::cosmic::roleColour(1)!=crispy::cosmic::roleColour(2)
        && crispy::cosmic::roleColour(2)!=crispy::cosmic::roleColour(3);
    std::cout<<"Sculpture projection and depth "<<(sculptureOk?"PASS":"FAIL")<<" solid="<<solidPixels<<" changed="<<changedPixels<<" light range="<<maxLight-minLight<<"\n";
    std::cout<<"Studio role colors "<<(paletteOk?"PASS":"FAIL")<<"\n";
    ok &= sculptureOk && paletteOk;
    const auto glowBody=crispy::anatomy::render(0.f,.03f,0.f,.2f);
    const auto glowSprite=crispy::anatomy::spectralBloom(glowBody);
    int haloPixels=0;for(int y=0;y<glowSprite.getHeight();++y)for(int x=0;x<glowSprite.getWidth();++x)
        if(glowSprite.getPixelAt(x,y).getAlpha()>12 && glowBody.getPixelAt(2*x,2*y).getAlpha()==0)++haloPixels;
    const bool glowOk=haloPixels>80 && glowSprite.getPixelAt(0,0).getAlpha()==0;
    std::cout<<"Cached spectral bloom "<<(glowOk?"PASS":"FAIL")<<" halo pixels="<<haloPixels<<"\n";ok &= glowOk;
    // A proper planet has a shaded night-side and a ring projecting outside
    // the sphere without painting opaque pixels into the distant corners.
    bool spritesOk=true;
    for(int i=0;i<5;++i){auto asset=crispy::cosmic::blenderPlanet(i);spritesOk &= asset.isValid() && asset.getWidth()==512 && asset.getHeight()==512 && asset.hasAlphaChannel() && asset.getPixelAt(0,0).getAlpha()==0;}
    std::cout<<"Embedded Blender planet sprites "<<(spritesOk?"PASS":"FAIL")<<"\n";
    ok &= spritesOk;
    const auto globe=crispy::cosmic::planet(0), ringed=crispy::cosmic::planet(1);
    auto sample=[&](const juce::Image& im,float u,float v,float extent){return im.getPixelAt(juce::jlimit(0,im.getWidth()-1,int((u/extent+1)*float(im.getWidth())*.5f)),juce::jlimit(0,im.getHeight()-1,int((v/extent+1)*float(im.getHeight())*.5f)));};
    int ringOutside=0;
    for(int y=0;y<ringed.getHeight();++y)for(int x=0;x<ringed.getWidth();++x){float u=(2.f*(float(x)+.5f)/float(ringed.getWidth())-1.f)*1.37f,v=(2.f*(float(y)+.5f)/float(ringed.getHeight())-1.f)*1.37f;if(u*u+v*v>1.065f*1.065f && ringed.getPixelAt(x,y).getAlpha()>30)++ringOutside;}
    const bool planetDepth=sample(globe,-.48f,-.38f,1.08f).getGreen()>sample(globe,.65f,.32f,1.08f).getGreen()+35
        && ringOutside>400 && ringed.getPixelAt(0,0).getAlpha()==0;
    std::cout<<"Planet illumination and ring projection "<<(planetDepth?"PASS":"FAIL")<<" ring pixels="<<ringOutside<<"\n";
    ok &= planetDepth;

    const auto bodyA=crispy::anatomy::render(0.f,.03f,0.f,.2f), bodyB=crispy::anatomy::render(.28f,.02f,1.f,.8f);
    int bodySolid=0, bodyMotion=0, bodyDark=255, bodyLight=0;
    for(int y=0;y<bodyA.getHeight();++y)for(int x=0;x<bodyA.getWidth();++x){auto a=bodyA.getPixelAt(x,y),b=bodyB.getPixelAt(x,y);if(a.getAlpha()){++bodySolid;bodyDark=std::min(bodyDark,int(a.getGreen()));bodyLight=std::max(bodyLight,int(a.getGreen()));}if(a!=b)++bodyMotion;}
    const bool bodyOk=bodySolid>1600 && bodySolid<bodyA.getWidth()*bodyA.getHeight()/3 && bodyMotion>1800 && bodyLight-bodyDark>70 && bodyA.getPixelAt(0,0).getAlpha()==0;
    std::cout<<"Anatomical mesh depth and articulation "<<(bodyOk?"PASS":"FAIL")<<" vertices="<<crispy::anatomy::model().vertices.size()<<" faces="<<crispy::anatomy::model().faces.size()<<" solid="<<bodySolid<<" motion="<<bodyMotion<<"\n";
    ok &= bodyOk;

    // The spectral figure must be genuinely translucent, with an articulated
    // lower limbs retained and different front/back smoke density (not a static image).
    int translucent=0,upper=0,lower=0,leftLeg=0,rightLeg=0;
    for(int y=0;y<bodyA.getHeight();++y)for(int x=0;x<bodyA.getWidth();++x){const auto a=bodyA.getPixelAt(x,y).getAlpha();if(a>15&&a<230)++translucent;if(y<180&&a>20)++upper;if(y>260&&a>20){++lower;if(x<150)++leftLeg;else ++rightLeg;}}
    const auto vapour0=crispy::anatomy::makeVapor(0.f,true),vapour1=crispy::anatomy::makeVapor(crispy::anatomy::pi*.5f,true),vapourWrap=crispy::anatomy::makeVapor(2.f*crispy::anatomy::pi,true),vapourBack=crispy::anatomy::makeVapor(0.f,false);
    int moving=0,layered=0,wrapDiff=0;for(int y=0;y<vapour0.getHeight();++y)for(int x=0;x<vapour0.getWidth();++x){auto a=vapour0.getPixelAt(x,y);if(a!=vapour1.getPixelAt(x,y))++moving;if(a!=vapourBack.getPixelAt(x,y))++layered;if(std::abs(int(a.getAlpha())-int(vapourWrap.getPixelAt(x,y).getAlpha()))>1)++wrapDiff;}
    const auto& anatomyMesh=crispy::anatomy::model();
    const auto integratedHead=std::count_if(anatomyMesh.vertices.begin(),anatomyMesh.vertices.end(),[](const auto& v){return v.group==9;});
    auto wrapLayer=[](float phase,bool foreground){juce::Image im(juce::Image::ARGB,214,240,true);juce::Graphics g(im);crispy::anatomy::wrappedMist(g,.19f,-.065f,phase,0.f,.5f,foreground);return im;};
    const auto nearWrap=wrapLayer(0.f,true),farWrap=wrapLayer(0.f,false),movingWrap=wrapLayer(1.f,true);
    int wrapFront=0,wrapBack=0,wrapMoving=0,wrapLeg=0;
    for(int y=0;y<240;++y)for(int x=0;x<214;++x){auto a=nearWrap.getPixelAt(x,y),b=farWrap.getPixelAt(x,y);if(a.getAlpha()>5){++wrapFront;if(y>170)++wrapLeg;}if(b.getAlpha()>5)++wrapBack;if(a!=movingWrap.getPixelAt(x,y))++wrapMoving;}
    const bool spiritOk=wrapFront>200&&wrapBack>200&&wrapLeg>70&&wrapMoving>300&&leftLeg>60&&rightLeg>60&&translucent>1500&&upper>1000&&lower>140&&moving>1000&&layered>1000&&wrapDiff<20&&size_t(integratedHead)==sculpt.vertices.size();
    std::cout<<"Spectral transmission, visible legs and layered seamless motion "<<(spiritOk?"PASS":"FAIL")<<" translucent="<<translucent<<" legs L/R="<<leftLeg<<"/"<<rightLeg<<" wraps F/B="<<wrapFront<<"/"<<wrapBack<<" leg wrap="<<wrapLeg<<" distal="<<lower<<" moving="<<moving<<" layers="<<layered<<" wrap="<<wrapDiff<<" integrated skull vertices="<<integratedHead<<"\n";ok &= spiritOk;

    // Actual per-pixel bone depth must change the foreground optical density,
    // and the articulated pose must close at the phase boundary.
    const auto depthBody=crispy::anatomy::render(.19f,-.065f,.61f,.5f);
    auto splitVolume=crispy::anatomy::volumeMist(.19f,-.065f,.61f,.5f,&crispy::anatomy::boneDepth());
    auto unsplitVolume=crispy::anatomy::volumeMist(.19f,-.065f,.61f,.5f);
    auto cycleStart=crispy::anatomy::volumeMist(.19f,-.065f,0.f,.5f),cycleEnd=crispy::anatomy::volumeMist(.19f,-.065f,2.f*crispy::anatomy::pi,.5f);
    int depthChanged=0,seam=0;double seamError=0.;
    for(int y=0;y<240;++y)for(int x=0;x<214;++x){
        if(std::abs(int(splitVolume.nearImage.getPixelAt(x,y).getAlpha())-int(unsplitVolume.nearImage.getPixelAt(x,y).getAlpha()))>2)++depthChanged;
        int d=std::abs(int(cycleStart.nearImage.getPixelAt(x,y).getAlpha())-int(cycleEnd.nearImage.getPixelAt(x,y).getAlpha()));seamError+=d;if(d>2)++seam;
    }
    const auto pose0=crispy::anatomy::SpiritPose(0.f),pose1=crispy::anatomy::SpiritPose(1.4f),pose2=crispy::anatomy::SpiritPose(2.f*crispy::anatomy::pi);
    auto hand=crispy::anatomy::Vec{-47,-5,-29};
    auto h0=pose0.point(hand,5),h1=pose1.point(hand,5),h2=pose2.point(hand,5);
    const bool volumeOk=depthChanged>20&&seam<50&&seamError<1200.&&std::abs(h0.z-h1.z)>1.f&&crispy::anatomy::dot(h2-h0,h2-h0)<.0001f;
    std::cout<<"Depth-aware optical density and seamless articulated 3D pose "<<(volumeOk?"PASS":"FAIL")<<" occlusion pixels="<<depthChanged<<" seam="<<seam<<" seam alpha error="<<seamError<<" hand depth motion="<<std::abs(h0.z-h1.z)<<"\n";ok &= volumeOk;

    // The baked density is a real time-varying volume. Check temporal
    // closure and verify a known depth plane changes the ray integral.
    const auto& densityAtlas=crispy::flow::atlas();
    std::vector<float> d0,d1,d2;
    crispy::flow::interpolate(0.f,d0);crispy::flow::interpolate(1.7f,d1);crispy::flow::interpolate(2.f*crispy::anatomy::pi,d2);
    double change=0.,closure=0.;for(size_t i=0;i<d0.size();++i){change+=std::abs(d0[i]-d1[i]);closure+=std::abs(d0[i]-d2[i]);}
    std::vector<float> nearPlane(300*336,-40.f),farPlane(300*336,40.f);
    auto nearRay=crispy::flow::render(.2f,-.08f,1.2f,.6f,&nearPlane),farRay=crispy::flow::render(.2f,-.08f,1.2f,.6f,&farPlane);
    int splitPixels=0;for(int y=0;y<nearRay.nearImage.getHeight();++y)for(int x=0;x<nearRay.nearImage.getWidth();++x)
        if(int(farRay.nearImage.getPixelAt(x,y).getAlpha())-int(nearRay.nearImage.getPixelAt(x,y).getAlpha())>5)++splitPixels;
    const bool flowOk=densityAtlas.size()==size_t(crispy::flow::cells*crispy::flow::frames)&&change>100.&&closure<.001&&splitPixels>500;
    std::cout<<"Simulated 3D fluid density, cycle and ray depth "<<(flowOk?"PASS":"FAIL")<<" voxels="<<densityAtlas.size()<<" motion="<<change<<" seam="<<closure<<" split pixels="<<splitPixels<<"\n";ok &= flowOk;

    crispy::anatomy::PoseCache cacheProbe;
    cacheProbe.get(.19f,-.065f,.61f,.50f);const auto cached=cacheProbe.composite;
    cacheProbe.get(.19f,-.065f,.615f,.51f);const auto reused=cacheProbe.composite;
    cacheProbe.get(.24f,-.04f,1.25f,.70f);const auto changedComposite=cacheProbe.composite;
    const bool compositeOk=cached.isValid() && cached==reused && changedComposite.isValid() && changedComposite!=cached;
    std::cout<<"Composited spectral pose cache "<<(compositeOk?"PASS":"FAIL")<<"\n";ok &= compositeOk;

    // Exercise shipping playback, including the exact last/first seam.
    if(crispy::cinematic::atlas().isValid()){
        crispy::cinematic::Playback playback;
        auto first=playback.sample(0.f).createCopy(),middle=playback.sample(1.3f).createCopy();
        auto loop=playback.sample(juce::MathConstants<float>::twoPi).createCopy();
        int changed=0,seamPixels=0;
        for(int y=0;y<first.getHeight();++y)for(int x=0;x<first.getWidth();++x){changed+=first.getPixelAt(x,y)!=middle.getPixelAt(x,y);seamPixels+=first.getPixelAt(x,y)!=loop.getPixelAt(x,y);}
        auto before=playback.sample(juce::MathConstants<float>::twoPi-.0001f).createCopy();
        int nearSeam=0;for(int y=0;y<first.getHeight();++y)for(int x=0;x<first.getWidth();++x)nearSeam+=std::abs(int(first.getPixelAt(x,y).getAlpha())-int(before.getPixelAt(x,y).getAlpha()))>2;
        const bool playbackOk=changed>1500&&seamPixels==0&&nearSeam<40;
        std::cout<<"Shared cinematic loop "<<(playbackOk?"PASS":"FAIL")<<" frames="<<crispy::cinematic::count<<" changed="<<changed<<" seam="<<seamPixels<<" near seam="<<nearSeam<<"\n";ok &= playbackOk;
    }else{std::cout<<"Shared cinematic loop FAIL missing atlas\n";ok=false;}
    // Sample the whole animation cycle, not just the two display captures.
    // Every pose must preserve the complete figure within the render canvas.
    int boundary=0,minLeg=100000,minMargin=100000;
    for(int i=0;i<13;++i){float phase=2.f*crispy::anatomy::pi*float(i)/12.f;
        auto frame=crispy::anatomy::render(.21f+.19f*std::sin(phase),-.08f+.095f*std::cos(phase+.35f),phase,.65f);
        int leg=0,left=frame.getWidth(),right=-1,top=frame.getHeight(),bottom=-1;
        for(int y=0;y<frame.getHeight();++y)for(int x=0;x<frame.getWidth();++x){if(frame.getPixelAt(x,y).getAlpha()>15){if(y>260)++leg;left=std::min(left,x);right=std::max(right,x);top=std::min(top,y);bottom=std::max(bottom,y);if(x==0||y==0||x==frame.getWidth()-1||y==frame.getHeight()-1)++boundary;}}
        minLeg=std::min(minLeg,leg);minMargin=std::min(minMargin,std::min({left,top,frame.getWidth()-1-right,frame.getHeight()-1-bottom}));
    }
    const bool wholeCycleOk=boundary==0&&minLeg>100&&minMargin>=1;
    std::cout<<"Full-cycle pose bounds and lower limbs "<<(wholeCycleOk?"PASS":"FAIL")<<" boundary pixels="<<boundary<<" minimum canvas margin="<<minMargin<<" minimum leg pixels="<<minLeg<<"\n";ok &= wholeCycleOk;

    // A right-channel-only transient must reach the header; reading consumes it.
    signal.clear();for(int i=0;i<512;++i)signal.setSample(1,i,.2f*std::sin(float(i)*.13f));
    processor.processBlock(signal,midi);
    const auto transient=processor.consumeOutputPeak();const bool meterOk=transient>0.f && processor.consumeOutputPeak()<=0.f;
    ok &= meterOk;std::cout<<"Stereo peak and consume "<<(meterOk?"PASS":"FAIL")<<"\n";
#if CRISPY_QUICK4
    // Exercise actual ComboBox notification path, not a manually synthesized state.
    for(int i=0;i<editor->getNumChildComponents();++i)if(auto* combo=dynamic_cast<juce::ComboBox*>(editor->getChildComponent(i))){
        auto errors=quick4::selectCombo(*combo,2,[&]{juce::MessageManager::getInstance()->runDispatchLoopUntil(100);},[&]{juce::StringArray e;if(std::abs(processor.apvts.getRawParameterValue("drive")->load()-4.f)>.051f||processor.apvts.getRawParameterValue("analogMode")->load()>.5f)e.add("EDM preset mismatch");return e;});
        ok &= errors.isEmpty();std::cout<<"Preset menu semantic selection "<<(errors.isEmpty()?"PASS":"FAIL")<<"\n";
        for(int id=4;id<=9;++id){auto result=quick4::selectCombo(*combo,id,[&]{juce::MessageManager::getInstance()->runDispatchLoopUntil(100);},[&]{juce::StringArray e;if(processor.apvts.getRawParameterValue("harmonicMode")->load()<.5f||processor.apvts.getRawParameterValue("multiband")->load()<.5f||processor.apvts.getRawParameterValue("analogMode")->load()<.5f)e.add("Musical preset mismatch");if((processor.apvts.getRawParameterValue("warmthMode")->load()>.5f)!=(id>=8))e.add("Warm character mismatch");return e;});ok &= result.isEmpty();std::cout<<"Musical preset "<<id<<" "<<(result.isEmpty()?"PASS":"FAIL")<<"\n";}
        // Return to original compact intensity control before testing its attachment.
        processor.apvts.getParameter("multiband")->setValueNotifyingHost(0.f);processor.apvts.getParameter("harmonicMode")->setValueNotifyingHost(0.f);warm->setValueNotifyingHost(0.f);juce::MessageManager::getInstance()->runDispatchLoopUntil(100);
    }
    // Exercise a real planet knob via its existing JUCE SliderAttachment.
    bool planetBinding=false;
    for(int i=0;i<editor->getNumChildComponents();++i)if(auto* slider=dynamic_cast<juce::Slider*>(editor->getChildComponent(i))){
        if(slider->isVisible() && slider->getProperties().contains("cosmicPlanet") && std::abs(slider->getMaximum()-100.0)<.00001 && std::abs(slider->getValue()-50.0)<.00001){
            slider->setValue(73.0,juce::sendNotificationSync);
            planetBinding=std::abs(processor.apvts.getRawParameterValue("intensity")->load()-73.f)<.051f;
            slider->setValue(50.0,juce::sendNotificationSync);break;
        }
    }
    ok &= planetBinding;std::cout<<"Planet knob parameter binding "<<(planetBinding?"PASS":"FAIL")<<"\n";
    // Exact round trip of the modified 15-parameter state on independent instances.
    auto roundTrip=quick4::presetRoundTrip(processor,recalled);
    ok &= bool(roundTrip.getProperty("passed",false));
    quick4::writeReport(out.getChildFile("state.json"),roundTrip);
    const float defaults[]={50.f,50.f,50.f,50.f,100.f,0.f,1.f,3.f,-24.f,2.5f,12.f,5.f,1.f,1.f,1.f};
    const char* ids[]={"intensity","intensityLow","intensityMid","intensityHigh","mix","multiband","analogMode","drive","threshold","ratio","knee","makeup","harmonicMode","warmthMode","refineMode"};
    for(size_t i=0;i<15;++i){auto* parameter=processor.apvts.getParameter(ids[i]);parameter->setValueNotifyingHost(parameter->convertTo0to1(defaults[i]));}
    juce::MessageManager::getInstance()->runDispatchLoopUntil(150);
#endif
#if CRISPY_SKELLCORE
    namespace sc=skellcore::ui::headless;
    auto* advanced=static_cast<juce::ToggleButton*>(nullptr);
    for(int i=0;i<editor->getNumChildComponents();++i)
        if(auto* b=dynamic_cast<juce::ToggleButton*>(editor->getChildComponent(i)))
            if(b->getButtonText()=="ADVANCED")advanced=b;
    sc::Options options;options.project="Skell Crispy";
    options.scenes={{"default",560,366,0,0,false},{"multiband",560,366,0,1,false},{"advanced",560,510,0,1,true},{"advanced_single",560,510,0,0,true},{"active",560,366,0,0,false},{"idle_later",560,366,0,0,false},{"digital_advanced",560,510,0,1,true},{"vocal_silk",560,510,0,1,true},{"vocal_velvet",560,510,0,1,true},{"808_ember",560,510,0,1,true}};
    options.mustDiffer={{"default","multiband"},{"advanced","advanced_single"},{"default","active"},{"default","idle_later"},{"advanced","digital_advanced"},{"vocal_silk","vocal_velvet"}};
    options.configure=[&](const sc::Scene& scene){
        harmonic->setValueNotifyingHost(1.f);warm->setValueNotifyingHost(1.f);refine->setValueNotifyingHost(1.f);
        processor.apvts.getParameter("analogMode")->setValueNotifyingHost(scene.id=="digital_advanced"?0.f:1.f);
        processor.prepareToPlay(48000,512);
        mb->setValueNotifyingHost(scene.mode?1.f:0.f);
        if(advanced)advanced->setToggleState(scene.browser,juce::sendNotificationSync);
        if(scene.id=="vocal_silk"||scene.id=="vocal_velvet"||scene.id=="808_ember")for(int i=0;i<editor->getNumChildComponents();++i)if(auto* combo=dynamic_cast<juce::ComboBox*>(editor->getChildComponent(i)))combo->setSelectedId(scene.id=="vocal_silk"?4:(scene.id=="vocal_velvet"?8:9),juce::sendNotificationSync);
        if(scene.id=="active") {for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i)signal.setSample(ch,i,.22f*std::sin(float(i)*.13f));processor.processBlock(signal,midi);}
        for(int i=0;i<30;++i){
            if(scene.id=="active"){for(int ch=0;ch<2;++ch)for(int j=0;j<512;++j)signal.setSample(ch,j,.22f*std::sin(float(j)*.13f));processor.processBlock(signal,midi);}
            juce::MessageManager::getInstance()->runDispatchLoopUntil(15);
        }
        if(scene.id=="advanced"||scene.id=="advanced_single")ok &= combined(processor);
    };
    options.inspect=[&](){juce::StringArray issues;for(int i=0;i<editor->getNumChildComponents();++i){auto* child=editor->getChildComponent(i);if(child->isVisible() && !editor->getLocalBounds().contains(child->getBounds()))issues.add("Visible control outside editor");}return issues;};
    auto report=sc::render(*editor,out.getChildFile("skellcore"),options);ok &= report.passed();
    std::cout<<"SkellCore captures="<<report.captured<<" "<<(report.passed()?"PASS":"FAIL")<<" "<<report.errors.joinIntoString("; ")<<"\n";
#else
    auto capture=[&](const char* name){for(int i=0;i<25;++i)juce::MessageManager::getInstance()->runDispatchLoopUntil(15);auto image=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.0f);auto file=out.getChildFile(name);file.deleteFile();juce::FileOutputStream stream(file);juce::PNGImageFormat png;return png.writeImageToStream(image,stream);};
    ok=capture("default.png");mb->setValueNotifyingHost(1.f);ok &=capture("multiband.png");
    for(int i=0;i<editor->getNumChildComponents();++i)if(auto* b=dynamic_cast<juce::ToggleButton*>(editor->getChildComponent(i)))if(b->getButtonText()=="ADVANCED"){b->setToggleState(true,juce::sendNotificationSync);break;}
    ok &=capture("advanced.png");mb->setValueNotifyingHost(0.f);ok &=capture("advanced-single.png");
#endif
    // A warm real-editor snapshot benchmark; UI paint timing is distinct
    // from DSP callback timing and from native host compositor latency.
    std::array<double,72> paintMs{};
    for(auto& ms:paintMs){
        const auto start=std::chrono::steady_clock::now();
        auto frame=editor->createComponentSnapshot(editor->getLocalBounds(),true,1.f);
        ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        if(!frame.isValid())ok=false;
        juce::MessageManager::getInstance()->runDispatchLoopUntil(8);
    }
    std::sort(paintMs.begin(),paintMs.end());
    std::cout<<"Real editor snapshot p50="<<paintMs[36]<<" ms p95="<<paintMs[68]<<" ms max="<<paintMs.back()<<" ms\n";
    editor.reset();
    std::cout<<(ok?"capture PASS":"capture FAIL")<<std::endl;
#if CRISPY_QUICK4
    harmonic->setValueNotifyingHost(1.f);warm->setValueNotifyingHost(1.f);refine->setValueNotifyingHost(1.f);
    auto ab=out.getChildFile("quick4-ab");ab.createDirectory();
    bool audioOk=quick4::renderAB(processor,ab,48000,512,3)==0;ok &= audioOk;
    std::cout<<"Quick4 audio regression "<<(audioOk?"PASS":"FAIL")<<'\n';
    for(double rate:{48000.,192000.}){
        std::vector<std::unique_ptr<CrispAudioProcessor>> owned;std::vector<juce::AudioProcessor*> group;
        for(int i=0;i<8;++i){auto p=std::make_unique<CrispAudioProcessor>();p->apvts.getParameter("multiband")->setValueNotifyingHost(1.f);p->apvts.getParameter("harmonicMode")->setValueNotifyingHost(1.f);p->apvts.getParameter("warmthMode")->setValueNotifyingHost(1.f);p->apvts.getParameter("refineMode")->setValueNotifyingHost(1.f);p->setRateAndBufferSizeDetails(rate,128);p->prepareToPlay(rate,128);group.push_back(p.get());owned.push_back(std::move(p));}
        auto timing=quick4::profile(group,{512,64,128,rate});
        bool timingOk=bool(timing.getProperty("passed",false));ok &= timingOk;
        quick4::writeReport(out.getChildFile("timing-"+juce::String(int(rate))+".json"),timing);
        std::cout<<"Quick4 serial 8-instance profile at "<<rate<<" Hz "<<(timingOk?"PASS":"FAIL")<<"\n";
    }
#endif
    return ok?0:1;
}
