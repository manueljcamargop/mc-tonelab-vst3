#include "PluginEditor.h"
#include "BinaryData.h"

using namespace mctonelab;

RackCanvasView::RackCanvasView (MCToneLabProcessor& p)
    : processor (p)
{
    montserratTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize);
    interTypeface      = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);

    if (montserratTypeface != nullptr)
        titleFont = juce::Font (juce::FontOptions (montserratTypeface).withHeight (16.0f));
    else
        titleFont = juce::Font (juce::FontOptions (16.0f, juce::Font::bold));

    if (interTypeface != nullptr)
        bodyFont = juce::Font (juce::FontOptions (interTypeface).withHeight (13.0f));
    else
        bodyFont = juce::Font (juce::FontOptions (13.0f));

    cabImg = juce::ImageCache::getFromMemory (BinaryData::cab_4x12_jpg, BinaryData::cab_4x12_jpgSize);

    // Header: Presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setLookAndFeel (&comboLaf);
    presetBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::readoutBg);
    presetBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderDivider);
    presetBox.setColour (juce::ComboBox::textColourId, BrandColors::textPrimary);
    presetBox.onChange = [this]
    {
        processor.setCurrentProgram (presetBox.getSelectedId() - 1);
        updateAmpTheme();
        if (odCard != nullptr)     odCard->repaint();
        if (fuzzCard != nullptr)   fuzzCard->repaint();
        if (chorusCard != nullptr) chorusCard->repaint();
        if (delayCard != nullptr)  delayCard->repaint();
        repaint();
    };
    addAndMakeVisible (presetBox);

    langButton.setLookAndFeel (&buttonLaf);
    langButton.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
    langButton.setColour (juce::TextButton::textColourOffId, BrandColors::textSecondary);
    langButton.onClick = [this]
    {
        isSpanish = ! isSpanish;
        langButton.setButtonText (isSpanish ? "ES / EN" : "EN / ES");
        updateMicLabels();
        repaint();
    };
    addAndMakeVisible (langButton);

    creditsButton.setLookAndFeel (&buttonLaf);
    creditsButton.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
    creditsButton.setColour (juce::TextButton::textColourOffId, BrandColors::vuBgLight);
    creditsButton.onClick = [this]
    {
        if (creditsOverlay != nullptr)
            creditsOverlay->setVisible (true);
    };
    addAndMakeVisible (creditsButton);

    auto setupStudioKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& name,
                                   juce::Colour col, const juce::String& pedKey, juce::Colour lblCol)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&knobLaf);
        s.setColour (juce::Slider::rotarySliderFillColourId, col);
        s.setPopupDisplayEnabled (true, true, this);
        s.onDragStart = [this, pedKey] { setPedagogyKey (pedKey); };
        addAndMakeVisible (s);

        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (bodyFont.withHeight (9.5f).withExtraKerningFactor (0.14f));
        l.setColour (juce::Label::textColourId, lblCol);
        addAndMakeVisible (l);
    };

    setupStudioKnob (inGainSlider,  inLabel,   "IN",   BrandColors::knobIndicatorAccent, "welcome", BrandColors::textPrimary);
    setupStudioKnob (gateSlider,    gateLabel, "GATE", BrandColors::vuBgLight,           "gate",    BrandColors::textSecondary);
    setupStudioKnob (outGainSlider, outLabel,  "OUT",  BrandColors::knobIndicatorAccent, "welcome", BrandColors::textPrimary);

    inAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "inGain", inGainSlider);
    gateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gateThresh", gateSlider);
    outAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "outGain", outGainSlider);

    // 4 Pedal Cards (Classic Rack Hardware recessed modules)
    odCard = std::make_unique<PedalCard> (
        processor.apvts, "Green Screamer", "Emula: TS808 Overdrive",
        juce::ImageCache::getFromMemory (BinaryData::pedal_overdrive_jpg, BinaryData::pedal_overdrive_jpgSize),
        juce::Colour (0xff245238), BrandColors::knobIndicatorAccent, "odOn",
        juce::StringArray { "odDrive", "odTone", "odLevel" },
        juce::StringArray { "DRIVE", "TONE", "LEVEL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("od"); });
    addAndMakeVisible (*odCard);

    fuzzCard = std::make_unique<PedalCard> (
        processor.apvts, "Big Fuzz", "Emula: Big Muff Pi",
        juce::ImageCache::getFromMemory (BinaryData::pedal_fuzz_jpg, BinaryData::pedal_fuzz_jpgSize),
        juce::Colour (0xff313946), BrandColors::vuBgLight, "fuzzOn",
        juce::StringArray { "fuzzSustain", "fuzzTone", "fuzzVol" },
        juce::StringArray { "SUSTAIN", "TONE", "VOL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("fuzz"); });
    addAndMakeVisible (*fuzzCard);

    chorusCard = std::make_unique<PedalCard> (
        processor.apvts, "Analog Chorus", "Emula: Boss CE-2",
        juce::ImageCache::getFromMemory (BinaryData::pedal_chorus_jpg, BinaryData::pedal_chorus_jpgSize),
        juce::Colour (0xff234a6b), BrandColors::knobIndicatorMain, "chorusOn",
        juce::StringArray { "chorusRate", "chorusDepth", "chorusMix" },
        juce::StringArray { "RATE", "DEPTH", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("chorus"); });
    addAndMakeVisible (*chorusCard);

    delayCard = std::make_unique<PedalCard> (
        processor.apvts, "Tape Echo", "Emula: Roland RE-201",
        juce::ImageCache::getFromMemory (BinaryData::pedal_delay_jpg, BinaryData::pedal_delay_jpgSize),
        juce::Colour (0xff5c3e26), BrandColors::knobIndicatorAccent, "delayOn",
        juce::StringArray { "delayTime", "delayFeedback", "delayMix" },
        juce::StringArray { "TIME", "F.BACK", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("delay"); });
    addAndMakeVisible (*delayCard);

    // Amp Section
    ampBypassBtn.setClickingTogglesState (true);
    ampBypassBtn.setLookAndFeel (&buttonLaf);
    ampBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
    ampBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::ledPowerOn);
    ampBypassBtn.setColour (juce::TextButton::textColourOffId, BrandColors::textSecondary);
    ampBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::textPrimary);
    ampBypassBtn.onClick = [this] { setPedagogyKey ("amp"); repaint(); };
    addAndMakeVisible (ampBypassBtn);
    ampBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "ampOn", ampBypassBtn);

    ampVoicingBox.addItem ("Clean (US)", 1);
    ampVoicingBox.addItem ("Crunch (UK)", 2);
    ampVoicingBox.addItem ("Lead (Hi-Gain)", 3);
    ampVoicingBox.setLookAndFeel (&comboLaf);
    ampVoicingBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::readoutBg);
    ampVoicingBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderDivider);
    ampVoicingBox.setColour (juce::ComboBox::textColourId, BrandColors::textPrimary);
    ampVoicingBox.onChange = [this] { setPedagogyKey ("amp"); updateAmpTheme(); repaint (16, 324, 700, 168); };
    addAndMakeVisible (ampVoicingBox);
    ampVoicingAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "ampVoicing", ampVoicingBox);

    auto setupAmpKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        s.setLookAndFeel (&ampKnobLaf);
        s.setPopupDisplayEnabled (true, true, this);
        s.onDragStart = [this] { setPedagogyKey ("amp"); };
        addAndMakeVisible (s);

        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (bodyFont.withHeight (9.5f).withExtraKerningFactor (0.14f));
        l.setColour (juce::Label::textColourId, BrandColors::textPrimary);
        addAndMakeVisible (l);
    };

    setupAmpKnob (ampGainSlider,   ampGainLbl,   "GAIN");
    ampGainSlider.onValueChange = [this] { repaint (272, 330, 300, 46); };
    setupAmpKnob (ampBassSlider,   ampBassLbl,   "BASS");
    setupAmpKnob (ampMidSlider,    ampMidLbl,    "MID");
    setupAmpKnob (ampTrebleSlider, ampTrebleLbl, "TREBLE");
    setupAmpKnob (ampMasterSlider, ampMasterLbl, "MASTER");

    ampGainAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampGain", ampGainSlider);
    ampBassAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampBass", ampBassSlider);
    ampMidAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampMid", ampMidSlider);
    ampTrebleAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampTreble", ampTrebleSlider);
    ampMasterAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampMaster", ampMasterSlider);
    updateAmpTheme();

    // Cab & Mic Section
    cabBypassBtn.setClickingTogglesState (true);
    cabBypassBtn.setLookAndFeel (&buttonLaf);
    cabBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
    cabBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::knobIndicatorAccent);
    cabBypassBtn.setColour (juce::TextButton::textColourOffId, BrandColors::textSecondary);
    cabBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::textPrimary);
    cabBypassBtn.onClick = [this] { repaint(); };
    addAndMakeVisible (cabBypassBtn);
    cabBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "cabOn", cabBypassBtn);

    cabTypeBox.addItem ("British 4x12 V30 (Marshall)", 1);
    cabTypeBox.addItem ("American 2x12 Twin (Fender)", 2);
    cabTypeBox.addItem ("British 2x12 Blue (Vox AC30)", 3);
    cabTypeBox.addItem ("Modern 4x12 G12T-75", 4);
    cabTypeBox.setLookAndFeel (&comboLaf);
    cabTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::readoutBg);
    cabTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderDivider);
    cabTypeBox.setColour (juce::ComboBox::textColourId, BrandColors::textPrimary);
    cabTypeBox.onChange = [this]
    {
        setPedagogyKey ("cab_" + juce::String (cabTypeBox.getSelectedId() - 1));
        repaint (746, 142, 224, 224);
    };
    addAndMakeVisible (cabTypeBox);
    cabTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "cabType", cabTypeBox);

    micTypeBox.addItem ("Dynamic 57 (Shure SM57)", 1);
    micTypeBox.addItem ("Ribbon 121 (Royer R-121)", 2);
    micTypeBox.addItem ("Condenser 414 (AKG C414)", 3);
    micTypeBox.addItem ("Dynamic 421 (MD 421)", 4);
    micTypeBox.setLookAndFeel (&comboLaf);
    micTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::readoutBg);
    micTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderDivider);
    micTypeBox.setColour (juce::ComboBox::textColourId, BrandColors::textPrimary);
    micTypeBox.onChange = [this]
    {
        setPedagogyKey ("mic_" + juce::String (micTypeBox.getSelectedId() - 1));
        repaint (746, 142, 224, 224);
    };
    addAndMakeVisible (micTypeBox);
    micTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "micType", micTypeBox);

    setupStudioKnob (micAxisSlider, micAxisLbl, "EJE",  BrandColors::knobIndicatorAccent, "mic_placement", BrandColors::textPrimary);
    setupStudioKnob (micDistSlider, micDistLbl, "DIST", BrandColors::vuBgLight,           "mic_placement", BrandColors::textSecondary);
    micAxisSlider.onValueChange = [this] { updateMicLabels(); repaint (746, 142, 224, 224); };
    micDistSlider.onValueChange = [this] { updateMicLabels(); repaint (746, 142, 224, 224); };
    micAxisAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "micAxis", micAxisSlider);
    micDistAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "micDistance", micDistSlider);
    updateMicLabels();

    creditsOverlay = std::make_unique<CreditsOverlay> (titleFont, bodyFont);
    addChildComponent (*creditsOverlay);

    setSize (1180, 760);
    startTimerHz (24);
}

