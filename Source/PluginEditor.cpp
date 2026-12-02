#include "PluginEditor.h"
#include "SkellCore/SkellHardwareUI.h"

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
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff202325));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff45484a));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffe1e6f2));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (kArcActive));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff202325));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe1e6f2));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff214032));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xffd6ffff));
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                          int x, int y, int width, int height,
                                          float sliderPos,
                                          float rotaryStartAngle,
                                          float rotaryEndAngle,
                                          juce::Slider& slider)
{
    const auto size=float(juce::jmin(width,height))*(height<90?1.0f:.96f);
    if(size<=0) return;
    juce::Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::scale(size/100.f).translated(float(x)+(float(width)-size)*.5f,float(y)+(float(height)-size)*.5f));
    skellcore::ui::drawHardwareKnob(g,{0,0,100,100},sliderPos,rotaryStartAngle,rotaryEndAngle,
        juce::Colour(kArcActive).withMultipliedBrightness(slider.isMouseOverOrDragging()?1.10f:1.f),juce::Colour(0xff36383b),juce::Colour(0xff3c4245),juce::Colour(0xffe0e7e5));
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    g.setColour (label.findColour(juce::Label::textColourId));
    g.setFont (getLabelFont (label));
    g.drawText (label.getText(), label.getLocalBounds(),
                label.getJustificationType(), true);
}

juce::Font CrispLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), 12.f, juce::Font::plain));
}
juce::Font CrispLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (12.5f));
}

// -----------------------------------------------------------------------------
void CrispLookAndFeel::drawToggleButton (juce::Graphics& g,
                                          juce::ToggleButton& button,
                                          bool highlighted,
                                          bool /*down*/)
{
    auto bounds  = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn    = button.getToggleState();

    const auto edge = isOn ? juce::Colour(0xff528a6a) : juce::Colour(0xff393d3f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(highlighted ? 0xff363b3e : 0xff292d2f), 0, bounds.getY(), juce::Colour(0xff111415), 0, bounds.getBottom(), false));
    g.fillRoundedRectangle(bounds, 4.f);
    g.setColour(edge); g.drawRoundedRectangle(bounds.reduced(.5f), 4.f, 1.f);
    auto lamp=bounds.removeFromLeft(19.f).withSizeKeepingCentre(6.f,6.f);
    g.setColour(juce::Colour(0xff080b0c));g.fillEllipse(lamp.expanded(1.f));
    g.setColour(isOn ? juce::Colour(kArcActive) : juce::Colour(0xff4e5456));g.fillEllipse(lamp);
    g.setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)));
    g.setColour(isOn ? juce::Colour(0xffc7f4d5) : juce::Colour(0xffc5c9c9));
    g.drawText(button.getButtonText(),bounds.toNearestInt().reduced(2,0),juce::Justification::centredLeft,false);
}

// =============================================================================
//  CrispAudioProcessorEditor
// =============================================================================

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
    presetMenu.setTextWhenNothingSelected ("Custom");
    presetMenu.setText("Custom",juce::dontSendNotification);
    presetMenu.setColour(juce::ComboBox::textColourId,juce::Colour(0xffe1e6f2));
    presetMenu.setTooltip ("Choose a saturation character");
    presetMenu.addListener (this);

    settingsButton.setTooltip("Display settings");
    addAndMakeVisible(settingsButton);
    settingsButton.onClick = [this] {
        juce::PopupMenu menu;
        menu.setLookAndFeel(&laf);
        menu.addSectionHeader("CRISPY DISPLAY");
        menu.addItem(1, "Animate wisp", true, animateWisp);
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
        const float settings[3][6]={{2.5f,-24.f,2.5f,12.f,4.f,1.f},{4.f,-18.f,4.f,6.f,5.f,0.f},{7.f,-24.f,10.f,0.f,7.f,0.f}};
        const char* ids[]={"drive","threshold","ratio","knee","makeup","analogMode"};
        if(preset>=1 && preset<=3)
            for(int i=0;i<6;++i){auto* param=processorRef.apvts.getParameter(ids[i]);param->beginChangeGesture();param->setValueNotifyingHost(param->convertTo0to1(settings[preset-1][i]));param->endChangeGesture();}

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

    int targetHeight = adv ? 510 : 366;
    if (getHeight() != targetHeight)
        setSize (getWidth(), targetHeight);

    resized();
}

