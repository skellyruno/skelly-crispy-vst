#include "PluginEditor.h"
#include "SkellCore/SkellHardwareUI.h"
#include "../SkellCore/include/SkellCore/SkullTheme.h"
#include "SpectralSkeleton.h"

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
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1b1915));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2f2b23));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffe9e1cc));
    setColour (juce::ComboBox::arrowColourId, juce::Colour (kArcActive));
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1b1915));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffe9e1cc));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff3a4a22));
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colour (0xffe9e1cc));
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
                                          bool /*down*/)
{
    auto bounds  = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool isOn    = button.getToggleState();

    const auto edge = isOn ? juce::Colour(0xffb6f56a) : juce::Colour(0xff2f2b23);
    g.setGradientFill(juce::ColourGradient(juce::Colour(highlighted ? 0xff26231c : 0xff1b1915), 0, bounds.getY(), juce::Colour(0xff131210), 0, bounds.getBottom(), false));
    g.fillRoundedRectangle(bounds, 4.f);
    g.setColour(edge); g.drawRoundedRectangle(bounds.reduced(.5f), 4.f, 1.f);
    auto lamp=bounds.removeFromLeft(19.f).withSizeKeepingCentre(6.f,6.f);
    g.setColour(juce::Colour(0xff080b0c));g.fillEllipse(lamp.expanded(1.f));
    g.setColour(isOn ? juce::Colour(kArcActive) : juce::Colour(0xff4e5456));g.fillEllipse(lamp);
    g.setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)));
    g.setColour(isOn ? juce::Colour(0xffb6f56a) : juce::Colour(0xffe9e1cc));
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
    presetMenu.setColour(juce::ComboBox::textColourId,juce::Colour(0xffe9e1cc));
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
    float next=juce::jmax(processorRef.consumeOutputPeak(),meter*.86f);
    if(next<.001f)next=0.f;
    const bool changed = std::abs(next-meter) > .0001f;
    if (changed) { meter = next; repaint(0, 48, 560, 18); }
    const bool visible = isVisible() && (getParentComponent() == nullptr || isShowing());
    if (animateWisp && visible)
        wispPhase = std::fmod(wispPhase + .018f + .012f * juce::jlimit(0.f, 1.f, meter), juce::MathConstants<float>::twoPi);
    if (visible && (animateWisp || changed)) repaint(0, 65, 560, 268);
    const float settings[3][6]={{2.5f,-24.f,2.5f,12.f,4.f,1.f},{4.f,-18.f,4.f,6.f,5.f,0.f},{7.f,-24.f,10.f,0.f,7.f,0.f}};
    const char* ids[]={"drive","threshold","ratio","knee","makeup","analogMode"};
    int match=0;
    for(int p=0;p<3;++p){bool same=true;for(int i=0;i<6;++i) same &= std::abs(processorRef.apvts.getRawParameterValue(ids[i])->load()-settings[p][i])<.051f;if(same)match=p+1;}
    if(presetMenu.getSelectedId()!=match) { if(match==0) presetMenu.setText("Custom",juce::dontSendNotification); else presetMenu.setSelectedId(match,juce::dontSendNotification); }
}

// One continuous, cached galaxy canvas for both compact and advanced layouts.
// Keep the centre bright and let the stars fade underneath the actual controls.
static juce::Image makeIntegratedGalaxy()
{
    constexpr int width=560, height=510;
    const auto base=skellcore::ui::skullPalette(skellcore::ui::SkullSkin::Ossuary).background;
    juce::Image im(juce::Image::RGB,width,height,true);
    juce::Graphics g(im);g.fillAll(base);
    const auto galaxy=crispy::makeGalaxy();
    g.drawImage(galaxy,0,-166,width,628,0,0,galaxy.getWidth(),galaxy.getHeight());
    juce::ColourGradient veil(base.withAlpha(.96f),0.f,0.f,base.withAlpha(.91f),0.f,510.f,false);
    veil.addColour(.13,base.withAlpha(.58f));veil.addColour(.24,base.withAlpha(.13f));
    veil.addColour(.47,base.withAlpha(.09f));veil.addColour(.66,base.withAlpha(.42f));
    veil.addColour(.81,base.withAlpha(.71f));g.setGradientFill(veil);g.fillAll();
    juce::ColourGradient sides(base.withAlpha(.28f),0.f,0.f,base.withAlpha(.28f),560.f,0.f,false);
    sides.addColour(.32,base.withAlpha(0.f));sides.addColour(.68,base.withAlpha(0.f));
    g.setGradientFill(sides);g.fillAll();
    juce::Random stars(93871);
    for(int i=0;i<156;++i){const float x=stars.nextFloat()*560.f,y=stars.nextFloat()*510.f;
        const float fade=std::exp(-std::pow((y-205.f)/144.f,2.f));
        const float d=.65f+stars.nextFloat()*1.05f;
        g.setColour(juce::Colour(0xffd8e6d0).withAlpha((.12f+stars.nextFloat()*.24f)*fade));
        g.fillEllipse(x,y,d,d);}
    return im;
}