RackCanvasView::~RackCanvasView()
{
    stopTimer();
    presetBox.setLookAndFeel (nullptr);
    ampVoicingBox.setLookAndFeel (nullptr);
    cabTypeBox.setLookAndFeel (nullptr);
    micTypeBox.setLookAndFeel (nullptr);
    langButton.setLookAndFeel (nullptr);
    creditsButton.setLookAndFeel (nullptr);
    ampBypassBtn.setLookAndFeel (nullptr);
    cabBypassBtn.setLookAndFeel (nullptr);
    inGainSlider.setLookAndFeel (nullptr);
    gateSlider.setLookAndFeel (nullptr);
    outGainSlider.setLookAndFeel (nullptr);
    ampGainSlider.setLookAndFeel (nullptr);
    ampBassSlider.setLookAndFeel (nullptr);
    ampMidSlider.setLookAndFeel (nullptr);
    ampTrebleSlider.setLookAndFeel (nullptr);
    ampMasterSlider.setLookAndFeel (nullptr);
    micAxisSlider.setLookAndFeel (nullptr);
    micDistSlider.setLookAndFeel (nullptr);
}

void RackCanvasView::setPedagogyKey (const juce::String& key)
{
    if (currentPedagogyKey != key)
    {
        currentPedagogyKey = key;
        repaint();
    }
}

void RackCanvasView::timerCallback()
{
    const int progId = processor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != progId)
    {
        presetBox.setSelectedId (progId, juce::dontSendNotification);
        updateAmpTheme();
        if (odCard != nullptr)     odCard->repaint();
        if (fuzzCard != nullptr)   fuzzCard->repaint();
        if (chorusCard != nullptr) chorusCard->repaint();
        if (delayCard != nullptr)  delayCard->repaint();
        repaint();
    }

    smoothedInDb  = smoothedInDb * 0.7f + processor.inputLevelDb.load() * 0.3f;
    smoothedOutDb = smoothedOutDb * 0.7f + processor.outputLevelDb.load() * 0.3f;
    gateOpen      = processor.gateIsOpen.load();
    repaint (0, 0, getWidth(), 80);
}

void RackCanvasView::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();

    if (pos.y >= 516 && pos.y <= 548)
    {
        const juce::StringArray keys {
            "welcome", "gate", "od", "fuzz", "amp", "chorus", "delay",
            "cab_" + juce::String (juce::jmax (0, cabTypeBox.getSelectedId() - 1)),
            "mic_" + juce::String (juce::jmax (0, micTypeBox.getSelectedId() - 1))
        };
        float cx = 30.0f;
        for (int i = 0; i < keys.size(); ++i)
        {
            if (pos.x >= static_cast<int> (cx) && pos.x <= static_cast<int> (cx + 106.0f))
            {
                setPedagogyKey (keys[i]);
                return;
            }
            cx += 124.0f;
        }
    }

    if (juce::Rectangle<int> (16, 324, 700, 168).contains (pos))
    {
        setPedagogyKey ("amp");
        return;
    }

    if (juce::Rectangle<int> (746, 142, 224, 224).contains (pos))
    {
        isDraggingMic = true;
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
        setPedagogyKey ("mic_placement");
        updateMicFromPoint (e.position);
        return;
    }
}

void RackCanvasView::mouseDrag (const juce::MouseEvent& e)
{
    if (isDraggingMic)
        updateMicFromPoint (e.position);
}