// -----------------------------------------------------------------------------
void CrispAudioProcessorEditor::timerCallback()
{
    if(shownMultiband!=multibandButton.getToggleState()) updateLayout();
    float next=juce::jmax(processorRef.getOutputPeak(),meter*.70f);
    if(next<.001f)next=0.f;
    const bool changed = std::abs(next-meter) > .0001f;
    if (changed) { meter = next; repaint(14, 48, 532, 37); }
    const bool visible = isVisible() && (getParentComponent() == nullptr || isShowing());
    if (animateWisp && visible)
        wispPhase = std::fmod(wispPhase + .038f + .024f * juce::jlimit(0.f, 1.f, meter), juce::MathConstants<float>::twoPi);
    if (visible && (animateWisp || changed)) repaint(173, 92, 214, 231);
    const float settings[3][6]={{2.5f,-24.f,2.5f,12.f,4.f,1.f},{4.f,-18.f,4.f,6.f,5.f,0.f},{7.f,-24.f,10.f,0.f,7.f,0.f}};
    const char* ids[]={"drive","threshold","ratio","knee","makeup","analogMode"};
    int match=0;
    for(int p=0;p<3;++p){bool same=true;for(int i=0;i<6;++i) same &= std::abs(processorRef.apvts.getRawParameterValue(ids[i])->load()-settings[p][i])<.051f;if(same)match=p+1;}
    if(presetMenu.getSelectedId()!=match) { if(match==0) presetMenu.setText("Custom",juce::dontSendNotification); else presetMenu.setSelectedId(match,juce::dontSendNotification); }
}

