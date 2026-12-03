#include "PluginEditor.h"
#include "SkellCore/SkellHardwareUI.h"
#include "../SkellCore/include/SkellCore/SkullTheme.h"
#include "SpectralSkeleton.h"
#include "CosmicSurface.h"

// =============================================================================
//  CrispLookAndFeel
// =============================================================================
CrispLookAndFeel::CrispLookAndFeel()
{
    setColour (juce::Slider::thumbColourId,               juce::Colour (kDot));
    setColour (juce::Slider::rotarySliderFillColourId,    juce::Colour (kArcActive));
    setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (kArcTrack));
    setColour (juce::Label::textColourId,                 juce::Colour (kText));
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (kBackground));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff171d18));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff343d34));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xfff1f5f0));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (kArcActive));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff171d18));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xfff1f5f0));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a4a22));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xfff1f5f0));
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const int planetType = juce::jlimit(0,4,int(slider.getProperties().getWithDefault("cosmicPlanet",0)));
    crispy::cosmic::drawPlanet(g,{float(x),float(y),float(width),float(height)},sliderPos,
        rotaryStartAngle,rotaryEndAngle,planetType,crispy::cosmic::roleColour(planetType),slider.isMouseOverOrDragging());
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.setColour (label.findColour(juce::Label::textColourId));
    g.setFont (getLabelFont (label));
    g.drawText (label.getText(), label.getLocalBounds(),
                label.getJustificationType(), true);
}

juce::Font CrispLookAndFeel::getLabelFont (juce::Label& label)
{
    const bool value=dynamic_cast<juce::Slider*>(label.getParentComponent())!=nullptr;
    return juce::Font(juce::FontOptions(value?13.f:11.5f,value?juce::Font::bold:juce::Font::plain)).withExtraKerningFactor(value?.025f:.065f);
}
juce::Font CrispLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.5f,juce::Font::bold));
}

void CrispLookAndFeel::drawComboBox(juce::Graphics& g,int width,int height,bool down,int,int,int,int,juce::ComboBox& box)
{
    const auto r=juce::Rectangle<float>(float(width),float(height)).reduced(1.f);
    const auto accent=juce::Colour(kArcActive);
    const bool hot=box.isMouseOverOrDragging()||box.hasKeyboardFocus(true)||down;
    g.setColour(juce::Colours::black.withAlpha(.65f));g.fillRoundedRectangle(r.translated(0,1),5.f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff080e0d),r.getX(),r.getY(),juce::Colour(0xff1b2924),r.getX(),r.getBottom(),false));g.fillRoundedRectangle(r,5.f);
    g.setColour(hot?accent.withAlpha(.68f):juce::Colour(0xff71887b).withAlpha(.45f));g.drawRoundedRectangle(r,.5f+4.5f,.8f);
    g.setColour(juce::Colours::white.withAlpha(.09f));g.drawHorizontalLine(height-3,7.f,float(width)-7.f);
    juce::Path chevron;const auto x=float(width)-16.f,y=float(height)*.5f;
    chevron.startNewSubPath(x-4.f,y-2.f);chevron.lineTo(x,y+2.f);chevron.lineTo(x+4.f,y-2.f);
    g.setColour(accent.withAlpha(hot?1.f:.82f));g.strokePath(chevron,juce::PathStrokeType(1.25f,juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
}

void CrispLookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    label.setBounds(26, 1, juce::jmax(1,box.getWidth()-52), box.getHeight()-2);
    label.setJustificationType(juce::Justification::centred);
    label.setFont(getComboBoxFont(box));
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawToggleButton (juce::Graphics& g,
                                          juce::ToggleButton& button,
                                          bool highlighted,
                                          bool down)
{
    auto bounds  = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn    = button.getToggleState();

    const auto accent=juce::Colour(kArcActive);
    const bool focused=button.hasKeyboardFocus(true);
    if(isOn || highlighted || down || focused) {
        auto ink=accent.withAlpha(isOn?.095f:.045f);
        g.setGradientFill(juce::ColourGradient(ink.brighter(.12f),bounds.getX(),bounds.getY(),ink.withAlpha(0.f),bounds.getRight(),bounds.getBottom(),false));
        g.fillRoundedRectangle(bounds,4.f);
        if(focused) {g.setColour(accent.withAlpha(.7f));g.drawRoundedRectangle(bounds,4.f,1.f);}
    }
    if(isOn){juce::ColourGradient glow(accent.withAlpha(0.f),bounds.getX()+6,bounds.getBottom()-1,accent.withAlpha(0.f),bounds.getRight()-6,bounds.getBottom()-1,false);glow.addColour(.5f,accent.withAlpha(.8f));g.setGradientFill(glow);g.fillRect(bounds.getX()+6,bounds.getBottom()-1,bounds.getWidth()-12,1.f);}
    if(button.getButtonText()=="ADVANCED" || button.getButtonText()=="MULTIBAND") {
        auto icon=bounds.removeFromLeft(26.f).withSizeKeepingCentre(13.f,13.f);auto c=icon.getCentre();
        const auto ink=isOn?juce::Colour(kArcActive):juce::Colour(0xffb1c6bd);
        g.setColour(ink);
        if(button.getButtonText()=="ADVANCED") {juce::Path arrow;float sy=isOn?-1.f:1.f;arrow.startNewSubPath(c.x-4.f,c.y-2.f*sy);arrow.lineTo(c.x,c.y+2.f*sy);arrow.lineTo(c.x+4.f,c.y-2.f*sy);g.strokePath(arrow,juce::PathStrokeType(1.45f));}
        else {for(int i=0;i<3;++i){float h=i==1?11.f:6.f;g.fillRoundedRectangle(c.x-5.5f+float(i)*4.5f,c.y-h*.5f,2.f,h,.7f);}}
        g.setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)).withExtraKerningFactor(.065f));
        g.setColour(isOn?juce::Colour(0xffd3ff83):juce::Colour(0xffe6eee4));g.drawText(button.getButtonText(),bounds.toNearestInt().reduced(2,0),juce::Justification::centredLeft,false);
        return;
    }
    auto lamp=bounds.removeFromLeft(19.f).withSizeKeepingCentre(6.f,6.f);
    g.setColour(juce::Colour(0xff080b0c));g.fillEllipse(lamp.expanded(1.f));
    g.setColour(isOn ? juce::Colour(kArcActive) : juce::Colour(0xff5c6b60));g.fillEllipse(lamp);
    g.setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)));
    g.setColour(isOn ? juce::Colour(0xffd3ff83) : juce::Colour(0xfff1f5f0));
    g.drawText(button.getButtonText(),bounds.toNearestInt().reduced(2,0),juce::Justification::centredLeft,false);
}