void RackCanvasView::mouseUp (const juce::MouseEvent& e)
{
    if (isDraggingMic)
    {
        isDraggingMic = false;
        const bool overCab = juce::Rectangle<int> (746, 142, 224, 224).contains (e.getPosition());
        setMouseCursor (overCab ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
}

void RackCanvasView::mouseMove (const juce::MouseEvent& e)
{
    const bool overCab = juce::Rectangle<int> (746, 142, 224, 224).contains (e.getPosition());
    if (overCab != isHoveringCab)
    {
        isHoveringCab = overCab;
        setMouseCursor (isHoveringCab ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint (746, 142, 224, 224);
    }
}

void RackCanvasView::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (juce::Rectangle<int> (746, 142, 224, 224).contains (e.getPosition()))
    {
        if (auto* p = processor.apvts.getParameter ("micDistance"))
        {
            const float cur = p->getValue();
            const float next = juce::jlimit (0.0f, 1.0f, cur - wheel.deltaY * 0.45f);
            p->setValueNotifyingHost (next);
            setPedagogyKey ("mic_placement");
        }
    }
    else
    {
        Component::mouseWheelMove (e, wheel);
    }
}

void RackCanvasView::updateMicFromPoint (juce::Point<float> pos)
{
    const juce::Rectangle<float> cabImgRect (746.0f, 142.0f, 224.0f, 224.0f);
    const int cabIdx = juce::jlimit (0, 3, cabTypeBox.getSelectedId() - 1);
    const bool is2x12 = (cabIdx == 1 || cabIdx == 2);

    const float coneCenterX = cabImgRect.getX() + (is2x12 ? 68.0f : 82.0f);
    const float coneCenterY = cabImgRect.getY() + (is2x12 ? 100.0f : 77.0f);
    const float coneRadius  = is2x12 ? 42.0f : 35.0f;

    const float newAxis = juce::jlimit (0.0f, 1.0f, (pos.x - coneCenterX) / coneRadius);
    const float newDist = juce::jlimit (0.0f, 1.0f, (pos.y - coneCenterY) / 48.0f);

    if (auto* pAxis = processor.apvts.getParameter ("micAxis"))
        pAxis->setValueNotifyingHost (newAxis);
    if (auto* pDist = processor.apvts.getParameter ("micDistance"))
        pDist->setValueNotifyingHost (newDist);
}

void RackCanvasView::updateMicLabels()
{
    const int axisPct = static_cast<int> (std::round (micAxisSlider.getValue() * 100.0));
    const int distPct = static_cast<int> (std::round (micDistSlider.getValue() * 100.0));

    if (isSpanish)
    {
        micAxisLbl.setText ("EJE (" + juce::String (axisPct) + "%)", juce::dontSendNotification);
        micDistLbl.setText ("DIST (" + juce::String (distPct) + "%)", juce::dontSendNotification);
    }
    else
    {
        micAxisLbl.setText ("AXIS (" + juce::String (axisPct) + "%)", juce::dontSendNotification);
        micDistLbl.setText ("DIST (" + juce::String (distPct) + "%)", juce::dontSendNotification);
    }
}

void RackCanvasView::updateAmpTheme()
{
    const int voicing = juce::jlimit (0, 2, ampVoicingBox.getSelectedId() - 1);
    ampKnobLaf.setVoicingStyle (voicing);

    const juce::Colour accentLbl = (voicing == 0) ? BrandColors::vuBgLight
                                 : (voicing == 1) ? BrandColors::knobIndicatorAccent
                                                  : BrandColors::ledPowerOn;
    ampGainLbl.setColour (juce::Label::textColourId, BrandColors::textPrimary);
    ampBassLbl.setColour (juce::Label::textColourId, BrandColors::textSecondary);
    ampMidLbl.setColour (juce::Label::textColourId, BrandColors::textSecondary);
    ampTrebleLbl.setColour (juce::Label::textColourId, BrandColors::textSecondary);
    ampMasterLbl.setColour (juce::Label::textColourId, accentLbl);

    ampGainSlider.repaint();
    ampBassSlider.repaint();
    ampMidSlider.repaint();
    ampTrebleSlider.repaint();
    ampMasterSlider.repaint();
}

void RackCanvasView::drawAnalogVuMeter (juce::Graphics& g, juce::Rectangle<float> bounds,
                                        const juce::String& label, float db) const
{
    // Recessed bezel #16202a
    g.setColour (BrandColors::panelInset);
    g.fillRoundedRectangle (bounds, 5.0f);

    auto inner = bounds.reduced (2.5f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (inner, 3.0f);
        g.reduceClipRegion (clip);

        // Warm analog VU backlight (#f2c572 -> #c9963e)
        juce::ColourGradient vuGrad (BrandColors::vuBgLight, inner.getCentreX(), inner.getY(),
                                     BrandColors::vuBgShadow, inner.getCentreX(), inner.getBottom(), false);
        g.setGradientFill (vuGrad);
        g.fillRect (inner);

        const float pivotX = inner.getCentreX();
        const float pivotY = inner.getBottom() + 6.0f;
        const float arcR   = inner.getHeight() - 5.0f;
        const float startA = -0.64f;
        const float endA   =  0.64f;
        const float zeroA  =  0.22f;

        // Normal arc (#1c1c1c) & peak danger arc (#d93829)
        juce::Path normArc;
        normArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, startA, zeroA, true);
        g.setColour (BrandColors::vuNeedle.withAlpha (0.70f));
        g.strokePath (normArc, juce::PathStrokeType (1.2f));

        juce::Path dangerArc;
        dangerArc.addCentredArc (pivotX, pivotY, arcR, arcR, 0.0f, zeroA, endA, true);
        g.setColour (BrandColors::vuDanger);
        g.strokePath (dangerArc, juce::PathStrokeType (2.2f));

        // Scale ticks
        for (int t = 0; t <= 4; ++t)
        {
            const float a = startA + (static_cast<float> (t) / 4.0f) * (endA - startA);
            const float r0 = arcR - 3.5f;
            const float r1 = arcR + 1.5f;
            g.setColour (a >= zeroA ? BrandColors::vuDanger : BrandColors::vuNeedle);
            g.drawLine (pivotX + std::sin (a) * r0, pivotY - std::cos (a) * r0,
                        pivotX + std::sin (a) * r1, pivotY - std::cos (a) * r1, 1.0f);
        }

        // Swinging needle (#1c1c1c)
        const float norm = juce::jlimit (0.0f, 1.0f, (db + 54.0f) / 54.0f);
        const float needleA = startA + norm * (endA - startA);
        const float tipLen  = arcR + 3.0f;
        g.setColour (BrandColors::vuNeedle);
        g.drawLine (pivotX, pivotY,
                    pivotX + std::sin (needleA) * tipLen,
                    pivotY - std::cos (needleA) * tipLen,
                    1.6f);

        // Pivot cap
        g.fillEllipse (pivotX - 4.0f, inner.getBottom() - 4.0f, 8.0f, 8.0f);

        // Subtle glass reflection on upper half
        juce::ColourGradient glass (juce::Colours::white.withAlpha (0.28f), inner.getCentreX(), inner.getY(),
                                    juce::Colours::white.withAlpha (0.0f),  inner.getCentreX(), inner.getCentreY(), false);
        g.setGradientFill (glass);
        g.fillRect (inner.withHeight (inner.getHeight() * 0.5f));
    }

    g.setColour (BrandColors::borderDivider);
    g.drawRoundedRectangle (bounds.reduced (0.5f), 5.0f, 1.0f);

    g.setColour (BrandColors::textSecondary);
    g.setFont (bodyFont.withHeight (9.0f).withExtraKerningFactor (0.14f));
    g.drawText (label, static_cast<int> (bounds.getX()), static_cast<int> (bounds.getBottom() + 1.0f),
                static_cast<int> (bounds.getWidth()), 12, juce::Justification::centred);
}

void RackCanvasView::drawInputJack (juce::Graphics& g, float cx, float cy) const
{
    g.setColour (BrandColors::panelInset);
    g.fillEllipse (cx - 13.0f, cy - 13.0f, 26.0f, 26.0f);

    juce::ColourGradient nutGrad (juce::Colour (0xff94a5b5), cx - 8.0f, cy - 10.0f,
                                  juce::Colour (0xff364350), cx + 8.0f, cy + 10.0f, false);
    g.setGradientFill (nutGrad);
    g.fillEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f);

    g.setColour (BrandColors::knobCap);
    g.fillEllipse (cx - 8.0f, cy - 8.0f, 16.0f, 16.0f);
    g.setColour (BrandColors::readoutBg);
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour (BrandColors::borderDivider);
    g.drawEllipse (cx - 11.0f, cy - 11.0f, 22.0f, 22.0f, 0.9f);
}