// Native spectral ribbons; only the static star field is cached.
static juce::Image makeWispBackdrop()
{
    juce::Image im(juce::Image::RGB, 428, 462, true);
    juce::Graphics g(im); g.fillAll(juce::Colour(0xff080f0e));
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff163a32),214,220,juce::Colour(0xff080f0e),214,451,true));g.fillAll();
    juce::Random rng(74823);
    for(int i=0;i<160;++i){float x=rng.nextFloat()*428.f,y=rng.nextFloat()*462.f,r=.55f+rng.nextFloat()*1.45f;g.setColour(juce::Colour(0xffa2e9ce).withAlpha(.08f+rng.nextFloat()*.28f));g.fillEllipse(x,y,r,r);}
    return im;
}
static void drawWisp(juce::Graphics& g,juce::Rectangle<float> area,float phase,float energy)
{
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(area.toNearestInt());
    g.addTransform(juce::AffineTransform::scale(area.getWidth()/214.f,area.getHeight()/231.f).translated(area.getX(),area.getY()));
    energy=juce::jlimit(0.f,1.f,energy);const float pulse=.68f+.32f*energy;
    for(int layer=0;layer<22;++layer){
        float z=float(layer)/21.f,offset=(z-.5f)*2.f;
        auto point=[&](float t,float side){
            float taper=std::pow(juce::jmax(0.f,std::sin(juce::MathConstants<float>::pi*t)),.58f);
            float twist=t*(6.f+z*3.4f)+phase+z*3.2f;
            float x=107.f+std::sin(t*5.8f-1.4f+.27f*std::sin(phase))*24.f*taper+offset*52.f*taper*std::cos(twist)+12.f*std::sin(t*9.f+phase+z*5.f)*taper+offset*17.f*(1.f-t);
            float y=211.f-t*(177.f+z*24.f)+12.f*std::sin(twist)*offset*taper;
            float width=(3.8f+13.f*(1.f-z))*taper*(.85f+.26f*energy);
            return juce::Point<float>(x+side*width,y);
        };
        juce::Path ribbon,strand;
        for(int i=0;i<=42;++i){float t=float(i)/42.f;auto p=point(t,-1.f),q=point(t,0.f);if(i==0){ribbon.startNewSubPath(p);strand.startNewSubPath(q);}else{ribbon.lineTo(p);strand.lineTo(q);}}
        for(int i=42;i>=0;--i)ribbon.lineTo(point(float(i)/42.f,1.f));ribbon.closeSubPath();
        auto tint=juce::Colour(0xff5cdbb4).interpolatedWith(juce::Colour(0xff75efd0),z);
        juce::ColourGradient body(tint.withAlpha(.065f*pulse),107,62,tint.withAlpha(0.f),107,219,false);body.addColour(.48,tint.withAlpha(.10f*pulse));g.setGradientFill(body);g.fillPath(ribbon);
        g.setColour(tint.withAlpha(.022f*pulse));g.strokePath(strand,juce::PathStrokeType(17.f));
        g.setColour(tint.withAlpha(.09f*pulse));g.strokePath(strand,juce::PathStrokeType(1.2f));
        if(layer%4==0){g.setColour(juce::Colour(0xffd2ffeb).withAlpha(.19f*pulse));g.strokePath(strand,juce::PathStrokeType(.52f));}
    }
    for(int i=0;i<17;++i){float t=std::fmod(float(i)/17.f+phase*.15915494f,1.f),a=float(i)*2.39996f+phase;float x=107.f+std::sin(a)*64.f*std::sin(t*juce::MathConstants<float>::pi),y=217.f-t*204.f;g.setColour(juce::Colour(0xff9cf7cd).withAlpha(.26f*std::sin(t*juce::MathConstants<float>::pi)*pulse));g.fillEllipse(x,y,1.1f,1.1f);}
}
void CrispAudioProcessorEditor::paint(juce::Graphics& g)
{
    if(!artwork.isValid())artwork=makeWispBackdrop();
    const juce::Colour muted(0xff9ba8a1),bone(0xffe5eae5),accent(CrispLookAndFeel::kArcActive);
    auto text=[&](const juce::String& t,juce::Rectangle<int> r,float size,juce::Colour c,juce::Justification j=juce::Justification::centredLeft,bool bold=false){g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(),size,bold?juce::Font::bold:juce::Font::plain)));g.setColour(c);g.drawText(t,r,j,true);};
    auto panel=[&](juce::Rectangle<float> r,juce::Colour top,juce::Colour bottom){g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));g.fillRoundedRectangle(r,7.f);g.setColour(juce::Colour(0xff414b46));g.drawRoundedRectangle(r.reduced(.5f),7.f,.85f);g.setColour(juce::Colours::white.withAlpha(.055f));g.drawHorizontalLine(juce::roundToInt(r.getY()+2),r.getX()+8,r.getRight()-8);};
    g.fillAll(juce::Colour(0xff101412));panel(getLocalBounds().toFloat().reduced(1),juce::Colour(0xff242826),juce::Colour(0xff121513));
    text("SKELL",{18,9,84,33},26,bone,juce::Justification::centredLeft,true);text("CRISPY",{105,9,125,33},26,accent,juce::Justification::centredLeft,true);
    text("HARMONIC SATURATION",{20,37,221,12},9,muted);
    text("AUDIO FEEDBACK",{20,52,132,16},10,bone,juce::Justification::centredLeft,true);
    const float level=juce::jlimit(0.f,1.f,(juce::Decibels::gainToDecibels(meter,-60.f)+60.f)/60.f);
    for(int i=0;i<38;++i){bool lit=float(i+1)/38.f<=level;g.setColour(lit?(i>34?juce::Colour(0xffefb27c):accent):juce::Colour(0xff34443b));g.fillRoundedRectangle(155.f+float(i)*8.6f,lit?57.f:58.f,6.2f,lit?6.f:4.f,1.f);}
    text(meter<=.001f?juce::String("-inf"):juce::String(juce::Decibels::gainToDecibels(meter,-60.f),1)+" dB",{484,52,56,16},10,meter>1.f?juce::Colour(0xffffac83):muted,juce::Justification::centredRight);
    g.setColour(juce::Colour(0xff404943));g.drawHorizontalLine(77,15,545);
    panel({14,86,532,242},juce::Colour(0xff1c211e),juce::Colour(0xff121614));panel({169,89,222,236},juce::Colour(0xff080f0e),juce::Colour(0xff0b1411));
    {juce::Graphics::ScopedSaveState save(g);juce::Path clip;clip.addRoundedRectangle(173,92,214,231,5);g.reduceClipRegion(clip);g.setOpacity(1.f);g.drawImage(artwork,173,92,214,231,0,0,428,462);drawWisp(g,{173,92,214,231},wispPhase,level);}
    text(shownMultiband?"LOW / MID":"SATURATION",{20,93,142,18},10,muted,juce::Justification::centred,true);text(shownMultiband?"HIGH / MIX":"OUTPUT MIX",{398,93,142,18},10,muted,juce::Justification::centred,true);
    if(shownMultiband){g.setColour(juce::Colour(0xff313b35));g.drawHorizontalLine(218,24,156);g.drawHorizontalLine(218,404,536);}
    panel({14,336,532,23},juce::Colour(0xff252e29),juce::Colour(0xff171e19));text(shownMultiband?"200 Hz / 4 kHz":"BASS PRESERVE",{141,337,190,20},10,muted,juce::Justification::centred);text("v1.2.0",{492,337,45,20},10,muted,juce::Justification::centredRight);
    if(advancedButton.getToggleState()){panel({14,370,532,126},juce::Colour(0xff202522),juce::Colour(0xff141816));text("CHARACTER / DYNAMICS",{26,375,240,23},11,bone,juce::Justification::centredLeft,true);g.setColour(juce::Colour(0xff39463e));g.drawHorizontalLine(401,26,534);}
}
void CrispAudioProcessorEditor::resized()
{
    presetMenu.setBounds(336,13,158,28);settingsButton.setBounds(503,10,41,34);multibandButton.setBounds(344,338,135,19);advancedButton.setBounds(19,338,112,19);
    auto place=[](juce::Slider& s,juce::Label& l,int x,int y,int w,int h){s.setBounds(x,y,w,h);l.setBounds(x,y+h,w,16);};
    if(multibandButton.getToggleState()){place(lowKnob,lowLabel,34,116,112,83);place(midKnob,midLabel,34,222,112,83);place(highKnob,highLabel,414,116,112,83);place(mixKnob,mixLabel,414,222,112,83);}
    else{place(intensityKnob,intensityLabel,20,139,142,143);place(mixKnob,mixLabel,398,139,142,143);}
    if(advancedButton.getToggleState()){analogToggle.setBounds(391,375,143,23);juce::Slider* knobs[]={&driveKnob,&threshKnob,&ratioKnob,&kneeKnob,&makeupKnob};juce::Label* labels[]={&driveLabel,&threshLabel,&ratioLabel,&kneeLabel,&makeupLabel};for(int i=0;i<5;++i)place(*knobs[i],*labels[i],25+i*104,403,98,75);}
}