// =============================================================================
//  CrispAudioProcessorEditor
// =============================================================================

namespace {
// Original three preset IDs and six-control behavior are preserved. New
// musical presets recall all controls and explicitly opt into the contour.
constexpr const char* legacyIds[]={"drive","threshold","ratio","knee","makeup","analogMode"};
constexpr float legacyPresets[3][6]={{2.5f,-24.f,2.5f,12.f,4.f,1.f},{4.f,-18.f,4.f,6.f,5.f,0.f},{7.f,-24.f,10.f,0.f,7.f,0.f}};
constexpr const char* musicalIds[]={"intensity","intensityLow","intensityMid","intensityHigh","mix","multiband","analogMode","drive","threshold","ratio","knee","makeup","harmonicMode","warmthMode"};
constexpr float musicalPresets[6][14]={
    {50,10,34,12,65,1,1,2.3f,-19,2,12,1,1,0}, // Vocal Silk
    {50,18,28,20,55,1,1,1.7f,-15,1.5f,12,0,1,0}, // Drum Punch
    {50,12,55,20,65,1,1,3.2f,-18,2,12,0,1,0}, // 808 Warmth
    {50,7,14,8,40,1,1,1.6f,-16,1.5f,12,0,1,0}, // Mix Color
    {50,10,34,12,65,1,1,2.3f,-19,2,12,1,1,1}, // Vocal Velvet
    {50,12,55,20,65,1,1,3.2f,-18,2,12,0,1,1} // 808 Ember
};
}

// Shared helper: configure a rotary knob's style/colours
void CrispAudioProcessorEditor::setupKnob (juce::Slider& knob, int tbW, int tbH)
{
    knob.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, tbW, tbH);
    knob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                               juce::MathConstants<float>::pi * 2.75f, true);
    knob.setColour (juce::Slider::textBoxTextColourId,       juce::Colour (CrispLookAndFeel::kText));
    knob.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    knob.setColour (juce::Slider::textBoxOutlineColourId,    juce::Colours::transparentBlack);
    knob.setColour (juce::Slider::textBoxHighlightColourId,
                    juce::Colour (CrispLookAndFeel::kArcActive).withAlpha (0.3f));
}