void RackCanvasView::drawTubeAmpChassis (juce::Graphics& g, juce::Rectangle<float> ampPanel) const
{
    const bool ampIsOn = ampBypassBtn.getToggleState();
    const float gainAmt = static_cast<float> (ampGainSlider.getValue());
    const int voicing = juce::jlimit (0, 2, ampVoicingBox.getSelectedId() - 1);

    const juce::Colour accentCol = (voicing == 0) ? BrandColors::vuBgLight
                                 : (voicing == 1) ? BrandColors::knobIndicatorAccent
                                                  : BrandColors::ledPowerOn;

    // Recessed hardware frame (#16202a -> #11161d)
    juce::ColourGradient frameGrad (BrandColors::panelInset, ampPanel.getCentreX(), ampPanel.getY(),
                                    BrandColors::readoutBg,  ampPanel.getCentreX(), ampPanel.getBottom(), false);
    g.setGradientFill (frameGrad);
    g.fillRoundedRectangle (ampPanel, 7.0f);

    auto topArea = ampPanel.withHeight (58.0f);
    g.setColour (BrandColors::textPrimary);
    g.setFont (titleFont.withHeight (13.0f));
    const char* ampTitle = (voicing == 0) ? "TUBE PREAMP  •  BLACKFACE CLEAN"
                         : (voicing == 1) ? "TUBE PREAMP  •  BRITISH PLEXI"
                                          : "TUBE PREAMP  •  MODERN HI-GAIN";
    g.drawText (juce::String::fromUTF8 (ampTitle), 30, static_cast<int> (topArea.getY()) + 12, 242, 22, juce::Justification::left);

    // Recessed vent window (#11161d)
    juce::Rectangle<float> grilleRect (274.0f, ampPanel.getY() + 10.0f, 292.0f, 38.0f);
    g.setColour (BrandColors::readoutBg);
    g.fillRoundedRectangle (grilleRect, 4.0f);

    if (ampIsOn)
    {
        const float glowAlpha = (voicing == 0 ? 0.30f : (voicing == 1 ? 0.45f : 0.62f)) + 0.30f * gainAmt;
        const float tubeXs[3] = { grilleRect.getX() + 62.0f, grilleRect.getCentreX(), grilleRect.getRight() - 62.0f };
        for (float tx : tubeXs)
        {
            juce::ColourGradient tubeGlow (accentCol.withAlpha (glowAlpha), tx, grilleRect.getCentreY(),
                                           accentCol.withAlpha (0.0f), tx + 40.0f, grilleRect.getCentreY(), true);
            g.setGradientFill (tubeGlow);
            g.fillRoundedRectangle (grilleRect.reduced (2.0f), 3.0f);

            g.setColour (BrandColors::vuBgLight.withAlpha (0.72f + 0.25f * gainAmt));
            g.fillRoundedRectangle (tx - 6.0f, grilleRect.getY() + 9.0f, 12.0f, 20.0f, 3.0f);
        }
    }

    g.setColour (BrandColors::panelInset);
    for (float gx = grilleRect.getX() + 6.0f; gx < grilleRect.getRight() - 4.0f; gx += 10.0f)
        g.fillRect (gx, grilleRect.getY() + 2.0f, 4.5f, grilleRect.getHeight() - 4.0f);
    g.setColour (BrandColors::borderDivider);
    g.drawRoundedRectangle (grilleRect, 4.0f, 1.0f);

    // Red pilot LED #ff4d36 next to AMP ON button
    const float jewelX = 594.0f;
    const float jewelY = ampPanel.getY() + 29.0f;
    if (ampIsOn)
    {
        juce::ColourGradient ledGlow (BrandColors::ledPowerOn.withAlpha (0.55f), jewelX, jewelY,
                                      BrandColors::ledPowerOn.withAlpha (0.0f), jewelX + 14.0f, jewelY, true);
        g.setGradientFill (ledGlow);
        g.fillEllipse (jewelX - 14.0f, jewelY - 14.0f, 28.0f, 28.0f);
    }
    g.setColour (BrandColors::readoutBg);
    g.fillEllipse (jewelX - 7.5f, jewelY - 7.5f, 15.0f, 15.0f);
    g.setColour (ampIsOn ? BrandColors::ledPowerOn : juce::Colour (0xff3c1d1a));
    g.fillEllipse (jewelX - 5.0f, jewelY - 5.0f, 10.0f, 10.0f);
    g.setColour (BrandColors::borderDivider);
    g.drawEllipse (jewelX - 7.5f, jewelY - 7.5f, 15.0f, 15.0f, 1.0f);

    const float splitY = ampPanel.getY() + 58.0f;
    g.setColour (BrandColors::borderDivider);
    g.drawLine (ampPanel.getX() + 1.0f, splitY, ampPanel.getRight() - 1.0f, splitY, 1.0f);

    // Lower faceplate adapting per voicing inside Classic Rack Hardware theme
    juce::Rectangle<float> faceRect (ampPanel.getX() + 1.0f, splitY + 1.0f,
                                     ampPanel.getWidth() - 2.0f, ampPanel.getBottom() - splitY - 2.0f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path faceClip;
        faceClip.addRoundedRectangle (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), faceRect.getHeight(), 6.0f);
        g.reduceClipRegion (faceClip);

        if (voicing == 0)
        {
            // Clean (US): Classic Blackface dark plate with silver-white perimeter & amber trim
            juce::ColourGradient bfGrad (BrandColors::readoutBg, faceRect.getCentreX(), faceRect.getY(),
                                         juce::Colour (0xff0b0e13), faceRect.getCentreX(), faceRect.getBottom(), false);
            g.setGradientFill (bfGrad);
            g.fillRect (faceRect);

            g.setColour (BrandColors::textPrimary.withAlpha (0.35f));
            g.drawRoundedRectangle (faceRect.reduced (5.0f), 4.0f, 1.2f);
            g.setColour (BrandColors::vuBgLight.withAlpha (0.60f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
        }
        else if (voicing == 1)
        {
            // Crunch (UK): Classic Pultec-harmonized warm gold-amber metallic plate
            juce::ColourGradient plexiGrad (BrandColors::vuBgLight.interpolatedWith (BrandColors::chassisPrimary, 0.42f),
                                            faceRect.getCentreX(), faceRect.getY(),
                                            BrandColors::vuBgShadow.interpolatedWith (BrandColors::chassisDarkEdge, 0.55f),
                                            faceRect.getCentreX(), faceRect.getBottom(), false);
            g.setGradientFill (plexiGrad);
            g.fillRect (faceRect);

            g.setColour (juce::Colours::white.withAlpha (0.04f));
            for (float ly = faceRect.getY() + 2.0f; ly < faceRect.getBottom(); ly += 3.0f)
                g.drawHorizontalLine (static_cast<int> (ly), faceRect.getX(), faceRect.getRight());

            g.setColour (BrandColors::knobIndicatorAccent.withAlpha (0.85f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
        }
        else
        {
            // Lead (Hi-Gain): Deep dark Pultec steel with orange-red fillet
            juce::ColourGradient leadGrad (BrandColors::chassisDarkEdge, faceRect.getCentreX(), faceRect.getY(),
                                           BrandColors::readoutBg,       faceRect.getCentreX(), faceRect.getBottom(), false);
            g.setGradientFill (leadGrad);
            g.fillRect (faceRect);

            g.setColour (BrandColors::ledPowerOn.withAlpha (0.85f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
        }
    }

    drawInputJack (g, 106.0f, ampPanel.getY() + 132.0f);

    g.setColour (currentPedagogyKey == "amp" ? BrandColors::vuBgLight : BrandColors::borderDivider);
    g.drawRoundedRectangle (ampPanel.reduced (0.5f), 7.0f, 1.0f);
}

void RackCanvasView::drawCabinetAndMic (juce::Graphics& g, juce::Rectangle<float> cabImgRect) const
{
    const int cabIdx  = juce::jlimit (0, 3, cabTypeBox.getSelectedId() - 1);
    const int micIdx  = juce::jlimit (0, 3, micTypeBox.getSelectedId() - 1);
    const bool cabOn  = cabBypassBtn.getToggleState();
    const bool is2x12 = (cabIdx == 1 || cabIdx == 2);

    g.setColour (BrandColors::readoutBg);
    g.fillRoundedRectangle (cabImgRect, 6.0f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (cabImgRect, 6.0f);
        g.reduceClipRegion (clip);

        auto drawSpeaker = [&] (float cx, float cy, float r, juce::Colour ringCol, juce::Colour domeCol)
        {
            g.setColour (BrandColors::readoutBg);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
            g.setColour (BrandColors::buttonSurface);
            g.fillEllipse (cx - r * 0.90f, cy - r * 0.90f, r * 1.80f, r * 1.80f);
            g.setColour (ringCol);
            g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
            g.setColour (BrandColors::panelInset);
            g.drawEllipse (cx - r * 0.60f, cy - r * 0.60f, r * 1.20f, r * 1.20f, 1.0f);

            const float capR = r * 0.28f;
            g.setColour (domeCol);
            g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        };

        if (cabIdx == 0 && cabImg.isValid())
        {
            g.setOpacity (cabOn ? 0.90f : 0.30f);
            g.drawImage (cabImg, cabImgRect, juce::RectanglePlacement::centred);
        }
        else if (cabIdx == 1)
        {
            auto box = cabImgRect.reduced (14.0f, 36.0f).translated (0.0f, -6.0f);
            g.setColour (BrandColors::panelInset);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::textSecondary.withAlpha (0.45f));
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::readoutBg);
            g.fillRoundedRectangle (grille, 3.0f);

            drawSpeaker (grille.getX() + 44.0f, grille.getCentreY(), 37.0f, BrandColors::textSecondary.withAlpha (0.5f), BrandColors::knobCap);
            drawSpeaker (grille.getRight() - 44.0f, grille.getCentreY(), 37.0f, BrandColors::textSecondary.withAlpha (0.5f), BrandColors::knobCap);

            g.setColour (BrandColors::textPrimary.withAlpha (0.45f));
            g.drawRoundedRectangle (grille, 3.0f, 1.0f);

            g.setColour (BrandColors::buttonSurface);
            g.fillRoundedRectangle (box.getCentreX() - 36.0f, box.getY() + 12.0f, 72.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::textPrimary);
            g.setFont (titleFont.withHeight (8.5f));
            g.drawText ("TWIN 2x12", static_cast<int> (box.getCentreX() - 36), static_cast<int> (box.getY() + 12), 72, 14, juce::Justification::centred);
        }
        else if (cabIdx == 2)
        {
            auto box = cabImgRect.reduced (14.0f, 36.0f).translated (0.0f, -6.0f);
            g.setColour (BrandColors::panelInset);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::vuBgLight.withAlpha (0.55f));
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::readoutBg);
            g.fillRoundedRectangle (grille, 3.0f);

            drawSpeaker (grille.getX() + 44.0f, grille.getCentreY(), 37.0f, BrandColors::chassisHighlight, BrandColors::chassisPrimary);
            drawSpeaker (grille.getRight() - 44.0f, grille.getCentreY(), 37.0f, BrandColors::chassisHighlight, BrandColors::chassisPrimary);

            g.setColour (BrandColors::vuBgLight.withAlpha (0.18f));
            for (float d = -grille.getHeight(); d < grille.getWidth() + grille.getHeight(); d += 14.0f)
            {
                g.drawLine (grille.getX() + d, grille.getY(), grille.getX() + d - grille.getHeight(), grille.getBottom(), 1.0f);
                g.drawLine (grille.getX() + d, grille.getY(), grille.getX() + d + grille.getHeight(), grille.getBottom(), 1.0f);
            }

            g.setColour (BrandColors::buttonSurface);
            g.fillRoundedRectangle (box.getCentreX() - 36.0f, box.getY() + 12.0f, 72.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::vuBgLight);
            g.setFont (titleFont.withHeight (8.5f));
            g.drawText ("AC30 BLUE", static_cast<int> (box.getCentreX() - 36), static_cast<int> (box.getY() + 12), 72, 14, juce::Justification::centred);
        }
        else
        {
            auto box = cabImgRect.reduced (22.0f, 18.0f).translated (0.0f, -8.0f);
            g.setColour (BrandColors::panelInset);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::borderDivider);
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::readoutBg);
            g.fillRoundedRectangle (grille, 3.0f);

            const float sx1 = grille.getX() + 41.0f;
            const float sx2 = grille.getRight() - 41.0f;
            const float sy1 = grille.getY() + 41.0f;
            const float sy2 = grille.getBottom() - 41.0f;
            drawSpeaker (sx1, sy1, 33.0f, BrandColors::borderDivider, BrandColors::knobCap);
            drawSpeaker (sx2, sy1, 33.0f, BrandColors::borderDivider, BrandColors::knobCap);
            drawSpeaker (sx1, sy2, 33.0f, BrandColors::borderDivider, BrandColors::knobCap);
            drawSpeaker (sx2, sy2, 33.0f, BrandColors::borderDivider, BrandColors::knobCap);

            g.setColour (BrandColors::knobIndicatorAccent.withAlpha (0.75f));
            g.drawRoundedRectangle (grille, 3.0f, 1.0f);

            g.setColour (BrandColors::buttonSurface);
            g.fillRoundedRectangle (box.getCentreX() - 38.0f, grille.getCentreY() - 7.0f, 76.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::textPrimary);
            g.setFont (titleFont.withHeight (8.0f));
            g.drawText ("4x12 G12T", static_cast<int> (box.getCentreX() - 38), static_cast<int> (grille.getCentreY() - 7), 76, 14, juce::Justification::centred);
        }

        if (! cabOn)
        {
            g.setColour (BrandColors::readoutBg.withAlpha (0.60f));
            g.fillRect (cabImgRect);
        }

        // Speaker cone target & interactive mic
        const float axis = static_cast<float> (micAxisSlider.getValue());
        const float dist = static_cast<float> (micDistSlider.getValue());
        const float coneCenterX = cabImgRect.getX() + (is2x12 ? 68.0f : 82.0f);
        const float coneCenterY = cabImgRect.getY() + (is2x12 ? 100.0f : 77.0f);
        const float coneRadius  = is2x12 ? 42.0f : 35.0f;

        g.setColour (BrandColors::vuBgLight.withAlpha (isHoveringCab || isDraggingMic ? 0.72f : 0.40f));
        g.drawEllipse (coneCenterX - coneRadius, coneCenterY - coneRadius, coneRadius * 2.0f, coneRadius * 2.0f, 1.0f);
        g.drawLine (coneCenterX, coneCenterY, coneCenterX + coneRadius, coneCenterY, 1.2f);
        g.fillEllipse (coneCenterX - 2.5f, coneCenterY - 2.5f, 5.0f, 5.0f);

        const float aimX = coneCenterX + axis * coneRadius;
        const float aimY = coneCenterY;
        const float micX = aimX;
        const float micY = aimY + dist * 48.0f;

        g.setColour (BrandColors::knobIndicatorAccent.withAlpha (0.28f));
        g.fillEllipse (aimX - 9.0f, aimY - 9.0f, 18.0f, 18.0f);
        g.setColour (BrandColors::knobIndicatorAccent);
        g.fillEllipse (aimX - 3.0f, aimY - 3.0f, 6.0f, 6.0f);

        if (dist > 0.04f)
        {
            g.setColour (BrandColors::vuBgLight.withAlpha (0.75f));
            g.drawLine (aimX, aimY, micX, micY, 1.2f);

            for (int w = 1; w <= 2; ++w)
            {
                const float wy = aimY + (micY - aimY) * (static_cast<float> (w) / 3.0f);
                const float wr = 6.0f + static_cast<float> (w) * 4.0f;
                juce::Path wave;
                wave.addCentredArc (aimX, wy - 4.0f, wr, wr * 0.55f, 0.0f, 2.2f, 4.08f, true);
                g.strokePath (wave, juce::PathStrokeType (1.1f));
            }
        }

        const float standBaseX = cabImgRect.getX() - 4.0f;
        const float standBaseY = cabImgRect.getBottom() - 26.0f;
        const float micScale   = 1.0f + dist * 0.22f;
        const float bodyLen    = 26.0f * micScale;
        const float angle      = std::atan2 (micY - standBaseY, micX - standBaseX);
        const float backX      = micX - std::cos (angle) * bodyLen;
        const float backY      = micY - std::sin (angle) * bodyLen;

        g.setColour (BrandColors::textSecondary.withAlpha (0.55f));
        g.drawLine (standBaseX, standBaseY, backX, backY, 2.4f);

        {
            juce::Graphics::ScopedSaveState ms (g);
            g.addTransform (juce::AffineTransform::rotation (angle, micX, micY));

            if (micIdx == 1)
            {
                g.setColour (BrandColors::textSecondary);
                g.fillRoundedRectangle (micX - bodyLen, micY - 3.6f * micScale, bodyLen * 0.65f, 7.2f * micScale, 2.0f);
                g.setColour (BrandColors::textPrimary);
                g.fillRoundedRectangle (micX - bodyLen * 0.42f, micY - 4.8f * micScale, bodyLen * 0.42f, 9.6f * micScale, 2.5f);
            }
            else if (micIdx == 2)
            {
                g.setColour (BrandColors::knobCap);
                g.fillRoundedRectangle (micX - bodyLen * 0.85f, micY - 6.0f * micScale, bodyLen * 0.85f, 12.0f * micScale, 2.0f);
                g.setColour (BrandColors::vuBgLight);
                g.drawRoundedRectangle (micX - bodyLen * 0.85f, micY - 6.0f * micScale, bodyLen * 0.85f, 12.0f * micScale, 2.0f, 1.0f);
            }
            else if (micIdx == 3)
            {
                g.setColour (BrandColors::knobBody);
                g.fillRoundedRectangle (micX - bodyLen, micY - 5.0f * micScale, bodyLen * 0.7f, 10.0f * micScale, 2.0f);
                g.setColour (BrandColors::textSecondary);
                g.fillRoundedRectangle (micX - bodyLen * 0.35f, micY - 4.6f * micScale, bodyLen * 0.35f, 9.2f * micScale, 2.0f);
            }
            else
            {
                g.setColour (BrandColors::knobBody);
                g.fillRoundedRectangle (micX - bodyLen, micY - 3.6f * micScale, bodyLen * 0.72f, 7.2f * micScale, 2.0f);
                g.setColour (BrandColors::textSecondary);
                g.fillRoundedRectangle (micX - bodyLen * 0.32f, micY - 4.2f * micScale, bodyLen * 0.32f, 8.4f * micScale, 2.0f);
            }

            g.setColour (BrandColors::knobIndicatorAccent);
            g.fillEllipse (micX - 2.5f, micY - 2.5f, 5.0f, 5.0f);
        }

        const juce::String hintTxt = isSpanish ? "Arrastra el mic" : "Drag mic";
        g.setColour (BrandColors::readoutBg.withAlpha (0.88f));
        g.fillRoundedRectangle (cabImgRect.getRight() - 88.0f, cabImgRect.getY() + 6.0f, 82.0f, 17.0f, 4.0f);
        g.setColour (isHoveringCab || isDraggingMic ? BrandColors::vuBgLight : BrandColors::textSecondary);
        g.setFont (bodyFont.withHeight (9.5f));
        g.drawText (hintTxt, static_cast<int> (cabImgRect.getRight() - 88), static_cast<int> (cabImgRect.getY() + 6), 82, 17, juce::Justification::centred);

        const int axisPct = static_cast<int> (std::round (axis * 100.0f));
        const int distPct = static_cast<int> (std::round (dist * 100.0f));
        juce::String axisZone = isSpanish
            ? (axis < 0.33f ? "Centro" : (axis < 0.67f ? "Medio" : "Borde"))
            : (axis < 0.33f ? "Center" : (axis < 0.67f ? "Mid" : "Edge"));
        juce::String distZone = isSpanish
            ? (dist < 0.33f ? "Cerca" : (dist < 0.67f ? "Media" : "Sala"))
            : (dist < 0.33f ? "Close" : (dist < 0.67f ? "Mid" : "Room"));

        const juce::String hudText = (isSpanish ? "Eje: " : "Axis: ") + juce::String (axisPct) + "% " + axisZone
                                   + "   |   "
                                   + (isSpanish ? "Dist: " : "Dist: ") + juce::String (distPct) + "% " + distZone;

        juce::Rectangle<float> hudBar (cabImgRect.getX(), cabImgRect.getBottom() - 22.0f, cabImgRect.getWidth(), 22.0f);
        g.setColour (BrandColors::readoutBg);
        g.fillRect (hudBar);
        g.setColour (BrandColors::borderDivider);
        g.drawHorizontalLine (static_cast<int> (hudBar.getY()), hudBar.getX(), hudBar.getRight());
        g.setColour (BrandColors::textPrimary);
        g.setFont (bodyFont.withHeight (10.5f));
        g.drawText (hudText, hudBar.toNearestInt(), juce::Justification::centred, false);
    }

    g.setColour (isHoveringCab || isDraggingMic ? BrandColors::vuBgLight : BrandColors::borderDivider);
    g.drawRoundedRectangle (cabImgRect, 6.0f, 1.0f);
}

