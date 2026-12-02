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
    setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff274345));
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

    const auto edge = isOn ? juce::Colour(0xff6aa8a8) : juce::Colour(0xff393d3f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(highlighted ? 0xff363b3e : 0xff292d2f), 0, bounds.getY(), juce::Colour(0xff111415), 0, bounds.getBottom(), false));
    g.fillRoundedRectangle(bounds, 4.f);
    g.setColour(edge); g.drawRoundedRectangle(bounds.reduced(.5f), 4.f, 1.f);
    auto lamp=bounds.removeFromLeft(19.f).withSizeKeepingCentre(6.f,6.f);
    g.setColour(juce::Colour(0xff080b0c));g.fillEllipse(lamp.expanded(1.f));
    g.setColour(isOn ? juce::Colour(kArcActive) : juce::Colour(0xff4e5456));g.fillEllipse(lamp);
    g.setFont(juce::Font(juce::FontOptions(11.f,juce::Font::bold)));
    g.setColour(isOn ? juce::Colour(0xffc7f4ee) : juce::Colour(0xffc5c9c9));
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
    if(std::abs(next-meter)>.0001f){meter=next;repaint(21,300,218,28); }
    const float settings[3][6]={{2.5f,-24.f,2.5f,12.f,4.f,1.f},{4.f,-18.f,4.f,6.f,5.f,0.f},{7.f,-24.f,10.f,0.f,7.f,0.f}};
    const char* ids[]={"drive","threshold","ratio","knee","makeup","analogMode"};
    int match=0;
    for(int p=0;p<3;++p){bool same=true;for(int i=0;i<6;++i) same &= std::abs(processorRef.apvts.getRawParameterValue(ids[i])->load()-settings[p][i])<.051f;if(same)match=p+1;}
    if(presetMenu.getSelectedId()!=match) { if(match==0) presetMenu.setText("Custom",juce::dontSendNotification); else presetMenu.setSelectedId(match,juce::dontSendNotification); }
}