// -----------------------------------------------------------------------------
CrispAudioProcessorEditor::CrispAudioProcessorEditor (CrispAudioProcessor& p)
    : AudioProcessorEditor (&p), processorRef (p)
{
    setLookAndFeel (&laf);
    setOpaque(true);

    // ── Single-band intensity knob ────────────────────────────────────────────
    setupKnob (intensityKnob, 80, 22);
    addAndMakeVisible (intensityKnob);
    intensityLabel.setText ("INTENSITY", juce::dontSendNotification);
    intensityLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (intensityLabel);
    intensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "intensity", intensityKnob);

    // ── Multiband band knobs ──────────────────────────────────────────────────
    const std::array<std::pair<juce::Slider*, juce::Label*>, 3> bands = {
        std::pair { &lowKnob,  &lowLabel  },
        std::pair { &midKnob,  &midLabel  },
        std::pair { &highKnob, &highLabel }
    };
    const std::array<const char*, 3> bandNames { "LOW", "MID", "HIGH" };

    for (size_t i = 0; i < 3; ++i)
    {
        setupKnob (*bands[i].first, 70, 18);
        addAndMakeVisible (*bands[i].first);
        bands[i].second->setText (bandNames[i], juce::dontSendNotification);
        bands[i].second->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*bands[i].second);
    }

    lowAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "intensityLow",  lowKnob);
    midAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "intensityMid",  midKnob);
    highAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "intensityHigh", highKnob);

    // ── Mix knob (always visible) ─────────────────────────────────────────────
    setupKnob (mixKnob, 68, 18);
    addAndMakeVisible (mixKnob);
    mixLabel.setText ("MIX", juce::dontSendNotification);
    mixLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (mixLabel);
    mixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processorRef.apvts, "mix", mixKnob);

    // ── Multiband toggle ──────────────────────────────────────────────────────
    multibandButton.setButtonText ("MULTIBAND");
    multibandButton.addListener (this);
    addAndMakeVisible (multibandButton);
    multibandAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processorRef.apvts, "multiband", multibandButton);

    // ── Presets & Advanced ────────────────────────────────────────────────────
    addAndMakeVisible (presetMenu);
    presetMenu.addItem ("Standard", 1);
    presetMenu.addItem ("EDM", 2);
    presetMenu.addItem ("Aggressive", 3);
    presetMenu.addSeparator();
    presetMenu.addItem ("Vocal Silk", 4);
    presetMenu.addItem ("Drum Punch", 5);
    presetMenu.addItem ("808 Warmth", 6);
    presetMenu.addItem ("Mix Color", 7);
    presetMenu.addSeparator();
    presetMenu.addItem ("Vocal Velvet", 8);
    presetMenu.addItem ("808 Ember", 9);
    presetMenu.setTextWhenNothingSelected ("Custom");
    presetMenu.setText("Custom",juce::dontSendNotification);
    presetMenu.setColour(juce::ComboBox::textColourId,juce::Colour(0xfff1f5f0));
    presetMenu.setTooltip ("Choose a saturation character");
    presetMenu.addListener (this);

    settingsButton.setTooltip("Display settings");
    addAndMakeVisible(settingsButton);
    settingsButton.onClick = [this] {
        juce::PopupMenu menu;
        menu.setLookAndFeel(&laf);
        menu.addSectionHeader("CRISPY DISPLAY");
        menu.addItem(1, "Animate apparition", true, animateWisp);
        auto safe = juce::Component::SafePointer<CrispAudioProcessorEditor>(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&settingsButton), [safe](int id) {
            if (safe != nullptr && id == 1) { safe->animateWisp = !safe->animateWisp; safe->repaint(); }
        });
    };
    advancedButton.setButtonText ("ADVANCED");
    advancedButton.addListener (this);
    addAndMakeVisible (advancedButton);

    analogToggle.setButtonText ("ANALOG MODE");
    addAndMakeVisible (analogToggle);
    analogAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processorRef.apvts, "analogMode", analogToggle);
    addAndMakeVisible(harmonicToggle);
    harmonicToggle.setTooltip("Alternative Analog harmonic contour with linked transient protection. Analog mode only.");
    harmonicAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts,"harmonicMode",harmonicToggle);
    addAndMakeVisible(refineToggle);
    refineToggle.setTooltip("Adaptive low-order harmonics and slow stereo-linked RMS compensation. Requires Analog, Harmonic and Warm. Manual Makeup remains active.");
    refineAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts,"refineMode",refineToggle);
    addAndMakeVisible(warmthToggle);
    warmthToggle.setTooltip("Fundamental-focused even harmonics and reduced intermodulation. Requires Analog and Harmonic.");
    warmthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processorRef.apvts,"warmthMode",warmthToggle);

    const std::array<std::pair<juce::Slider*, juce::Label*>, 5> advKnobs = {
        std::pair { &driveKnob,  &driveLabel  },
        std::pair { &threshKnob, &threshLabel },
        std::pair { &ratioKnob,  &ratioLabel  },
        std::pair { &kneeKnob,   &kneeLabel   },
        std::pair { &makeupKnob, &makeupLabel }
    };
    const std::array<const char*, 5> advNames { "DRIVE", "THRESH", "RATIO", "KNEE", "MAKEUP" };
    
    for (size_t i = 0; i < 5; ++i)
    {
        setupKnob (*advKnobs[i].first, 60, 18);
        addAndMakeVisible (*advKnobs[i].first);
        advKnobs[i].second->setText (advNames[i], juce::dontSendNotification);
        advKnobs[i].second->setJustificationType (juce::Justification::centred);
        addAndMakeVisible (*advKnobs[i].second);
    }

    driveAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, "drive",  driveKnob);
    threshAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, "threshold", threshKnob);
    ratioAttachment  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, "ratio",  ratioKnob);
    kneeAttachment   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, "knee",   kneeKnob);
    makeupAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processorRef.apvts, "makeup", makeupKnob);

    // Units are display-only; host parameter IDs and numeric ranges are unchanged.
    threshKnob.setTextValueSuffix(" dB"); kneeKnob.setTextValueSuffix(" dB");
    makeupKnob.setTextValueSuffix(" dB"); ratioKnob.setTextValueSuffix(":1");
    setSize (560, 366);
    setResizable (false, false);

    // Apply initial visibility based on current parameter state
    updateLayout();
    startTimerHz(24);
}