void RackCanvasView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    // 1. Pultec Classic Blue Front Panel vertical gradient: #4d7496 -> #3b5d7a -> #1e3244
    juce::ColourGradient chassisGrad (BrandColors::chassisHighlight, 0.0f, 0.0f,
                                      BrandColors::chassisDarkEdge,  0.0f, bounds.getBottom(), false);
    chassisGrad.addColour (0.38, BrandColors::chassisPrimary);
    g.setGradientFill (chassisGrad);
    g.fillRect (bounds);

    // Subtle horizontal brushed-metal grain (white at 3%)
    g.setColour (juce::Colours::white.withAlpha (0.03f));
    for (int y = 2; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 0.0f, bounds.getWidth());

    // Top illuminated bevel highlight & bottom dark metal shadow
    g.setColour (juce::Colours::white.withAlpha (0.22f));
    g.drawHorizontalLine (0, 0.0f, bounds.getWidth());
    g.setColour (BrandColors::chassisDarkEdge);
    g.fillRect (0.0f, bounds.getBottom() - 4.0f, bounds.getWidth(), 4.0f);

    // Thin perimeter frame & 4 rack screws in corners
    g.setColour (BrandColors::borderDivider);
    g.drawRect (bounds.reduced (4.0f), 1.0f);
    drawRackScrew (g, 14.0f, 14.0f);
    drawRackScrew (g, bounds.getWidth() - 14.0f, 14.0f);
    drawRackScrew (g, 14.0f, bounds.getHeight() - 14.0f);
    drawRackScrew (g, bounds.getWidth() - 14.0f, bounds.getHeight() - 14.0f);

    // Subtle divider under header strip
    g.setColour (BrandColors::borderDivider);
    g.drawLine (16.0f, 80.0f, bounds.getWidth() - 16.0f, 80.0f, 1.0f);

    // 2. Small Don - Key AUDIO wing mark (#e07a3f, #f2c572, #e8ecf0) in top-left corner
    drawDonKeyWingLogo (g, juce::Rectangle<float> (28.0f, 18.0f, 48.0f, 44.0f));

    // Recessed Title Plate (#16202a -> #11161d) with gradient fillet #e07a3f -> #f2c572 & Pilot LED #ff4d36
    juce::Rectangle<float> titlePlate (84.0f, 14.0f, 336.0f, 52.0f);
    {
        juce::ColourGradient plateGrad (BrandColors::panelInset, titlePlate.getCentreX(), titlePlate.getY(),
                                        BrandColors::readoutBg,  titlePlate.getCentreX(), titlePlate.getBottom(), false);
        g.setGradientFill (plateGrad);
        g.fillRoundedRectangle (titlePlate, 5.0f);

        juce::ColourGradient fillet (BrandColors::knobIndicatorAccent, titlePlate.getX() + 6.0f, titlePlate.getY() + 2.0f,
                                     BrandColors::vuBgLight,           titlePlate.getRight() - 6.0f, titlePlate.getY() + 2.0f, false);
        g.setGradientFill (fillet);
        g.fillRect (titlePlate.getX() + 4.0f, titlePlate.getY() + 1.5f, titlePlate.getWidth() - 8.0f, 2.0f);

        g.setColour (BrandColors::borderDivider);
        g.drawRoundedRectangle (titlePlate, 5.0f, 1.0f);

        g.setColour (BrandColors::textPrimary);
        g.setFont (titleFont.withHeight (17.5f));
        g.drawText ("Don key Guitar Amp", 96, 19, 280, 22, juce::Justification::left);

        g.setColour (BrandColors::textSecondary);
        g.setFont (bodyFont.withHeight (11.5f));
        g.drawText ("By Manuel Camargo", 96, 42, 240, 16, juce::Justification::left);

        // Power Pilot LED (#ff4d36 with subtle glow)
        const float ledX = titlePlate.getRight() - 18.0f;
        const float ledY = titlePlate.getCentreY() + 1.0f;
        juce::ColourGradient pwrGlow (BrandColors::ledPowerOn.withAlpha (0.55f), ledX, ledY,
                                      BrandColors::ledPowerOn.withAlpha (0.0f), ledX + 12.0f, ledY, true);
        g.setGradientFill (pwrGlow);
        g.fillEllipse (ledX - 12.0f, ledY - 12.0f, 24.0f, 24.0f);
        g.setColour (BrandColors::ledPowerOn);
        g.fillEllipse (ledX - 4.5f, ledY - 4.5f, 9.0f, 9.0f);
    }

    // 3. Warm Analog VU Meters in #16202a inset (#f2c572 -> #c9963e)
    drawAnalogVuMeter (g, juce::Rectangle<float> (652.0f, 12.0f, 42.0f, 46.0f), "IN",  smoothedInDb);
    drawAnalogVuMeter (g, juce::Rectangle<float> (906.0f, 12.0f, 44.0f, 46.0f), "OUT", smoothedOutDb);

    // Gate LED indicator
    g.setColour (gateOpen ? BrandColors::vuBgLight : BrandColors::ledPowerOn);
    g.fillEllipse (808.0f, 12.0f, 7.0f, 7.0f);

    // Recessed pedalboard cable rail behind pedal cards
    g.setColour (BrandColors::panelInset);
    g.fillRoundedRectangle (22.0f, 194.0f, 688.0f, 16.0f, 4.0f);
    g.setColour (BrandColors::borderDivider);
    g.drawRoundedRectangle (22.0f, 194.0f, 688.0f, 16.0f, 4.0f, 1.0f);

    // 4. Tube Preamp / Power Amp Section
    drawTubeAmpChassis (g, juce::Rectangle<float> (16.0f, 324.0f, 700.0f, 168.0f));

    // 5. Cab & Mic Panel (#16202a -> #11161d recessed module)
    juce::Rectangle<float> cabPanel (730.0f, 94.0f, 434.0f, 398.0f);
    juce::ColourGradient cabGrad (BrandColors::panelInset, cabPanel.getCentreX(), cabPanel.getY(),
                                  BrandColors::readoutBg,  cabPanel.getCentreX(), cabPanel.getBottom(), false);
    g.setGradientFill (cabGrad);
    g.fillRoundedRectangle (cabPanel, 7.0f);
    g.setColour ((currentPedagogyKey.startsWith ("cab_") || currentPedagogyKey.startsWith ("mic_"))
                     ? BrandColors::vuBgLight
                     : BrandColors::borderDivider);
    g.drawRoundedRectangle (cabPanel.reduced (0.5f), 7.0f, 1.0f);

    g.setColour (BrandColors::textPrimary);
    g.setFont (titleFont.withHeight (13.0f));
    g.drawText ("CABINET IR & MICROPHONE", 746, 106, 280, 22, juce::Justification::left);

    drawCabinetAndMic (g, juce::Rectangle<float> (746.0f, 142.0f, 224.0f, 224.0f));

    // 6. Pedagogical Inspector Console (#16202a -> #11161d)
    juce::Rectangle<float> pedPanel (16.0f, 506.0f, static_cast<float> (getWidth() - 32), 234.0f);
    juce::ColourGradient pedGrad (BrandColors::panelInset, pedPanel.getCentreX(), pedPanel.getY(),
                                  BrandColors::readoutBg,  pedPanel.getCentreX(), pedPanel.getBottom(), false);
    g.setGradientFill (pedGrad);
    g.fillRoundedRectangle (pedPanel, 7.0f);
    g.setColour (BrandColors::borderDivider);
    g.drawRoundedRectangle (pedPanel.reduced (0.5f), 7.0f, 1.0f);

    // Signal Chain Flow Strip
    const juce::StringArray chain { "GUITAR", "GATE", "OVERDRIVE", "FUZZ", "TUBE AMP", "CHORUS", "TAPE ECHO", "CABINET IR", "MICROPHONE" };
    float cx = 30.0f;
    for (int i = 0; i < chain.size(); ++i)
    {
        bool active = (i == 0 && currentPedagogyKey == "welcome")
                   || (i == 1 && currentPedagogyKey == "gate")
                   || (i == 2 && currentPedagogyKey == "od")
                   || (i == 3 && currentPedagogyKey == "fuzz")
                   || (i == 4 && currentPedagogyKey == "amp")
                   || (i == 5 && currentPedagogyKey == "chorus")
                   || (i == 6 && currentPedagogyKey == "delay")
                   || (i == 7 && currentPedagogyKey.startsWith ("cab_"))
                   || (i == 8 && currentPedagogyKey.startsWith ("mic_"));

        juce::Rectangle<float> pill (cx, 520.0f, 106.0f, 24.0f);
        g.setColour (active ? BrandColors::buttonSurface : BrandColors::readoutBg);
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (active ? BrandColors::knobIndicatorAccent : BrandColors::borderDivider);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);

        g.setColour (active ? BrandColors::textPrimary : BrandColors::textSecondary);
        g.setFont (bodyFont.withHeight (9.5f).withExtraKerningFactor (0.10f));
        g.drawText (chain[i], pill.toNearestInt(), juce::Justification::centred);
        if (i < chain.size() - 1)
        {
            g.setColour (BrandColors::textSecondary.withAlpha (0.55f));
            g.drawText (juce::String::fromUTF8 ("→"), static_cast<int> (cx + 106), 520, 18, 24, juce::Justification::centred);
        }
        cx += 124.0f;
    }

    const auto& entry = PedagogyDatabase::get (currentPedagogyKey);
    const auto title      = isSpanish ? entry.titleEs : entry.titleEn;
    const auto emulating  = isSpanish ? entry.emulatingEs : entry.emulatingEn;
    const auto whatItDoes = isSpanish ? entry.whatItDoesEs : entry.whatItDoesEn;
    const auto proTip     = isSpanish ? entry.proTipEs : entry.proTipEn;

    g.setColour (BrandColors::textPrimary);
    g.setFont (titleFont.withHeight (17.0f));
    g.drawText (title, 30, 558, getWidth() - 60, 24, juce::Justification::left);

    g.setColour (BrandColors::vuBgLight);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawText (emulating, 30, 584, getWidth() - 60, 20, juce::Justification::left);

    g.setColour (BrandColors::textPrimary.withAlpha (0.92f));
    g.setFont (bodyFont.withHeight (13.5f));
    g.drawFittedText (whatItDoes, 30, 612, getWidth() - 60, 72, juce::Justification::topLeft, 4);

    g.setColour (BrandColors::knobIndicatorAccent);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawFittedText ((isSpanish ? "Consejo: " : "Pro Tip: ") + proTip, 30, 690, getWidth() - 60, 38, juce::Justification::topLeft, 2);
}

