#include "PluginProcessor.h"
#include "PluginEditor.h"

// =============================================================================
//  Parameter IDs
// =============================================================================
namespace ParamID
{
    static const juce::String intensity    { "intensity" };
    static const juce::String intensityLow { "intensityLow" };
    static const juce::String intensityMid { "intensityMid" };
    static const juce::String intensityHigh{ "intensityHigh" };
    static const juce::String mix          { "mix" };
    static const juce::String multiband    { "multiband" };
    static const juce::String analogMode   { "analogMode" };
    static const juce::String drive        { "drive" };
    static const juce::String threshold    { "threshold" };
    static const juce::String ratio        { "ratio" };
    static const juce::String knee         { "knee" };
    static const juce::String makeup       { "makeup" };
}

// =============================================================================
//  Parameter layout
// =============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
CrispAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    auto makeSatParam = [](const juce::String& id, const juce::String& name, float def)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), def,
            juce::AudioParameterFloatAttributes{}
                .withLabel ("%")
                .withStringFromValueFunction ([] (float v, int) {
                    return juce::String (v, 1) + " %";
                }));
    };

    layout.add (makeSatParam (ParamID::intensity,     "Intensity",  50.0f));
    layout.add (makeSatParam (ParamID::intensityLow,  "Low",        50.0f));
    layout.add (makeSatParam (ParamID::intensityMid,  "Mid",        50.0f));
    layout.add (makeSatParam (ParamID::intensityHigh, "High",       50.0f));
    layout.add (makeSatParam (ParamID::mix,           "Mix",       100.0f));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::multiband, 1 }, "Multiband", false));

    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamID::analogMode, 1 }, "Analog Mode", true));

    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::drive, 1 }, "Drive",
        juce::NormalisableRange<float> (1.0f, 10.0f, 0.1f), 3.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::threshold, 1 }, "Threshold",
        juce::NormalisableRange<float> (-48.0f, 0.0f, 0.1f), -24.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::ratio, 1 }, "Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f), 2.5f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::knee, 1 }, "Knee",
        juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 12.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { ParamID::makeup, 1 }, "Makeup",
        juce::NormalisableRange<float> (0.0f, 12.0f, 0.1f), 5.0f));

    // Combined Analog is the new-instance default. Keep all three compatibility
    // IDs and their automation behavior so historical project/preset sounds recall.
    // The editor no longer exposes these implementation switches.
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "harmonicMode", 1 }, "Harmonic Contour", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "warmthMode", 1 }, "Warm Character", true));
    layout.add (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "refineMode", 1 }, "Refine and Auto Level", true));
    return layout;
}

// =============================================================================
//  Constructor / Destructor
// =============================================================================
CrispAudioProcessor::CrispAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CrispState", createParameterLayout())
{
    const char* ids[]={"intensity","intensityLow","intensityMid","intensityHigh","mix","multiband","analogMode","drive","threshold","ratio","knee","makeup","harmonicMode","warmthMode","refineMode"};
    for(size_t i=0;i<params.size();++i) params[i]=apvts.getRawParameterValue(ids[i]);
}

CrispAudioProcessor::~CrispAudioProcessor() {}

// =============================================================================
//  Bus layout
// =============================================================================
bool CrispAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& in  = layouts.getMainInputChannelSet();
    const auto& out = layouts.getMainOutputChannelSet();
    if (in != out) return false;
    return in == juce::AudioChannelSet::mono()
        || in == juce::AudioChannelSet::stereo();
}

// =============================================================================
//  Prepare to play
// =============================================================================
crispy::Controls CrispAudioProcessor::readControls() const noexcept
{
    auto get=[&](size_t i){return params[i]->load(std::memory_order_relaxed);};
    return {get(0)*.01f,get(1)*.01f,get(2)*.01f,get(3)*.01f,get(4)*.01f,
            get(5),get(6),get(7),get(8),get(9),get(10),get(11),get(12),get(13),get(14)};
}
void CrispAudioProcessor::prepareToPlay(double sampleRate,int)
{
    engine.prepare(sampleRate,readControls());
    outputPeak.store(0.f,std::memory_order_relaxed);
    setLatencySamples(0);
}
void CrispAudioProcessor::releaseResources() {}
void CrispAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    if(buffer.getNumChannels()==0 || buffer.getNumSamples()==0) return;
    engine.set(readControls());
    engine.process(buffer.getWritePointer(0),buffer.getNumChannels()>1?buffer.getWritePointer(1):nullptr,buffer.getNumSamples());
    const auto peak=buffer.getMagnitude(0,buffer.getNumSamples());
    const auto stereoPeak=buffer.getNumChannels()>1?juce::jmax(peak,buffer.getMagnitude(1,buffer.getNumSamples())):peak;
    auto previous=outputPeak.load(std::memory_order_relaxed);
    for(int attempt=0;attempt<3 && stereoPeak>previous;++attempt)
        if(outputPeak.compare_exchange_weak(previous,stereoPeak,std::memory_order_relaxed)) break;
}

// =============================================================================
//  State persistence
// =============================================================================
void CrispAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("displaySkin",displaySkin.load(),nullptr);
    state.setProperty("displayMotion",displayMotion.load(),nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void CrispAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
    {
        auto incoming=juce::ValueTree::fromXml (*xml);
        displaySkin.store(juce::jlimit(0,3,int(incoming.getProperty("displaySkin",1))));
        displayMotion.store(bool(incoming.getProperty("displayMotion",true)));
        // Missing historical fields mean disabled, NOT the new-instance defaults.
        // Explicitly stored values (including automation-compatible IDs) are kept.
        for(const auto* id:{"harmonicMode","warmthMode","refineMode"}){
            if(!incoming.getChildWithProperty("id", id).isValid()){
                auto current=apvts.copyState().getChildWithProperty("id", id).createCopy();
                if(current.isValid()){current.setProperty("value",0.f,nullptr);incoming.addChild(current,-1,nullptr);}
            }
        }
        apvts.replaceState(incoming);
    }
}

// =============================================================================
//  Editor / Factory
// =============================================================================
juce::AudioProcessorEditor* CrispAudioProcessor::createEditor()
{
    return new CrispAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CrispAudioProcessor();
}