CrispAudioProcessorEditor::~CrispAudioProcessorEditor()
{
    stopTimer();
    juce::PopupMenu::dismissAllActiveMenus();
    multibandButton.removeListener (this);
    presetMenu.removeListener (this);
    advancedButton.removeListener (this);
    setLookAndFeel (nullptr);
}

// -----------------------------------------------------------------------------
void CrispAudioProcessorEditor::buttonClicked (juce::Button* b)
{
    if (b == &multibandButton)
    {
        updateLayout();
    }
    else if (b == &advancedButton)
    {
        updateLayout();
    }
}

// -----------------------------------------------------------------------------
void CrispAudioProcessorEditor::comboBoxChanged (juce::ComboBox* comboBoxThatHasChanged)
{
    if (comboBoxThatHasChanged == &presetMenu)
    {
        const int preset = presetMenu.getSelectedId();
        auto apply=[this](const char* id,float value){auto* param=processorRef.apvts.getParameter(id);param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(value));param->endChangeGesture();};
        if(preset>=1 && preset<=9)apply("refineMode",0.f);
        if(preset>=1 && preset<=3){
            apply("harmonicMode",0.f);
            apply("warmthMode",0.f);
            for(int i=0;i<6;++i)apply(legacyIds[i],legacyPresets[preset-1][i]);
        } else if(preset>=4 && preset<=9){
            for(int i=0;i<14;++i)apply(musicalIds[i],musicalPresets[preset-4][i]);
        }

    }
}

// -----------------------------------------------------------------------------
void CrispAudioProcessorEditor::updateLayout()
{
    const bool mb = multibandButton.getToggleState();
    shownMultiband = mb;
    const bool adv = advancedButton.getToggleState();

    // Single-band controls
    intensityKnob  .setVisible (!mb);
    intensityLabel .setVisible (!mb);

    // Multiband controls
    lowKnob .setVisible (mb);
    midKnob .setVisible (mb);
    highKnob.setVisible (mb);
    lowLabel .setVisible (mb);
    midLabel .setVisible (mb);
    highLabel.setVisible (mb);

    // Advanced controls
    driveKnob.setVisible (adv);
    threshKnob.setVisible (adv);
    ratioKnob.setVisible (adv);
    kneeKnob.setVisible (adv);
    makeupKnob.setVisible (adv);
    driveLabel.setVisible (adv);
    threshLabel.setVisible (adv);
    ratioLabel.setVisible (adv);
    kneeLabel.setVisible (adv);
    makeupLabel.setVisible (adv);
    analogToggle.setVisible (adv);
    harmonicToggle.setVisible(adv);
    harmonicToggle.setEnabled(analogToggle.getToggleState());
    refineToggle.setVisible(adv);
    refineToggle.setEnabled(analogToggle.getToggleState() && harmonicToggle.getToggleState() && warmthToggle.getToggleState());
    warmthToggle.setVisible(adv);
    warmthToggle.setEnabled(analogToggle.getToggleState() && harmonicToggle.getToggleState());

    int targetHeight = adv ? 510 : 366;
    if (getHeight() != targetHeight)
        setSize (getWidth(), targetHeight);

    resized();
}