void RackCanvasView::resized()
{
    presetBox.setBounds (430, 23, 212, 34);

    inGainSlider.setBounds (700, 10, 48, 48);
    inLabel.setBounds      (700, 58, 48, 14);

    gateSlider.setBounds (760, 10, 48, 48);
    gateLabel.setBounds  (760, 58, 48, 14);

    outGainSlider.setBounds (854, 10, 48, 48);
    outLabel.setBounds      (854, 58, 48, 14);

    langButton.setBounds    (958, 23, 72, 34);
    creditsButton.setBounds (1040, 23, 120, 34);

    const int cardW = 166;
    const int cardH = 216;
    const int cardY = 94;
    if (odCard != nullptr)     odCard->setBounds     (16,                    cardY, cardW, cardH);
    if (fuzzCard != nullptr)   fuzzCard->setBounds   (16 + (cardW + 12),     cardY, cardW, cardH);
    if (chorusCard != nullptr) chorusCard->setBounds (16 + (cardW + 12) * 2, cardY, cardW, cardH);
    if (delayCard != nullptr)  delayCard->setBounds  (16 + (cardW + 12) * 3, cardY, cardW, cardH);

    ampBypassBtn.setBounds  (616, 338, 86, 28);
    ampVoicingBox.setBounds (30,  396, 152, 32);

    auto layoutAmpKnob = [] (juce::Slider& s, juce::Label& l, int x)
    {
        s.setBounds (x, 392, 82, 74);
        l.setBounds (x, 466, 82, 16);
    };
    layoutAmpKnob (ampGainSlider,   ampGainLbl,   206);
    layoutAmpKnob (ampBassSlider,   ampBassLbl,   304);
    layoutAmpKnob (ampMidSlider,    ampMidLbl,    402);
    layoutAmpKnob (ampTrebleSlider, ampTrebleLbl, 500);
    layoutAmpKnob (ampMasterSlider, ampMasterLbl, 598);

    cabBypassBtn.setBounds (1062, 104, 86, 28);
    cabTypeBox.setBounds   (746, 380, 224, 34);
    micTypeBox.setBounds   (746, 424, 224, 34);

    micAxisSlider.setBounds (998, 152, 140, 86);
    micAxisLbl.setBounds    (988, 240, 160, 18);

    micDistSlider.setBounds (998, 284, 140, 86);
    micDistLbl.setBounds    (988, 372, 160, 18);

    if (creditsOverlay != nullptr)
        creditsOverlay->setBounds (getLocalBounds());
}

