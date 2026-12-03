#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "SpectralSkeleton.h"
#include "SkellCore/SkellHardwareUI.h"
#include "../SkellCore/include/SkellCore/SkullTheme.h"

// =============================================================================
//  CrispLookAndFeel  —  Dark minimal style
// =============================================================================
class CrispLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CrispLookAndFeel();
    float planetPhase=0.f;

    void drawRotarySlider (juce::Graphics&,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider&) override;

    void drawLabel (juce::Graphics&, juce::Label&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground(juce::Graphics&,int,int) override;
    juce::Font getPopupMenuFont() override;
    void getIdealPopupMenuItemSize(const juce::String&,bool,int,int&,int&) override;
    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu(juce::ComboBox&,juce::Label&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    // Colour palette
    static constexpr auto kBackground = 0xff091008;  // Skell Studio coloured dark
    static constexpr auto kKnobBody   = 0xff222729;  // dark surface
    static constexpr auto kKnobRim    = 0xff454b4d;  // subtle rim
    static constexpr auto kArcActive  = 0xffa3ff39;  // Skell Studio MAIN
    static constexpr auto kArcTrack   = 0xff343d34;  // dim track
    static constexpr auto kText       = 0xfff1f5f0;  // Skell Studio text
    static constexpr auto kDot        = 0xffffffff;  // pure white indicator
};

// Keep the shared SkellCore glyph and keyboard-focus treatment, but scale
// the decorative housing inside a larger, unchanged accessible hit area.
class CrispSettingsButton final : public juce::Button {
public:
    CrispSettingsButton():juce::Button("Settings") {setButtonText("Settings");}
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        juce::Graphics::ScopedSaveState save(g);
        constexpr float scale=.80f;
        g.addTransform(juce::AffineTransform::scale(scale).translated((float(getWidth())-34.f*scale)*.5f,(float(getHeight())-30.f*scale)*.5f));
        skellcore::ui::drawHardwareIconButton(g,{0.f,0.f,34.f,30.f},skellcore::ui::HardwareGlyph::Settings,true,over,down,
            juce::Colour(CrispLookAndFeel::kArcActive),juce::Colour(0xff0c1512),juce::Colour(0xff091008),hasKeyboardFocus(true));
    }
};

// Transparent accessible hit target over the painted celestial skull.
class CrispIconButton final : public juce::Button {
public:
    CrispIconButton():juce::Button("SkellCore icon theme") {setButtonText("SkellCore icon theme");}
    void paintButton(juce::Graphics& g,bool over,bool) override {
        if(over||hasKeyboardFocus(true)){g.setColour(juce::Colour(0xffa3ff39).withAlpha(.45f));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),5.f,.8f);}
    }
};

// =============================================================================
//  CrispAudioProcessorEditor
// =============================================================================
class CrispAudioProcessorEditor : public juce::AudioProcessorEditor,
                                   public juce::Button::Listener,
                                   public juce::ComboBox::Listener,
                                   private juce::Timer
{
public:
    explicit CrispAudioProcessorEditor (CrispAudioProcessor&);
    ~CrispAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void buttonClicked (juce::Button*) override;
    void comboBoxChanged (juce::ComboBox* comboBoxThatHasChanged) override;

private:
    void timerCallback() override;
    juce::Image artwork;
    crispy::anatomy::PoseCache skeletonPose;
    float wispPhase = 0.f;
    bool animateWisp = true;
    float orbitPhase=0.f,gestureEnergy=0.f;
    bool visualReady=false,alternateFrame=false;
    skellcore::ui::SkullSkin iconSkin=skellcore::ui::SkullSkin::Neon;
    CrispIconButton iconButton;
    void showDisplayMenu(juce::Component& anchor);
    void syncDisplayPreferences();
    CrispSettingsButton settingsButton;
    bool shownMultiband = false;
    bool shownAnalog = true;
    float meter = 0.f;
    // Shared knob setup helper
    void setupKnob (juce::Slider& knob, int tbW, int tbH);
    // Show/hide knobs and re-layout based on multiband state
    void updateLayout();

    CrispAudioProcessor& processorRef;
    CrispLookAndFeel laf;

    // ── Single-band ───────────────────────────────────────────────────────────
    juce::Slider intensityKnob;
    juce::Label  intensityLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> intensityAttachment;

    // ── Multiband knobs ───────────────────────────────────────────────────────
    juce::Slider lowKnob,  midKnob,  highKnob;
    juce::Label  lowLabel, midLabel, highLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> midAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highAttachment;

    // ── Mix (always visible) ──────────────────────────────────────────────────
    juce::Slider mixKnob;
    juce::Label  mixLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttachment;

    // ── Multiband toggle ──────────────────────────────────────────────────────
    juce::ToggleButton multibandButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> multibandAttachment;

    // ── Presets & Advanced ────────────────────────────────────────────────────
    juce::ComboBox presetMenu;

    juce::ToggleButton advancedButton { "ADVANCED" };
    juce::ToggleButton analogToggle { "ANALOG MODE" };

    juce::Slider driveKnob, threshKnob, ratioKnob, kneeKnob, makeupKnob;
    juce::Label driveLabel, threshLabel, ratioLabel, kneeLabel, makeupLabel;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAttachment, threshAttachment, ratioAttachment, kneeAttachment, makeupAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> analogAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CrispAudioProcessorEditor)
};