// -----------------------------------------------------------------------------
void CrispAudioProcessorEditor::timerCallback()
{
    if(shownMultiband!=multibandButton.getToggleState()) updateLayout();
    const bool analog=processorRef.apvts.getRawParameterValue("analogMode")->load()>.5f;
    harmonicToggle.setEnabled(analog);
    warmthToggle.setEnabled(analog && processorRef.apvts.getRawParameterValue("harmonicMode")->load()>.5f);
    refineToggle.setEnabled(analog && processorRef.apvts.getRawParameterValue("harmonicMode")->load()>.5f && processorRef.apvts.getRawParameterValue("warmthMode")->load()>.5f);
    if(analog!=shownAnalog){shownAnalog=analog;repaint(174,330,212,34);}
    float next=juce::jmax(processorRef.consumeOutputPeak(),meter*.86f);
    if(next<.001f)next=0.f;
    const bool changed = std::abs(next-meter) > .0001f;
    if (changed) { meter = next; repaint(0, 48, 560, 18); }
    const bool visible = isVisible() && (getParentComponent() == nullptr || isShowing());
    if (animateWisp && visible)
        wispPhase = std::fmod(wispPhase + .018f + .012f * juce::jlimit(0.f, 1.f, meter), juce::MathConstants<float>::twoPi);
    if (visible && (animateWisp || changed)) repaint(0, 65, 560, 268);
    int match=0;
    auto equals=[this](const char* id,float v){return std::abs(processorRef.apvts.getRawParameterValue(id)->load()-v)<.051f;};
    if(equals("refineMode",0.f)&&equals("harmonicMode",0.f)&&equals("warmthMode",0.f))for(int p=0;p<3;++p){bool same=true;for(int i=0;i<6;++i)same &= equals(legacyIds[i],legacyPresets[p][i]);if(same)match=p+1;}
    if(equals("refineMode",0.f))for(int p=0;p<6;++p){bool same=true;for(int i=0;i<14;++i)same &= equals(musicalIds[i],musicalPresets[p][i]);if(same)match=p+4;}
    if(presetMenu.getSelectedId()!=match) { if(match==0) presetMenu.setText("Custom",juce::dontSendNotification); else presetMenu.setSelectedId(match,juce::dontSendNotification); }
}

// One continuous, cached galaxy canvas for both compact and advanced layouts.
// Keep the centre bright and let the stars fade underneath the actual controls.
static juce::Image makeIntegratedGalaxy()
{
    constexpr int width=560, height=510;
    const auto base=juce::Colour(0xff091008);
    juce::Image im(juce::Image::RGB,width,height,true);
    juce::Graphics g(im);g.fillAll(base);
    const auto galaxy=crispy::cosmic::galaxy();
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(galaxy,0,0,width,height,0,0,galaxy.getWidth(),galaxy.getHeight());
    juce::ColourGradient veil(base.withAlpha(.96f),0.f,0.f,base.withAlpha(.88f),0.f,510.f,false);
    veil.addColour(.13,base.withAlpha(.42f));veil.addColour(.25,base.withAlpha(.08f));
    veil.addColour(.48,base.withAlpha(.025f));veil.addColour(.66,base.withAlpha(.26f));
    veil.addColour(.80,base.withAlpha(.73f));g.setGradientFill(veil);g.fillAll();
    // Instrument controls read against deep space, while the apparition has its own source of light.
    juce::ColourGradient vignette(base.withAlpha(.37f),0.f,220.f,base.withAlpha(.37f),560.f,220.f,false);
    vignette.addColour(.26,base.withAlpha(.09f));vignette.addColour(.5,base.withAlpha(0.f));vignette.addColour(.74,base.withAlpha(.09f));g.setGradientFill(vignette);g.fillAll();
    return im;
}

