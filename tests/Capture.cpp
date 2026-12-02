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
    // State persistence and all existing parameter IDs are checked before opening the real editor.
    juce::MemoryBlock state;
    auto* drive=processor.apvts.getParameter("drive"); drive->setValueNotifyingHost(drive->convertTo0to1(7.f));
    processor.getStateInformation(state);CrispAudioProcessor recalled;recalled.setStateInformation(state.getData(),int(state.getSize()));
    if(std::abs(recalled.apvts.getRawParameterValue("drive")->load()-7.f)>.001f || recalled.getParameters().size()!=12){std::cerr<<"state FAIL\n";return 1;}
    std::cout<<"state PASS (12 parameters, drive restored)\n";
    drive->setValueNotifyingHost(drive->convertTo0to1(3.f));
    std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());editor->setVisible(true);
    auto* mb=processor.apvts.getParameter("multiband");
    juce::AudioBuffer<float> signal(2,512);juce::MidiBuffer midi;
    bool ok=true;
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
    // A proper planet has a shaded night-side and a ring projecting outside
    // the sphere without painting opaque pixels into the distant corners.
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
    // Exact round trip of the modified 12-parameter state on independent instances.
    auto roundTrip=quick4::presetRoundTrip(processor,recalled);
    ok &= bool(roundTrip.getProperty("passed",false));
    quick4::writeReport(out.getChildFile("state.json"),roundTrip);
    const float defaults[]={50.f,50.f,50.f,50.f,100.f,0.f,1.f,3.f,-24.f,2.5f,12.f,5.f};
    const char* ids[]={"intensity","intensityLow","intensityMid","intensityHigh","mix","multiband","analogMode","drive","threshold","ratio","knee","makeup"};
    for(size_t i=0;i<12;++i){auto* parameter=processor.apvts.getParameter(ids[i]);parameter->setValueNotifyingHost(parameter->convertTo0to1(defaults[i]));}
    juce::MessageManager::getInstance()->runDispatchLoopUntil(150);
#endif
#if CRISPY_SKELLCORE
    namespace sc=skellcore::ui::headless;
    auto* advanced=static_cast<juce::ToggleButton*>(nullptr);
    for(int i=0;i<editor->getNumChildComponents();++i)
        if(auto* b=dynamic_cast<juce::ToggleButton*>(editor->getChildComponent(i)))
            if(b->getButtonText()=="ADVANCED")advanced=b;
    sc::Options options;options.project="Skell Crispy";
    options.scenes={{"default",560,366,0,0,false},{"multiband",560,366,0,1,false},{"advanced",560,510,0,1,true},{"advanced_single",560,510,0,0,true},{"active",560,366,0,0,false},{"idle_later",560,366,0,0,false}};
    options.mustDiffer={{"default","multiband"},{"advanced","advanced_single"},{"default","active"},{"default","idle_later"}};
    options.configure=[&](const sc::Scene& scene){
        processor.prepareToPlay(48000,512);
        mb->setValueNotifyingHost(scene.mode?1.f:0.f);
        if(advanced)advanced->setToggleState(scene.browser,juce::sendNotificationSync);
        if(scene.id=="active") {for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i)signal.setSample(ch,i,.22f*std::sin(float(i)*.13f));processor.processBlock(signal,midi);}
        for(int i=0;i<30;++i){
            if(scene.id=="active"){for(int ch=0;ch<2;++ch)for(int j=0;j<512;++j)signal.setSample(ch,j,.22f*std::sin(float(j)*.13f));processor.processBlock(signal,midi);}
            juce::MessageManager::getInstance()->runDispatchLoopUntil(15);
        }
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
    auto ab=out.getChildFile("quick4-ab");ab.createDirectory();
    bool audioOk=quick4::renderAB(processor,ab,48000,512,3)==0;ok &= audioOk;
    std::cout<<"Quick4 audio regression "<<(audioOk?"PASS":"FAIL")<<'\n';
    for(double rate:{48000.,192000.}){
        std::vector<std::unique_ptr<CrispAudioProcessor>> owned;std::vector<juce::AudioProcessor*> group;
        for(int i=0;i<8;++i){auto p=std::make_unique<CrispAudioProcessor>();p->apvts.getParameter("multiband")->setValueNotifyingHost(1.f);p->setRateAndBufferSizeDetails(rate,128);p->prepareToPlay(rate,128);group.push_back(p.get());owned.push_back(std::move(p));}
        auto timing=quick4::profile(group,{512,64,128,rate});
        bool timingOk=bool(timing.getProperty("passed",false));ok &= timingOk;
        quick4::writeReport(out.getChildFile("timing-"+juce::String(int(rate))+".json"),timing);
        std::cout<<"Quick4 serial 8-instance profile at "<<rate<<" Hz "<<(timingOk?"PASS":"FAIL")<<"\n";
    }
#endif
    return ok?0:1;
}