void CrispAudioProcessorEditor::paint(juce::Graphics& g)
{
    if(!artwork.isValid())artwork=makeIntegratedGalaxy();
    const auto palette=skellcore::ui::skullPalette(skellcore::ui::SkullSkin::Ossuary);
    const auto muted=palette.boneDim, bone=palette.bone, accent=palette.accent;
    auto text=[&](const juce::String& t,juce::Rectangle<int> r,float size,juce::Colour c,juce::Justification j=juce::Justification::centredLeft,bool bold=false){g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));g.setColour(c);g.drawText(t,r,j,true);};
    auto panel=[&](juce::Rectangle<float> r,juce::Colour top,juce::Colour bottom){g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));g.fillRoundedRectangle(r,4.f);g.setColour(palette.line);g.drawRoundedRectangle(r.reduced(.5f),4.f,.85f);};
    g.fillAll(palette.background);
    g.drawImageAt(artwork,0,0);
    {juce::Graphics::ScopedSaveState saved(g);g.reduceClipRegion(14,11,27,29);skellcore::ui::drawSkullKeyMark(g,14.f,11.f,bone,palette.background);}
    const auto titleFont=juce::Font(juce::FontOptions(22.f,juce::Font::bold));
    juce::GlyphArrangement glyphs;glyphs.addLineOfText(titleFont,"SKELLCRISPY",50.f,31.f);
    g.setColour(bone);for(int i=0;i<5;++i)glyphs.getGlyph(i).draw(g);
    g.setColour(accent);for(int i=5;i<glyphs.getNumGlyphs();++i)glyphs.getGlyph(i).draw(g);
    text("HARMONIC SATURATION",{51,35,240,11},10,muted);
    const float level=juce::jlimit(0.f,1.f,meter);
    constexpr int n=48;const float slot=532.f/float(n);const int lit=juce::jlimit(0,n,juce::roundToInt(level*float(n)));
    for(int i=0;i<n;++i){const bool on=i<lit;const float h=on?3.4f:2.f;g.setColour(on?accent.withAlpha(.55f+.45f*float(i)/float(n)):palette.boneFaint.withAlpha(.9f));g.fillRoundedRectangle(14.f+slot*float(i),57.f-h*.5f,slot-2.2f,h,1.f);}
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
            const auto mist=juce::Colour(0xffa4d1b1);
            juce::ColourGradient thread(mist.withAlpha(0.f),18.f,206.f,mist.withAlpha(0.f),542.f,206.f,false);
            thread.addColour(.47,mist.withAlpha(.045f+.018f*level));thread.addColour(.53,mist.withAlpha(.045f+.018f*level));
            g.setGradientFill(thread);g.strokePath(trail,juce::PathStrokeType(.8f));}
        crispy::drawSkeleton(g,{164,72,232,260},wispPhase,level);
    }
    text(shownMultiband?"LOW / MID":"SATURATION",{20,93,142,18},10,muted,juce::Justification::centred,true);text(shownMultiband?"HIGH / MIX":"OUTPUT MIX",{398,93,142,18},10,muted,juce::Justification::centred,true);
    if(shownMultiband){g.setColour(juce::Colour(0xff2f2b23));g.drawHorizontalLine(218,24,156);g.drawHorizontalLine(218,404,536);}
    panel({14,336,532,23},palette.panelHi.withAlpha(.83f),palette.panel.withAlpha(.83f));text(shownMultiband?"200 Hz / 4 kHz":"BASS PRESERVE",{141,337,190,20},10,muted,juce::Justification::centred);text("v1.2.0",{492,337,45,20},10,muted,juce::Justification::centredRight);
    if(advancedButton.getToggleState()){panel({14,370,532,126},palette.panelHi.withAlpha(.64f),palette.panel.withAlpha(.72f));text("CHARACTER / DYNAMICS",{26,375,240,23},11,bone,juce::Justification::centredLeft,true);g.setColour(juce::Colour(0xff2f2b23));g.drawHorizontalLine(401,26,534);}
}
void CrispAudioProcessorEditor::resized()
{
    presetMenu.setBounds(336,11,158,28);settingsButton.setBounds(507,9,37,32);multibandButton.setBounds(344,338,135,19);advancedButton.setBounds(19,338,112,19);
    auto place=[](juce::Slider& s,juce::Label& l,int x,int y,int w,int h){s.setBounds(x,y,w,h);l.setBounds(x,y+h,w,16);};
    if(multibandButton.getToggleState()){place(lowKnob,lowLabel,34,116,112,83);place(midKnob,midLabel,34,222,112,83);place(highKnob,highLabel,414,116,112,83);place(mixKnob,mixLabel,414,222,112,83);}
    else{place(intensityKnob,intensityLabel,20,139,142,143);place(mixKnob,mixLabel,398,139,142,143);}
    if(advancedButton.getToggleState()){analogToggle.setBounds(391,375,143,23);juce::Slider* knobs[]={&driveKnob,&threshKnob,&ratioKnob,&kneeKnob,&makeupKnob};juce::Label* labels[]={&driveLabel,&threshLabel,&ratioLabel,&kneeLabel,&makeupLabel};for(int i=0;i<5;++i)place(*knobs[i],*labels[i],25+i*104,403,98,75);}
}