void CrispAudioProcessorEditor::paint(juce::Graphics& g)
{
    if(!artwork.isValid()){static const auto sharedGalaxy=makeIntegratedGalaxy();artwork=sharedGalaxy;}
    auto palette=skellcore::ui::skullPalette(skellcore::ui::SkullSkin::Ossuary);
    palette.background=juce::Colour(0xff091008);palette.line=juce::Colour(0xff343d34);palette.boneFaint=juce::Colour(0xff465248);
    const auto muted=juce::Colour(0xffb9c4b7), bone=juce::Colour(0xfff1f5f0), accent=juce::Colour(0xffa3ff39);
    auto text=[&](const juce::String& t,juce::Rectangle<int> r,float size,juce::Colour c,juce::Justification j=juce::Justification::centredLeft,bool bold=false){g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));g.setColour(c);g.drawText(t,r,j,true);};
    auto panel=[&](juce::Rectangle<float> r,juce::Colour top,juce::Colour bottom){g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));g.fillRoundedRectangle(r,4.f);g.setColour(juce::Colour(0xff425047));g.drawRoundedRectangle(r.reduced(.5f),4.f,.85f);g.setColour(bone.withAlpha(.065f));g.drawHorizontalLine(juce::roundToInt(r.getY()+1.f),r.getX()+5.f,r.getRight()-5.f);};
    g.fillAll(palette.background);
    g.drawImageAt(artwork,0,0);
    // Studio-like low-glare toolbar, independent from the animated scene.
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff192722),0.f,0.f,juce::Colour(0xff070d0b),0.f,48.f,false));g.fillRoundedRectangle(3.f,-5.f,554.f,53.f,6.f);
    g.setColour(juce::Colour(0xff343d34));g.drawHorizontalLine(47,14.f,546.f);g.setColour(bone.withAlpha(.075f));g.drawRoundedRectangle(3.5f,-4.5f,553.f,52.f,6.f,.65f);g.setColour(bone.withAlpha(.045f));g.drawHorizontalLine(1,14.f,546.f);
    juce::ColourGradient headerGlow(accent.withAlpha(.30f),15.f,47.f,accent.withAlpha(0.f),247.f,47.f,false);g.setGradientFill(headerGlow);g.fillRect(15.f,47.f,232.f,1.f);
    // Crispy's celestial skull sigil: angular ivory, carved sockets, tilted orbit.
    {juce::Graphics::ScopedSaveState saved(g);g.addTransform(juce::AffineTransform::translation(27.f,25.f));
      juce::Path orbit;orbit.addEllipse(-17.f,-6.f,34.f,12.f);orbit.applyTransform(juce::AffineTransform::rotation(-.58f));g.setColour(accent.withAlpha(.60f));g.strokePath(orbit,juce::PathStrokeType(.85f));
      juce::Path skull;skull.startNewSubPath(0,-13);skull.cubicTo(-7,-13,-11,-9,-11,-3);skull.quadraticTo(-11,3,-6,5);skull.lineTo(-5,10);skull.lineTo(0,12);skull.lineTo(5,10);skull.lineTo(6,5);skull.quadraticTo(11,3,11,-3);skull.cubicTo(11,-9,7,-13,0,-13);skull.closeSubPath();
      g.setColour(juce::Colour(0xff020704).withAlpha(.8f));g.fillPath(skull,juce::AffineTransform::translation(0.f,1.35f));
      juce::ColourGradient ivory(juce::Colour(0xfff8fcf0),-6,-10,juce::Colour(0xff607965),9,12,false);ivory.addColour(.49f,juce::Colour(0xffc8d5bf));g.setGradientFill(ivory);g.fillPath(skull);
      g.setColour(bone.withAlpha(.25f));g.strokePath(skull,juce::PathStrokeType(.45f));
      g.setColour(palette.background);for(float side:{-1.f,1.f}){juce::Path eye;eye.startNewSubPath(side*1.5f,-2);eye.quadraticTo(side*7.7f,-6,side*8.f,-1.f);eye.quadraticTo(side*7.3f,4.f,side*3.f,2.4f);eye.closeSubPath();g.fillPath(eye);g.setColour(juce::Colour(0xff536b58));g.strokePath(eye,juce::PathStrokeType(.52f));g.setColour(palette.background);}juce::Path nose;nose.addTriangle(0.f,1.5f,-1.8f,5.2f,1.8f,5.2f);g.fillPath(nose);g.drawHorizontalLine(7,-4.7f,4.7f);for(int i=-1;i<=1;++i)g.drawLine(float(i)*2.5f,7,float(i)*2.5f,10,.8f);
      // A small orbital jewel and restrained rim light, not another bulky badge.
      g.setColour(accent.withAlpha(.20f));g.fillEllipse(9.6f,-13.4f,5.3f,5.3f);
      g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff2ffd1),11.f,-12.f,juce::Colour(0xff438b27),14.f,-9.f,false));g.fillEllipse(11.f,-12.f,2.7f,2.7f);
      g.setColour(juce::Colours::white.withAlpha(.31f));g.drawLine(-6.f,-10.f,-3.f,-11.7f,.6f);}

    const auto titleFont=juce::Font(juce::FontOptions(22.f,juce::Font::bold)).withExtraKerningFactor(.045f);
    juce::GlyphArrangement glyphs;glyphs.addLineOfText(titleFont,"SKELLCRISPY",50.f,31.f);
    g.setColour(bone);for(int i=0;i<5;++i)glyphs.getGlyph(i).draw(g);
    g.setColour(accent);for(int i=5;i<glyphs.getNumGlyphs();++i)glyphs.getGlyph(i).draw(g);
    text("HARMONIC SATURATION",{51,34,225,12},9.5f,muted);g.setColour(bone.withAlpha(.10f));g.drawVerticalLine(267,10,38);
    text("PRESET",{280,12,49,25},9.5f,muted.withAlpha(.78f),juce::Justification::centredRight,true);
    const float level=juce::jlimit(0.f,1.f,meter);
    constexpr int n=48;const float slot=532.f/float(n);const int lit=juce::jlimit(0,n,juce::roundToInt(level*float(n)));
    for(int i=0;i<n;++i){const bool on=i<lit;const float h=on?3.4f:2.f;g.setColour(on?accent.interpolatedWith(juce::Colour(0xffd3ff83),float(i)/float(n)).withAlpha(.55f+.45f*float(i)/float(n)):palette.boneFaint.withAlpha(.9f));g.fillRoundedRectangle(14.f+slot*float(i),57.f-h*.5f,slot-2.2f,h,1.f);}
    // No artwork frame or interior card: the figure inhabits the same space
    // as the knobs. The cached field stays still while the apparition moves.
    {juce::Graphics::ScopedSaveState saved(g);g.reduceClipRegion(0,65,560,268);
        for(int orbit=0;orbit<4;++orbit){juce::Path trail;
            for(int j=0;j<=72;++j){const float t=float(j)/72.f;
                const float x=18.f+524.f*t;
                const float envelope=std::sin(juce::MathConstants<float>::pi*t);
                const float y=206.f+envelope*(36.f*std::sin(t*6.3f+wispPhase+float(orbit)*.77f)+float(orbit-1)*7.f);
                if(j==0)trail.startNewSubPath(x,y);else trail.lineTo(x,y);}
            juce::ColourGradient haze(accent.withAlpha(0.f),18.f,206.f,accent.withAlpha(0.f),542.f,206.f,false);
            haze.addColour(.45,accent.withAlpha(.014f+.012f*level));haze.addColour(.55,accent.withAlpha(.014f+.012f*level));
            g.setGradientFill(haze);g.strokePath(trail,juce::PathStrokeType(9.f));
            const auto mist=juce::Colour(0xff9dc6b5);
            juce::ColourGradient thread(mist.withAlpha(0.f),18.f,206.f,mist.withAlpha(0.f),542.f,206.f,false);
            thread.addColour(.47,mist.withAlpha(.045f+.018f*level));thread.addColour(.53,mist.withAlpha(.045f+.018f*level));
            g.setGradientFill(thread);g.strokePath(trail,juce::PathStrokeType(.8f));}
        // Three depths of star particles; slow angular drift never changes control hit targets.
        for(int i=0;i<34;++i){const float z=.22f+.78f*crispy::cosmic::hash(i,41), x0=crispy::cosmic::hash(i,9)*560.f,y0=crispy::cosmic::hash(i,17)*266.f+66.f;
            const float x=x0+std::sin(wispPhase+float(i)*.77f)*z*7.f,y=y0+std::cos(wispPhase+float(i)*.41f)*z*4.f;
            const float alpha=(.12f+.18f*z)*(.78f+.22f*std::sin(wispPhase+float(i)));
            const float d=.65f+z*.95f;g.setColour(bone.withAlpha(alpha));g.fillEllipse(x,y,d,d);}
        crispy::drawSkeleton(g,{159,65,242,264},wispPhase,level,skeletonPose);
    }
    text(shownMultiband?"LOW / MID":"SATURATION",{20,91,142,18},10,accent.withAlpha(.82f),juce::Justification::centred,true);
    text(shownMultiband?"HIGH / MIX":"OUTPUT MIX",{398,91,142,18},10,crispy::cosmic::roleColour(1).withAlpha(.90f),juce::Justification::centred,true);
    g.setColour(muted.withAlpha(.20f));g.drawHorizontalLine(110,68,114);g.drawHorizontalLine(110,446,492);
    if(shownMultiband){g.setColour(palette.boneFaint.withAlpha(.28f));g.drawHorizontalLine(218,24,156);g.drawHorizontalLine(218,404,536);}
    // A continuous smoked-glass edge; controls sit in the same rail without separate boxes.
    juce::ColourGradient glass(juce::Colour(0xff101d17).withAlpha(.95f),0,329,juce::Colour(0xff070d0a),0,366,false);
    glass.addColour(.28f,juce::Colour(0xff1b2a22).withAlpha(.94f));g.setGradientFill(glass);g.fillRoundedRectangle(5.f,329.f,550.f,35.f,6.f);g.setColour(bone.withAlpha(.14f));g.drawRoundedRectangle(5.5f,329.5f,549.f,34.f,6.f,.75f);
    juce::ColourGradient railEdge(accent.withAlpha(0.f),14,330,accent.withAlpha(0.f),546,330,false);railEdge.addColour(.5f,juce::Colour(0xff94c8a6).withAlpha(.55f));g.setGradientFill(railEdge);g.fillRect(14.f,329.f,532.f,1.f);
    g.setColour(bone.withAlpha(.09f));g.drawHorizontalLine(365,14,546);
    // Delicate specular lip, to make the rail a physical part of the scene.
    g.setGradientFill(juce::ColourGradient(juce::Colours::white.withAlpha(.025f),0,332,juce::Colours::transparentWhite,0,340,false));g.fillRoundedRectangle(6.f,330.f,548.f,12.f,5.f);
    g.setColour(juce::Colour(0xff819a8c).withAlpha(.15f));g.drawVerticalLine(173,338,357);g.drawVerticalLine(387,338,357);g.drawVerticalLine(501,338,357);
    const bool analog=processorRef.apvts.getRawParameterValue("analogMode")->load()>.5f;
    const auto status=analog?juce::Colour(0xffa3ff39):juce::Colour(0xffa7d6d4);
    if(shownMultiband)text("200 Hz   /   4 kHz",{174,335,212,25},10,muted,juce::Justification::centred,true);
    else {
        auto label=juce::String(analog?"ANALOG":"DIGITAL");
        g.setColour(status.withAlpha(.14f));g.fillEllipse(246.f,343.5f,8.f,8.f);
        g.setColour(status);g.fillEllipse(248.f,345.5f,4.f,4.f);
        text(label,{259,336,66,23},10,status,juce::Justification::centredLeft,true);
    }
    text("v"+juce::String(JucePlugin_VersionString),{505,336,41,22},8.8f,muted.withAlpha(.70f),juce::Justification::centredRight);
    if(advancedButton.getToggleState()){panel({14,370,532,126},juce::Colour(0xff14231e).withAlpha(.57f),juce::Colour(0xff0a1310).withAlpha(.76f));text("DYNAMICS",{26,375,79,23},11,bone,juce::Justification::centredLeft,true);g.setColour(juce::Colour(0xff343d34));g.drawHorizontalLine(401,26,534);}
}
void CrispAudioProcessorEditor::resized()
{
    auto role=[](juce::Slider& knob,juce::Label& label,int type){
        knob.getProperties().set("cosmicPlanet",type);
        const auto c=crispy::cosmic::roleColour(type);
        knob.setColour(juce::Slider::textBoxTextColourId,c);
        label.setColour(juce::Label::textColourId,c.withMultipliedSaturation(.78f));
    };
    role(intensityKnob,intensityLabel,0);role(mixKnob,mixLabel,1);
    role(lowKnob,lowLabel,2);role(midKnob,midLabel,0);role(highKnob,highLabel,3);
    role(driveKnob,driveLabel,2);role(threshKnob,threshLabel,4);role(ratioKnob,ratioLabel,3);role(kneeKnob,kneeLabel,4);role(makeupKnob,makeupLabel,1);
    presetMenu.setBounds(336,11,158,28);settingsButton.setBounds(506,8,39,34);multibandButton.setBounds(391,335,107,25);advancedButton.setBounds(14,335,150,25);
    auto place=[](juce::Slider& s,juce::Label& l,int x,int y,int w,int h){s.setBounds(x,y,w,h);l.setBounds(x,y+h,w,16);};
    if(multibandButton.getToggleState()){place(lowKnob,lowLabel,34,116,112,83);place(midKnob,midLabel,34,222,112,83);place(highKnob,highLabel,414,116,112,83);place(mixKnob,mixLabel,414,222,112,83);}
    else{place(intensityKnob,intensityLabel,10,123,162,160);place(mixKnob,mixLabel,388,123,162,160);}
    if(advancedButton.getToggleState()){refineToggle.setBounds(110,375,88,23);warmthToggle.setBounds(202,375,82,23);harmonicToggle.setBounds(288,375,99,23);analogToggle.setBounds(391,375,143,23);juce::Slider* knobs[]={&driveKnob,&threshKnob,&ratioKnob,&kneeKnob,&makeupKnob};juce::Label* labels[]={&driveLabel,&threshLabel,&ratioLabel,&kneeLabel,&makeupLabel};for(int i=0;i<5;++i)place(*knobs[i],*labels[i],25+i*104,403,98,75);}
}