// =============================================================================
// Proportional Auto-Resize Wrapper Editor
// =============================================================================

MCToneLabEditor::MCToneLabEditor (MCToneLabProcessor& p)
    : AudioProcessorEditor (&p)
{
    rackView = std::make_unique<RackCanvasView> (p);
    addAndMakeVisible (*rackView);

    setResizable (true, true);
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio (static_cast<double> (kBaseWidth) / static_cast<double> (kBaseHeight));
    setResizeLimits (760, 490, kBaseWidth * 2, kBaseHeight * 2);

    setSize (kBaseWidth, kBaseHeight);
}

void MCToneLabEditor::paint (juce::Graphics& g)
{
    g.fillAll (BrandColors::bgCanvas);
}

void MCToneLabEditor::resized()
{
    if (rackView == nullptr)
        return;

    const float scaleX = static_cast<float> (getWidth()) / static_cast<float> (kBaseWidth);
    const float scaleY = static_cast<float> (getHeight()) / static_cast<float> (kBaseHeight);
    const float scale  = juce::jmin (scaleX, scaleY);

    const float scaledW = static_cast<float> (kBaseWidth) * scale;
    const float scaledH = static_cast<float> (kBaseHeight) * scale;
    const float offsetX = (static_cast<float> (getWidth())  - scaledW) * 0.5f;
    const float offsetY = (static_cast<float> (getHeight()) - scaledH) * 0.5f;

    rackView->setBounds (0, 0, kBaseWidth, kBaseHeight);
    rackView->setTransform (juce::AffineTransform::scale (scale).translated (offsetX, offsetY));
}
