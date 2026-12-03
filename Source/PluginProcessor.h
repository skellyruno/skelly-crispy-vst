#pragma once

#include <JuceHeader.h>
#include "CrispyDSP.h"

// Original Crisp parameter schema; Skell Crispy processes complementary
// residual bands and shares stereo detector/automation state.
class CrispAudioProcessor : public juce::AudioProcessor
{
public:
    CrispAudioProcessor();
    ~CrispAudioProcessor() override;

    // ── Lifecycle ─────────────────────────────────────────────────────────────
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    using juce::AudioProcessor::processBlock;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // ── Bus layout ────────────────────────────────────────────────────────────
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    // ── Editor ────────────────────────────────────────────────────────────────
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // ── Plugin identity ───────────────────────────────────────────────────────
    const juce::String getName() const override         { return JucePlugin_Name; }
    bool   acceptsMidi() const override                 { return false; }
    bool   producesMidi() const override                { return false; }
    bool   isMidiEffect() const override                { return false; }
    double getTailLengthSeconds() const override        { return 0.0; }

    // ── Programs ──────────────────────────────────────────────────────────────
    int getNumPrograms() override                       { return 1; }
    int getCurrentProgram() override                    { return 0; }
    void setCurrentProgram (int) override               {}
    const juce::String getProgramName (int) override    { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    // ── State persistence ─────────────────────────────────────────────────────
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ── Parameter tree (public for editor attachment) ─────────────────────────
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float getOutputPeak() const noexcept { return outputPeak.load(std::memory_order_relaxed); }
    float consumeOutputPeak() noexcept { return outputPeak.exchange(0.f,std::memory_order_relaxed); }
    // UI-only preferences; never consulted by the audio thread.
    std::atomic<int> displaySkin{1};
    std::atomic<bool> displayMotion{true};

private:
    crispy::Engine engine;
    std::atomic<float> outputPeak { 0.f };
    std::array<std::atomic<float>*,15> params{};
    crispy::Controls readControls() const noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrispAudioProcessor)
};