// Original vector art inspired by the two cosmic skull references. No third-party
// reference pixels are embedded in the distributable plugin.
static float cloudNoise(float x,float y) noexcept
{
    auto hash=[](int i,int j){auto h=std::uint32_t(i)*374761393u+std::uint32_t(j)*668265263u;h=(h^(h>>13u))*1274126177u;return float(h&65535u)/65535.f;};
    int ix=int(std::floor(x)),iy=int(std::floor(y));float u=x-float(ix),v=y-float(iy);u=u*u*(3-2*u);v=v*v*(3-2*v);
    auto lerp=[](float a,float b,float t){return a+(b-a)*t;};
    return lerp(lerp(hash(ix,iy),hash(ix+1,iy),u),lerp(hash(ix,iy+1),hash(ix+1,iy+1),u),v);
}
static juce::Image makeCosmicArt(bool compact)
{
    juce::Image image(juce::Image::RGB,860,404,true);
    juce::Random rng(7117);
    // Multi-scale dust and nebula, generated once, not redrawn on audio callbacks.
    {juce::Image::BitmapData pixels(image,juce::Image::BitmapData::writeOnly);
     for(int y=0;y<404;++y)for(int x=0;x<860;++x){
         float fx=float(x)*.5f,fy=float(y)*.5f;
         float n=.54f*cloudNoise(fx*.021f+4,fy*.021f)+.28f*cloudNoise(fx*.055f,fy*.055f+17)+.13f*cloudNoise(fx*.13f+9,fy*.13f)+.05f*rng.nextFloat();
         auto field=[&](float cx,float cy,float sx,float sy){float dx=(fx-cx)/sx,dy=(fy-cy)/sy;return std::exp(-(dx*dx+dy*dy));};
         float t=field(82,53,110,84)*n*n, p=field(163,103,78,87)*n*n, r=field(96,174,76,45)*n*n;
         float fade=juce::jlimit(0.f,1.f,(280.f-fx)/110.f);float grain=(rng.nextFloat()-.5f)*3.f;
         auto c=[&](float k){return juce::uint8(juce::jlimit(0.f,255.f,k+grain));};
         pixels.setPixelColour(x,y,juce::Colour(c(9+fade*(12*t+52*p+103*r)),c(12+fade*(101*t+14*p+15*r)),c(24+fade*(110*t+125*p+26*r))));
     }}
    juce::Graphics g(image);
    g.addTransform(juce::AffineTransform::scale(2.f));
    auto glow=[&](float x,float y,float r,juce::Colour c){juce::ColourGradient grad(c,x,y,c.withAlpha(0.f),x+r,y,true);g.setGradientFill(grad);g.fillEllipse(x-r,y-r,r*2,r*2);};
    for(int i=0;i<235;++i){float x=rng.nextFloat()*305.f,y=rng.nextFloat()*202.f,r=.3f+rng.nextFloat()*1.2f;g.setColour(juce::Colour(0xffdce9ff).withAlpha(.10f+rng.nextFloat()*.48f));g.fillEllipse(x,y,r,r);}
    g.saveState();if(compact)g.addTransform(juce::AffineTransform::scale(.73f).translated(3.f,23.f));
    juce::Path skull;skull.startNewSubPath(65,129);skull.cubicTo(49,118,39,91,48,59);skull.cubicTo(57,26,85,13,117,12);skull.cubicTo(155,10,187,26,199,53);skull.cubicTo(212,83,204,107,190,120);skull.lineTo(177,137);skull.cubicTo(171,142,173,151,165,155);skull.lineTo(159,161);skull.lineTo(154,175);skull.cubicTo(145,184,115,190,101,179);skull.lineTo(93,162);skull.lineTo(82,157);skull.lineTo(77,142);skull.closeSubPath();
    juce::ColourGradient bone(juce::Colour(0xffb3d2cc),62,26,juce::Colour(0xff141423),188,161,false);bone.addColour(.30,juce::Colour(0xff547e80));bone.addColour(.57,juce::Colour(0xff34394b));bone.addColour(.84,juce::Colour(0xff7d7580));g.setGradientFill(bone);g.fillPath(skull);
    g.saveState();g.reduceClipRegion(skull);
    glow(87,30,86,juce::Colour(0x7955e4db));glow(174,63,68,juce::Colour(0x5d9b68c7));glow(118,174,50,juce::Colour(0x65b53d4a));
    // Layered facial anatomy: temple, supraorbital ridge, cheeks and maxilla.
    juce::Path temple;temple.startNewSubPath(165,32);temple.cubicTo(204,49,214,87,183,126);temple.cubicTo(180,110,187,88,176,67);temple.closeSubPath();g.setGradientFill(juce::ColourGradient(juce::Colour(0x0614172b),165,38,juce::Colour(0xc414172b),198,102,false));g.fillPath(temple);
    juce::Path brow;brow.startNewSubPath(61,74);brow.cubicTo(79,47,103,48,124,68);brow.cubicTo(143,43,175,46,191,68);brow.cubicTo(168,59,143,58,127,86);brow.cubicTo(107,59,79,60,61,83);brow.closeSubPath();juce::ColourGradient ridge(juce::Colour(0xffb1d2d6),85,48,juce::Colour(0xff45506a),145,86,false);g.setGradientFill(ridge);g.fillPath(brow);
    juce::Path cheek;cheek.startNewSubPath(62,109);cheek.cubicTo(79,119,93,113,108,105);cheek.cubicTo(101,128,95,141,88,145);cheek.lineTo(78,139);cheek.closeSubPath();g.setGradientFill(juce::ColourGradient(juce::Colour(0xff6a9998),70,113,juce::Colour(0xff182735),97,141,false));g.fillPath(cheek);
    juce::Path cheek2;cheek2.startNewSubPath(141,111);cheek2.cubicTo(158,124,177,114,189,102);cheek2.cubicTo(180,131,166,143,153,144);cheek2.closeSubPath();g.setGradientFill(juce::ColourGradient(juce::Colour(0xff74637e),185,110,juce::Colour(0xff242033),151,142,false));g.fillPath(cheek2);
    juce::Path bridge;bridge.startNewSubPath(124,73);bridge.cubicTo(117,99,112,116,103,139);bridge.cubicTo(112,135,121,138,126,148);bridge.cubicTo(135,136,142,133,148,137);bridge.cubicTo(138,109,136,89,124,73);bridge.closeSubPath();juce::ColourGradient mid(juce::Colour(0xff879da9),118,81,juce::Colour(0xff554a69),137,143,false);g.setGradientFill(mid);g.fillPath(bridge);
    for(int i=0;i<3600;++i){float x=47+rng.nextFloat()*164,y=10+rng.nextFloat()*181;float alpha=.025f+rng.nextFloat()*.07f;g.setColour((i%2?juce::Colour(0xffd8eef0):juce::Colour(0xff0b0c1b)).withAlpha(alpha));g.fillEllipse(x,y,.35f+rng.nextFloat()*1.4f,.35f+rng.nextFloat()*1.8f);}
    for(int y=12;y<185;++y)for(int x=44;x<210;++x){
        const float fx=float(x),fy=float(y);
        float n=cloudNoise(fx*.095f,fy*.12f)*.65f+cloudNoise(fx*.38f+5,fy*.38f)*.35f;
        const float a=std::abs(n-.5f)*.34f;
        g.setColour((n>.5f?juce::Colour(0xffd1d5c8):juce::Colour(0xff080a12)).withAlpha(a));g.fillRect(x,y,1,1);
    }
    g.restoreState();g.setColour(juce::Colour(0xff87bec4).withAlpha(.25f));g.strokePath(skull,juce::PathStrokeType(.8f));
    juce::Path leftEye;leftEye.startNewSubPath(66,76);leftEye.cubicTo(76,63,97,63,109,73);leftEye.cubicTo(119,84,114,99,101,106);leftEye.cubicTo(86,112,68,102,64,90);leftEye.closeSubPath();
    juce::Path rightEye;rightEye.startNewSubPath(137,74);rightEye.cubicTo(151,60,176,60,188,76);rightEye.cubicTo(197,89,184,106,171,111);rightEye.cubicTo(153,116,138,106,134,91);rightEye.closeSubPath();
    g.setColour(juce::Colour(0xff303f53));g.strokePath(leftEye,juce::PathStrokeType(3.f));g.setColour(juce::Colour(0xff151c2b));g.fillPath(leftEye);g.saveState();g.reduceClipRegion(leftEye);glow(71,67,29,juce::Colour(0xff26474b));glow(94,93,27,juce::Colour(0xff080d15));g.restoreState();
    g.setColour(juce::Colour(0xff543a70));g.strokePath(rightEye,juce::PathStrokeType(3.f));g.setColour(juce::Colour(0xff110d24));g.fillPath(rightEye);
    g.saveState();g.reduceClipRegion(rightEye);glow(160,86,32,juce::Colour(0xff6f33a8));glow(159,87,13,juce::Colour(0xffe2b2ff));
    for(int i=0;i<1000;++i){float t=rng.nextFloat()*15.f,r=1.5f+t*1.65f+rng.nextFloat()*3.5f;float a=t+(i%2?3.14159f:0.f);float x=160+std::cos(a)*r,y=87+std::sin(a)*r*.60f;g.setColour(juce::Colour(0xffe4c4ff).withAlpha(.09f+rng.nextFloat()*.32f));g.fillEllipse(x,y,.4f+rng.nextFloat(),.4f+rng.nextFloat());}g.restoreState();
    g.setColour(juce::Colour(0xffdcb2fa).withAlpha(.45f));g.strokePath(rightEye,juce::PathStrokeType(1.0f));
    juce::Path nose;nose.startNewSubPath(124,105);nose.cubicTo(119,111,111,124,114,130);nose.lineTo(123,135);nose.lineTo(127,128);nose.lineTo(133,134);nose.cubicTo(141,133,137,119,128,107);nose.closeSubPath();g.setColour(juce::Colour(0xff131322));g.fillPath(nose);
    juce::Path jaw;jaw.startNewSubPath(91,145);jaw.cubicTo(105,141,115,149,128,148);jaw.cubicTo(142,144,153,140,163,145);jaw.lineTo(156,169);jaw.cubicTo(143,178,114,182,103,171);jaw.closeSubPath();g.setColour(juce::Colour(0xff1c192b));g.fillPath(jaw);
    for(int i=0;i<9;++i){float x=96+float(i)*7.f,y=149+std::abs(float(i)-4.f)*.8f;juce::ColourGradient tooth(juce::Colour(0xffb4b4bc),x,y,juce::Colour(0xff554759),x,y+14,false);g.setGradientFill(tooth);g.fillRoundedRectangle(x,y,5.6f,10.5f+rng.nextFloat()*2.f,1.4f);}
    g.setColour(juce::Colour(0xffd7b9e0).withAlpha(.44f));juce::Path crack;crack.startNewSubPath(154,16);crack.lineTo(149,32);crack.lineTo(156,41);crack.lineTo(145,55);crack.startNewSubPath(149,32);crack.lineTo(137,38);crack.lineTo(132,49);crack.startNewSubPath(63,114);crack.lineTo(74,128);crack.lineTo(71,134);g.strokePath(crack,juce::PathStrokeType(.75f));
    auto star=[&](float x,float y,float r){juce::Path p;p.startNewSubPath(x,y-r);p.quadraticTo(x+1,y-1,x+r,y);p.quadraticTo(x+1,y+1,x,y+r);p.quadraticTo(x-1,y+1,x-r,y);p.quadraticTo(x-1,y-1,x,y-r);p.closeSubPath();glow(x,y,r*2.2f,juce::Colour(0x7cc4a5ff));g.setColour(juce::Colour(0xfff6eaff));g.fillPath(p);};star(42,45,3.5f);star(193,121,4);star(160,87,2.5f);star(210,39,2.5f);
    g.restoreState();
    juce::ColourGradient fade(juce::Colours::transparentBlack,compact?150.f:203.f,100,juce::Colour(0xff0b0d1b),compact?183.f:278.f,100,false);g.setGradientFill(fade);g.fillRect(compact?150.f:203.f,0.f,compact?280.f:227.f,202.f);return image;
}
void CrispAudioProcessorEditor::paint(juce::Graphics& g)
{
    if(!artwork.isValid()) artwork=makeCosmicArt(false);
    auto metal=[&](juce::Rectangle<float> r,float radius,juce::Colour top,juce::Colour bottom){
        g.setGradientFill(juce::ColourGradient(top,r.getX(),r.getY(),bottom,r.getX(),r.getBottom(),false));
        g.fillRoundedRectangle(r,radius);g.setColour(juce::Colour(0xff42474a));g.drawRoundedRectangle(r.reduced(.5f),radius,1.f);
        g.setColour(juce::Colours::white.withAlpha(.08f));g.drawHorizontalLine(juce::roundToInt(r.getY()+2),r.getX()+radius,r.getRight()-radius);
    };
    auto text=[&](const juce::String& t,juce::Rectangle<int> r,float size,juce::Colour c,juce::Justification j=juce::Justification::centredLeft,bool bold=false){g.setFont(juce::Font(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain)));g.setColour(c);g.drawText(t,r,j,true);};
    const juce::Colour muted(0xff939da0),bone(0xffe9e8e1),accent(CrispLookAndFeel::kArcActive);
    g.fillAll(juce::Colour(0xff101213));
    metal(getLocalBounds().toFloat().reduced(1),9,juce::Colour(0xff292c2e),juce::Colour(0xff141617));
    // Fine brushed chassis, kept low contrast behind the controls.
    for(int y=5;y<getHeight()-4;y+=3){g.setColour(juce::Colours::white.withAlpha((y%9==0)?.018f:.008f));g.drawHorizontalLine(y,7,float(getWidth()-7));}
    for(auto x:{8,544}){g.setColour(juce::Colour(0xff090b0c));g.fillEllipse(float(x),8,8,8);g.setColour(juce::Colour(0xff666a6a));g.drawLine(float(x+2),10,float(x+6),14,1);}
    text("S K E L L   A U D I O",{22,9,232,15},10,muted);
    text("SKELL CRISPY",{21,24,295,36},28,bone,juce::Justification::centredLeft,true);
    text("HARMONIC SATURATION",{23,60,292,15},10,muted);
    metal({14,86,226,210},7,juce::Colour(0xff080b0d),juce::Colour(0xff131819));
    {juce::Graphics::ScopedSaveState scope(g);juce::Path clip;clip.addRoundedRectangle(18,90,218,202,5);g.reduceClipRegion(clip);g.setOpacity(1.f);g.drawImage(artwork,18,90,218,202,32,0,436,404);}
    g.setColour(juce::Colour(0xff66787c).withAlpha(.48f));g.drawRoundedRectangle(18,90,218,202,5,.8f);
    metal({248,86,298,242},7,juce::Colour(0xff1c2021),juce::Colour(0xff111415));
    text(shownMultiband?"MULTIBAND":"SATURATION",{259,91,276,17},10,muted,juce::Justification::centred,true);
    g.setColour(juce::Colour(0xff323839));g.drawHorizontalLine(112,259,535);
    if(shownMultiband){g.drawVerticalLine(397,119,310);g.drawHorizontalLine(218,258,536);}
    else {g.drawVerticalLine(416,122,307);}
    metal({14,300,226,28},4,juce::Colour(0xff111718),juce::Colour(0xff090e0f));
    text("OUT",{23,302,30,24},10,muted);
    const float level=juce::jlimit(0.f,1.f,(juce::Decibels::gainToDecibels(meter,-60.f)+60.f)/60.f);
    for(int i=0;i<22;++i){const bool lit=float(i+1)/22.f<=level;g.setColour(lit?(i>19?juce::Colour(0xffe6a46a):accent):juce::Colour(0xff293638));g.fillRoundedRectangle(57.f+float(i)*6.25f,310,4.6f,8,1);}
    text(meter<=.001f?juce::String("-inf"):juce::String(juce::Decibels::gainToDecibels(meter,-60.f),0)+" dB",{194,302,43,24},9,meter>1.f?juce::Colour(0xffff9d79):muted,juce::Justification::centred);
    metal({14,336,532,23},4,juce::Colour(0xff292e30),juce::Colour(0xff1c2021));
    text(shownMultiband?"200 Hz / 4 kHz":"BASS PRESERVE",{147,337,218,20},10,muted,juce::Justification::centred);
    text("v1.2.0",{484,337,52,20},10,muted,juce::Justification::centredRight);
    if(advancedButton.getToggleState()){
        metal({14,370,532,126},6,juce::Colour(0xff202526),juce::Colour(0xff151819));
        text("CHARACTER / DYNAMICS",{26,375,240,23},11,bone,juce::Justification::centredLeft,true);
        g.setColour(juce::Colour(0xff3a4142));g.drawHorizontalLine(401,26,534);
    }
}
void CrispAudioProcessorEditor::resized()
{
    presetMenu.setBounds(356,18,188,28);multibandButton.setBounds(356,51,188,24);advancedButton.setBounds(19,338,112,19);
    auto place=[](juce::Slider& s,juce::Label& l,int x,int y,int w,int h){s.setBounds(x,y,w,h);l.setBounds(x,y+h,w,16);};
    if(multibandButton.getToggleState()){
        place(lowKnob,lowLabel,267,115,112,83);place(midKnob,midLabel,414,115,112,83);
        place(highKnob,highLabel,267,222,112,83);place(mixKnob,mixLabel,414,222,112,83);
    }else{
        place(intensityKnob,intensityLabel,252,133,160,158);place(mixKnob,mixLabel,420,160,120,131);
    }
    if(advancedButton.getToggleState()){
        analogToggle.setBounds(391,375,143,23);
        juce::Slider* knobs[]={&driveKnob,&threshKnob,&ratioKnob,&kneeKnob,&makeupKnob};juce::Label* labels[]={&driveLabel,&threshLabel,&ratioLabel,&kneeLabel,&makeupLabel};
        for(int i=0;i<5;++i)place(*knobs[i],*labels[i],25+i*104,403,98,75);
    }
}
