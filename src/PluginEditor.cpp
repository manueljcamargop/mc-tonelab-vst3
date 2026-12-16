#include "PluginEditor.h"
#include "BinaryData.h"

using namespace mctonelab;

MCToneLabEditor::MCToneLabEditor (MCToneLabProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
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

    donKeyLogoImg = juce::ImageCache::getFromMemory (BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);
    cabImg        = juce::ImageCache::getFromMemory (BinaryData::cab_4x12_jpg, BinaryData::cab_4x12_jpgSize);

    // Header: Presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setLookAndFeel (&comboLaf);
    presetBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::controlBg);
    presetBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    presetBox.setColour (juce::ComboBox::textColourId, BrandColors::pureWhite);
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
    langButton.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
    langButton.setColour (juce::TextButton::textColourOffId, BrandColors::mutedText);
    langButton.onClick = [this]
    {
        isSpanish = ! isSpanish;
        langButton.setButtonText (isSpanish ? "ES / EN" : "EN / ES");
        updateMicLabels();
        repaint();
    };
    addAndMakeVisible (langButton);

    creditsButton.setLookAndFeel (&buttonLaf);
    creditsButton.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
    creditsButton.setColour (juce::TextButton::textColourOffId, BrandColors::electricBlue);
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

    setupStudioKnob (inGainSlider,  inLabel,   "IN",   BrandColors::emeraldReady, "welcome", BrandColors::mutedText);
    setupStudioKnob (gateSlider,    gateLabel, "GATE", BrandColors::electricBlue, "gate",    BrandColors::electricBlue);
    setupStudioKnob (outGainSlider, outLabel,  "OUT",  BrandColors::signalOrange, "welcome", BrandColors::mutedText);

    inAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "inGain", inGainSlider);
    gateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gateThresh", gateSlider);
    outAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "outGain", outGainSlider);

    // 4 Pedal Cards (Flat 2D Slate Navy Studio)
    odCard = std::make_unique<PedalCard> (
        processor.apvts, "Green Screamer", "Emula: TS808 Overdrive",
        juce::ImageCache::getFromMemory (BinaryData::pedal_overdrive_jpg, BinaryData::pedal_overdrive_jpgSize),
        juce::Colour (0xff155e37), BrandColors::emeraldReady, "odOn",
        juce::StringArray { "odDrive", "odTone", "odLevel" },
        juce::StringArray { "DRIVE", "TONE", "LEVEL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("od"); });
    addAndMakeVisible (*odCard);

    fuzzCard = std::make_unique<PedalCard> (
        processor.apvts, "Big Fuzz", "Emula: Big Muff Pi",
        juce::ImageCache::getFromMemory (BinaryData::pedal_fuzz_jpg, BinaryData::pedal_fuzz_jpgSize),
        juce::Colour (0xff2b3548), BrandColors::amberRef, "fuzzOn",
        juce::StringArray { "fuzzSustain", "fuzzTone", "fuzzVol" },
        juce::StringArray { "SUSTAIN", "TONE", "VOL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("fuzz"); });
    addAndMakeVisible (*fuzzCard);

    chorusCard = std::make_unique<PedalCard> (
        processor.apvts, "Analog Chorus", "Emula: Boss CE-2",
        juce::ImageCache::getFromMemory (BinaryData::pedal_chorus_jpg, BinaryData::pedal_chorus_jpgSize),
        juce::Colour (0xff154b6e), BrandColors::electricBlue, "chorusOn",
        juce::StringArray { "chorusRate", "chorusDepth", "chorusMix" },
        juce::StringArray { "RATE", "DEPTH", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("chorus"); });
    addAndMakeVisible (*chorusCard);

    delayCard = std::make_unique<PedalCard> (
        processor.apvts, "Tape Echo", "Emula: Roland RE-201",
        juce::ImageCache::getFromMemory (BinaryData::pedal_delay_jpg, BinaryData::pedal_delay_jpgSize),
        juce::Colour (0xff5e3c1f), BrandColors::signalOrange, "delayOn",
        juce::StringArray { "delayTime", "delayFeedback", "delayMix" },
        juce::StringArray { "TIME", "F.BACK", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("delay"); });
    addAndMakeVisible (*delayCard);

    // Amp Section
    ampBypassBtn.setClickingTogglesState (true);
    ampBypassBtn.setLookAndFeel (&buttonLaf);
    ampBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
    ampBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
    ampBypassBtn.setColour (juce::TextButton::textColourOffId, BrandColors::mutedText);
    ampBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
    ampBypassBtn.onClick = [this] { setPedagogyKey ("amp"); repaint(); };
    addAndMakeVisible (ampBypassBtn);
    ampBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "ampOn", ampBypassBtn);

    ampVoicingBox.addItem ("Clean (US)", 1);
    ampVoicingBox.addItem ("Crunch (UK)", 2);
    ampVoicingBox.addItem ("Lead (Hi-Gain)", 3);
    ampVoicingBox.setLookAndFeel (&comboLaf);
    ampVoicingBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::controlBg);
    ampVoicingBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    ampVoicingBox.setColour (juce::ComboBox::textColourId, BrandColors::pureWhite);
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
        l.setColour (juce::Label::textColourId, BrandColors::mutedText);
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
    cabBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
    cabBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
    cabBypassBtn.setColour (juce::TextButton::textColourOffId, BrandColors::mutedText);
    cabBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
    cabBypassBtn.onClick = [this] { repaint(); };
    addAndMakeVisible (cabBypassBtn);
    cabBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "cabOn", cabBypassBtn);

    cabTypeBox.addItem ("British 4x12 V30 (Marshall)", 1);
    cabTypeBox.addItem ("American 2x12 Twin (Fender)", 2);
    cabTypeBox.addItem ("British 2x12 Blue (Vox AC30)", 3);
    cabTypeBox.addItem ("Modern 4x12 G12T-75", 4);
    cabTypeBox.setLookAndFeel (&comboLaf);
    cabTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::controlBg);
    cabTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    cabTypeBox.setColour (juce::ComboBox::textColourId, BrandColors::pureWhite);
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
    micTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::controlBg);
    micTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    micTypeBox.setColour (juce::ComboBox::textColourId, BrandColors::pureWhite);
    micTypeBox.onChange = [this]
    {
        setPedagogyKey ("mic_" + juce::String (micTypeBox.getSelectedId() - 1));
        repaint (746, 142, 224, 224);
    };
    addAndMakeVisible (micTypeBox);
    micTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "micType", micTypeBox);

    setupStudioKnob (micAxisSlider, micAxisLbl, "EJE",  BrandColors::signalOrange, "mic_placement", BrandColors::electricBlue);
    setupStudioKnob (micDistSlider, micDistLbl, "DIST", BrandColors::electricBlue, "mic_placement", BrandColors::electricBlue);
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

MCToneLabEditor::~MCToneLabEditor()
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

void MCToneLabEditor::setPedagogyKey (const juce::String& key)
{
    if (currentPedagogyKey != key)
    {
        currentPedagogyKey = key;
        repaint();
    }
}

void MCToneLabEditor::timerCallback()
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

void MCToneLabEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = e.getPosition();

    // Signal chain strip interactive nodes (y: 520..544)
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

void MCToneLabEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (isDraggingMic)
        updateMicFromPoint (e.position);
}

void MCToneLabEditor::mouseUp (const juce::MouseEvent& e)
{
    if (isDraggingMic)
    {
        isDraggingMic = false;
        const bool overCab = juce::Rectangle<int> (746, 142, 224, 224).contains (e.getPosition());
        setMouseCursor (overCab ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
}

void MCToneLabEditor::mouseMove (const juce::MouseEvent& e)
{
    const bool overCab = juce::Rectangle<int> (746, 142, 224, 224).contains (e.getPosition());
    if (overCab != isHoveringCab)
    {
        isHoveringCab = overCab;
        setMouseCursor (isHoveringCab ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint (746, 142, 224, 224);
    }
}

void MCToneLabEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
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
        AudioProcessorEditor::mouseWheelMove (e, wheel);
    }
}

void MCToneLabEditor::updateMicFromPoint (juce::Point<float> pos)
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

void MCToneLabEditor::updateMicLabels()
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

void MCToneLabEditor::updateAmpTheme()
{
    const int voicing = juce::jlimit (0, 2, ampVoicingBox.getSelectedId() - 1);
    ampKnobLaf.setVoicingStyle (voicing);

    const juce::Colour lblCol = (voicing == 0) ? BrandColors::electricBlue
                              : (voicing == 1) ? BrandColors::amberRef
                                               : BrandColors::signalOrange;
    ampGainLbl.setColour (juce::Label::textColourId, BrandColors::pureWhite);
    ampBassLbl.setColour (juce::Label::textColourId, BrandColors::mutedText);
    ampMidLbl.setColour (juce::Label::textColourId, BrandColors::mutedText);
    ampTrebleLbl.setColour (juce::Label::textColourId, BrandColors::mutedText);
    ampMasterLbl.setColour (juce::Label::textColourId, lblCol);

    ampGainSlider.repaint();
    ampBassSlider.repaint();
    ampMidSlider.repaint();
    ampTrebleSlider.repaint();
    ampMasterSlider.repaint();
}

void MCToneLabEditor::drawSegmentedMeter (juce::Graphics& g, int x, int y, const juce::String& label, float db) const
{
    const int segments = 10;
    const float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
    const int litCount = static_cast<int> (std::round (norm * static_cast<float> (segments)));

    // Deep inset #0D1017 housing with 1px #2B3548 border
    g.setColour (BrandColors::headerInsetBg);
    g.fillRoundedRectangle (static_cast<float> (x - 2), static_cast<float> (y - 2), 16.0f, 52.0f, 3.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawRoundedRectangle (static_cast<float> (x - 2), static_cast<float> (y - 2), 16.0f, 52.0f, 3.0f, 1.0f);

    for (int i = 0; i < segments; ++i)
    {
        const int segIndexFromBottom = segments - 1 - i;
        const float sy = static_cast<float> (y) + static_cast<float> (i) * 4.8f;

        juce::Colour ledCol = BrandColors::emeraldReady;
        if (segIndexFromBottom >= 8)
            ledCol = BrandColors::coralPeak;
        else if (segIndexFromBottom >= 6)
            ledCol = BrandColors::signalOrange;
        else if (segIndexFromBottom >= 5)
            ledCol = BrandColors::amberRef;

        const bool isLit = segIndexFromBottom < litCount;
        g.setColour (isLit ? ledCol : BrandColors::gridLineSub);
        g.fillRoundedRectangle (static_cast<float> (x), sy, 5.0f, 3.4f, 1.0f);
        g.fillRoundedRectangle (static_cast<float> (x + 7), sy, 5.0f, 3.4f, 1.0f);
    }

    g.setColour (BrandColors::mutedText);
    g.setFont (bodyFont.withHeight (9.0f).withExtraKerningFactor (0.14f));
    g.drawText (label, x - 5, y + 52, 22, 12, juce::Justification::centred);
}

void MCToneLabEditor::drawInputJack (juce::Graphics& g, float cx, float cy) const
{
    // Clean flat 2D 1/4" input jack
    g.setColour (BrandColors::controlBg);
    g.fillEllipse (cx - 12.0f, cy - 12.0f, 24.0f, 24.0f);
    g.setColour (BrandColors::gridLineRef);
    g.drawEllipse (cx - 12.0f, cy - 12.0f, 24.0f, 24.0f, 1.0f);

    g.setColour (BrandColors::borderSubtle);
    g.fillEllipse (cx - 8.5f, cy - 8.5f, 17.0f, 17.0f);

    g.setColour (BrandColors::headerInsetBg);
    g.fillEllipse (cx - 5.5f, cy - 5.5f, 11.0f, 11.0f);
}

void MCToneLabEditor::drawTubeAmpChassis (juce::Graphics& g, juce::Rectangle<float> ampPanel) const
{
    const bool ampIsOn = ampBypassBtn.getToggleState();
    const float gainAmt = static_cast<float> (ampGainSlider.getValue());
    const int voicing = juce::jlimit (0, 2, ampVoicingBox.getSelectedId() - 1);

    const juce::Colour accentCol = (voicing == 0) ? BrandColors::electricBlue
                                 : (voicing == 1) ? BrandColors::amberRef
                                                  : BrandColors::signalOrange;

    // Flat 2D Slate Navy panel (#151A24) with 1px border (#2B3548)
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (ampPanel, 8.0f);

    // Top bar: title + recessed #0D1017 tube vent slot + pilot LED
    auto topArea = ampPanel.withHeight (58.0f);
    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (13.5f));
    const char* ampTitle = (voicing == 0) ? "TUBE PREAMP  •  BLACKFACE CLEAN"
                         : (voicing == 1) ? "TUBE PREAMP  •  BRITISH PLEXI"
                                          : "TUBE PREAMP  •  MODERN HI-GAIN";
    g.drawText (juce::String::fromUTF8 (ampTitle), 30, static_cast<int> (topArea.getY()) + 12, 242, 22, juce::Justification::left);

    // Deep inset #0D1017 vent window
    juce::Rectangle<float> grilleRect (274.0f, ampPanel.getY() + 10.0f, 292.0f, 38.0f);
    g.setColour (BrandColors::headerInsetBg);
    g.fillRoundedRectangle (grilleRect, 4.0f);

    // Flat clean tube filaments inside #0D1017 slot
    if (ampIsOn)
    {
        const float glowAlpha = 0.24f + 0.50f * gainAmt;
        const float tubeXs[3] = { grilleRect.getX() + 62.0f, grilleRect.getCentreX(), grilleRect.getRight() - 62.0f };
        for (float tx : tubeXs)
        {
            g.setColour (accentCol.withAlpha (glowAlpha * 0.45f));
            g.fillRoundedRectangle (tx - 18.0f, grilleRect.getY() + 5.0f, 36.0f, 28.0f, 4.0f);
            g.setColour (accentCol.withAlpha (0.75f + 0.25f * gainAmt));
            g.fillRoundedRectangle (tx - 6.0f, grilleRect.getY() + 9.0f, 12.0f, 20.0f, 3.0f);
        }
    }

    // Fine flat 2D grille bars
    g.setColour (BrandColors::gridLineSub);
    for (float gx = grilleRect.getX() + 6.0f; gx < grilleRect.getRight() - 4.0f; gx += 10.0f)
        g.fillRect (gx, grilleRect.getY() + 2.0f, 4.0f, grilleRect.getHeight() - 4.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawRoundedRectangle (grilleRect, 4.0f, 1.0f);

    // Flat 2D status LED (Emerald active / accent per voicing, Coral/muted when off)
    const float jewelX = 594.0f;
    const float jewelY = ampPanel.getY() + 29.0f;
    g.setColour (BrandColors::headerInsetBg);
    g.fillEllipse (jewelX - 7.5f, jewelY - 7.5f, 15.0f, 15.0f);
    g.setColour (ampIsOn ? accentCol : BrandColors::gridLineRef);
    g.fillEllipse (jewelX - 5.0f, jewelY - 5.0f, 10.0f, 10.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawEllipse (jewelX - 7.5f, jewelY - 7.5f, 15.0f, 15.0f, 1.0f);

    // 1px horizontal divider separating header strip from control face
    const float splitY = ampPanel.getY() + 58.0f;
    g.setColour (BrandColors::borderSubtle);
    g.drawLine (ampPanel.getX() + 1.0f, splitY, ampPanel.getRight() - 1.0f, splitY, 1.0f);

    // Flat 2D faceplate section adapting cleanly by voicing within Slate Navy Studio
    juce::Rectangle<float> faceRect (ampPanel.getX() + 1.0f, splitY + 1.0f,
                                     ampPanel.getWidth() - 2.0f, ampPanel.getBottom() - splitY - 2.0f);
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path faceClip;
        faceClip.addRoundedRectangle (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), faceRect.getHeight(), 6.0f);
        g.reduceClipRegion (faceClip);

        if (voicing == 0)
        {
            // Clean (US): Deep Blackface #0D1017 inset panel with subtle #38BDF8 accent rule
            g.setColour (BrandColors::headerInsetBg);
            g.fillRect (faceRect);
            g.setColour (BrandColors::electricBlue.withAlpha (0.55f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
            g.setColour (BrandColors::gridLineRef);
            g.drawRoundedRectangle (faceRect.reduced (6.0f), 4.0f, 1.0f);
        }
        else if (voicing == 1)
        {
            // Crunch (UK): Subtle warm amber-tinted Slate control face with #FBBF24 accent rule
            g.setColour (BrandColors::controlBg.interpolatedWith (BrandColors::amberRef, 0.08f));
            g.fillRect (faceRect);
            g.setColour (BrandColors::amberRef.withAlpha (0.75f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
            g.setColour (BrandColors::gridLineSub);
            for (float gx = faceRect.getX() + 196.0f; gx < faceRect.getRight() - 12.0f; gx += 98.0f)
                g.drawVerticalLine (static_cast<int> (gx), faceRect.getY() + 10.0f, faceRect.getBottom() - 10.0f);
        }
        else
        {
            // Lead (Hi-Gain): Dark Slate #1D2432 with #F97316 Signal Orange rule & technical grid
            g.setColour (BrandColors::controlBg);
            g.fillRect (faceRect);
            g.setColour (BrandColors::signalOrange.withAlpha (0.85f));
            g.fillRect (faceRect.getX(), faceRect.getY(), faceRect.getWidth(), 2.0f);
            g.setColour (BrandColors::gridLineSub);
            for (float gx = faceRect.getX() + 196.0f; gx < faceRect.getRight() - 12.0f; gx += 98.0f)
                g.drawVerticalLine (static_cast<int> (gx), faceRect.getY() + 10.0f, faceRect.getBottom() - 10.0f);
        }
    }

    // Input Jack below Voicing Selector
    drawInputJack (g, 106.0f, ampPanel.getY() + 132.0f);

    // Crisp 1px chassis border
    g.setColour (currentPedagogyKey == "amp" ? accentCol : BrandColors::borderSubtle);
    g.drawRoundedRectangle (ampPanel.reduced (0.5f), 8.0f, 1.0f);
}

void MCToneLabEditor::drawCabinetAndMic (juce::Graphics& g, juce::Rectangle<float> cabImgRect) const
{
    const int cabIdx  = juce::jlimit (0, 3, cabTypeBox.getSelectedId() - 1);
    const int micIdx  = juce::jlimit (0, 3, micTypeBox.getSelectedId() - 1);
    const bool cabOn  = cabBypassBtn.getToggleState();
    const bool is2x12 = (cabIdx == 1 || cabIdx == 2);

    // Deep inset #0D1017 background
    g.setColour (BrandColors::headerInsetBg);
    g.fillRoundedRectangle (cabImgRect, 6.0f);

    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path clip;
        clip.addRoundedRectangle (cabImgRect, 6.0f);
        g.reduceClipRegion (clip);

        // Subtle secondary reference grid (#1F2737)
        g.setColour (BrandColors::gridLineSub);
        for (float gx = cabImgRect.getX() + 28.0f; gx < cabImgRect.getRight(); gx += 28.0f)
            g.drawVerticalLine (static_cast<int> (gx), cabImgRect.getY(), cabImgRect.getBottom());
        for (float gy = cabImgRect.getY() + 28.0f; gy < cabImgRect.getBottom(); gy += 28.0f)
            g.drawHorizontalLine (static_cast<int> (gy), cabImgRect.getX(), cabImgRect.getRight());

        auto drawSpeakerFlat = [&] (float cx, float cy, float r, juce::Colour ringCol, juce::Colour domeCol)
        {
            g.setColour (BrandColors::headerInsetBg);
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
            g.setColour (BrandColors::controlBg);
            g.fillEllipse (cx - r * 0.90f, cy - r * 0.90f, r * 1.80f, r * 1.80f);
            g.setColour (ringCol);
            g.drawEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f, 1.2f);
            g.setColour (BrandColors::gridLineSub);
            g.drawEllipse (cx - r * 0.62f, cy - r * 0.62f, r * 1.24f, r * 1.24f, 1.0f);

            const float capR = r * 0.28f;
            g.setColour (domeCol);
            g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        };

        if (cabIdx == 0 && cabImg.isValid())
        {
            g.setOpacity (cabOn ? 0.88f : 0.30f);
            g.drawImage (cabImg, cabImgRect, juce::RectanglePlacement::centred);
        }
        else if (cabIdx == 1)
        {
            // American 2x12 Twin (Flat 2D Slate/Silver style)
            auto box = cabImgRect.reduced (14.0f, 36.0f).translated (0.0f, -6.0f);
            g.setColour (BrandColors::surfaceCard);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::gridLineRef);
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::headerInsetBg);
            g.fillRoundedRectangle (grille, 3.0f);

            drawSpeakerFlat (grille.getX() + 44.0f, grille.getCentreY(), 37.0f, BrandColors::gridLineRef, BrandColors::mutedText.withAlpha (0.5f));
            drawSpeakerFlat (grille.getRight() - 44.0f, grille.getCentreY(), 37.0f, BrandColors::gridLineRef, BrandColors::mutedText.withAlpha (0.5f));

            g.setColour (BrandColors::electricBlue);
            g.drawRoundedRectangle (grille, 3.0f, 1.0f);

            g.setColour (BrandColors::controlBg);
            g.fillRoundedRectangle (box.getCentreX() - 36.0f, box.getY() + 12.0f, 72.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::pureWhite);
            g.setFont (titleFont.withHeight (8.5f));
            g.drawText ("TWIN 2x12", static_cast<int> (box.getCentreX() - 36), static_cast<int> (box.getY() + 12), 72, 14, juce::Justification::centred);
        }
        else if (cabIdx == 2)
        {
            // British 2x12 Blue (Flat 2D Vox AC30 diamond & Alnico Blue cones)
            auto box = cabImgRect.reduced (14.0f, 36.0f).translated (0.0f, -6.0f);
            g.setColour (BrandColors::surfaceCard);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::amberRef.withAlpha (0.55f));
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::headerInsetBg);
            g.fillRoundedRectangle (grille, 3.0f);

            drawSpeakerFlat (grille.getX() + 44.0f, grille.getCentreY(), 37.0f, BrandColors::electricBlue.withAlpha (0.6f), BrandColors::electricBlue);
            drawSpeakerFlat (grille.getRight() - 44.0f, grille.getCentreY(), 37.0f, BrandColors::electricBlue.withAlpha (0.6f), BrandColors::electricBlue);

            g.setColour (BrandColors::amberRef.withAlpha (0.16f));
            for (float d = -grille.getHeight(); d < grille.getWidth() + grille.getHeight(); d += 14.0f)
            {
                g.drawLine (grille.getX() + d, grille.getY(), grille.getX() + d - grille.getHeight(), grille.getBottom(), 1.0f);
                g.drawLine (grille.getX() + d, grille.getY(), grille.getX() + d + grille.getHeight(), grille.getBottom(), 1.0f);
            }

            g.setColour (BrandColors::controlBg);
            g.fillRoundedRectangle (box.getCentreX() - 36.0f, box.getY() + 12.0f, 72.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::amberRef);
            g.setFont (titleFont.withHeight (8.5f));
            g.drawText ("AC30 BLUE", static_cast<int> (box.getCentreX() - 36), static_cast<int> (box.getY() + 12), 72, 14, juce::Justification::centred);
        }
        else
        {
            // Modern 4x12 G12T-75 (Flat 2D high-contrast 4x12 with Signal Orange trim)
            auto box = cabImgRect.reduced (22.0f, 18.0f).translated (0.0f, -8.0f);
            g.setColour (BrandColors::surfaceCard);
            g.fillRoundedRectangle (box, 5.0f);
            g.setColour (BrandColors::borderSubtle);
            g.drawRoundedRectangle (box, 5.0f, 1.0f);

            auto grille = box.reduced (9.0f);
            g.setColour (BrandColors::headerInsetBg);
            g.fillRoundedRectangle (grille, 3.0f);

            const float sx1 = grille.getX() + 41.0f;
            const float sx2 = grille.getRight() - 41.0f;
            const float sy1 = grille.getY() + 41.0f;
            const float sy2 = grille.getBottom() - 41.0f;
            drawSpeakerFlat (sx1, sy1, 33.0f, BrandColors::gridLineRef, BrandColors::controlBg.brighter (0.15f));
            drawSpeakerFlat (sx2, sy1, 33.0f, BrandColors::gridLineRef, BrandColors::controlBg.brighter (0.15f));
            drawSpeakerFlat (sx1, sy2, 33.0f, BrandColors::gridLineRef, BrandColors::controlBg.brighter (0.15f));
            drawSpeakerFlat (sx2, sy2, 33.0f, BrandColors::gridLineRef, BrandColors::controlBg.brighter (0.15f));

            g.setColour (BrandColors::signalOrange.withAlpha (0.70f));
            g.drawRoundedRectangle (grille, 3.0f, 1.0f);

            g.setColour (BrandColors::controlBg);
            g.fillRoundedRectangle (box.getCentreX() - 38.0f, grille.getCentreY() - 7.0f, 76.0f, 14.0f, 3.0f);
            g.setColour (BrandColors::pureWhite);
            g.setFont (titleFont.withHeight (8.0f));
            g.drawText ("4x12 G12T", static_cast<int> (box.getCentreX() - 38), static_cast<int> (grille.getCentreY() - 7), 76, 14, juce::Justification::centred);
        }

        if (! cabOn)
        {
            g.setColour (BrandColors::headerInsetBg.withAlpha (0.60f));
            g.fillRect (cabImgRect);
        }

        // Speaker cone target coordinates
        const float axis = static_cast<float> (micAxisSlider.getValue());
        const float dist = static_cast<float> (micDistSlider.getValue());
        const float coneCenterX = cabImgRect.getX() + (is2x12 ? 68.0f : 82.0f);
        const float coneCenterY = cabImgRect.getY() + (is2x12 ? 100.0f : 77.0f);
        const float coneRadius  = is2x12 ? 42.0f : 35.0f;

        // Cone guide ring (#38BDF8)
        g.setColour (BrandColors::electricBlue.withAlpha (isHoveringCab || isDraggingMic ? 0.65f : 0.35f));
        g.drawEllipse (coneCenterX - coneRadius, coneCenterY - coneRadius, coneRadius * 2.0f, coneRadius * 2.0f, 1.0f);
        g.drawLine (coneCenterX, coneCenterY, coneCenterX + coneRadius, coneCenterY, 1.2f);
        g.fillEllipse (coneCenterX - 2.5f, coneCenterY - 2.5f, 5.0f, 5.0f);

        const float aimX = coneCenterX + axis * coneRadius;
        const float aimY = coneCenterY;
        const float micX = aimX;
        const float micY = aimY + dist * 48.0f;

        // Target dot on cone (#F97316)
        g.setColour (BrandColors::signalOrange.withAlpha (0.25f));
        g.fillEllipse (aimX - 9.0f, aimY - 9.0f, 18.0f, 18.0f);
        g.setColour (BrandColors::signalOrange);
        g.fillEllipse (aimX - 3.0f, aimY - 3.0f, 6.0f, 6.0f);

        // Distance gap line & acoustic arcs
        if (dist > 0.04f)
        {
            g.setColour (BrandColors::electricBlue.withAlpha (0.75f));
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

        // Flat 2D Boom arm & microphone silhouette
        const float standBaseX = cabImgRect.getX() - 4.0f;
        const float standBaseY = cabImgRect.getBottom() - 26.0f;
        const float micScale   = 1.0f + dist * 0.22f;
        const float bodyLen    = 26.0f * micScale;
        const float angle      = std::atan2 (micY - standBaseY, micX - standBaseX);
        const float backX      = micX - std::cos (angle) * bodyLen;
        const float backY      = micY - std::sin (angle) * bodyLen;

        g.setColour (BrandColors::gridLineRef);
        g.drawLine (standBaseX, standBaseY, backX, backY, 2.4f);

        {
            juce::Graphics::ScopedSaveState ms (g);
            g.addTransform (juce::AffineTransform::rotation (angle, micX, micY));

            if (micIdx == 1) // Ribbon 121
            {
                g.setColour (BrandColors::mutedText);
                g.fillRoundedRectangle (micX - bodyLen, micY - 3.6f * micScale, bodyLen * 0.65f, 7.2f * micScale, 2.0f);
                g.setColour (BrandColors::pureWhite);
                g.fillRoundedRectangle (micX - bodyLen * 0.42f, micY - 4.8f * micScale, bodyLen * 0.42f, 9.6f * micScale, 2.5f);
            }
            else if (micIdx == 2) // Condenser 414
            {
                g.setColour (BrandColors::controlBg);
                g.fillRoundedRectangle (micX - bodyLen * 0.85f, micY - 6.0f * micScale, bodyLen * 0.85f, 12.0f * micScale, 2.0f);
                g.setColour (BrandColors::amberRef);
                g.drawRoundedRectangle (micX - bodyLen * 0.85f, micY - 6.0f * micScale, bodyLen * 0.85f, 12.0f * micScale, 2.0f, 1.0f);
            }
            else if (micIdx == 3) // Dynamic 421
            {
                g.setColour (BrandColors::controlBg);
                g.fillRoundedRectangle (micX - bodyLen, micY - 5.0f * micScale, bodyLen * 0.7f, 10.0f * micScale, 2.0f);
                g.setColour (BrandColors::mutedText);
                g.fillRoundedRectangle (micX - bodyLen * 0.35f, micY - 4.6f * micScale, bodyLen * 0.35f, 9.2f * micScale, 2.0f);
            }
            else // Dynamic 57
            {
                g.setColour (BrandColors::controlBg);
                g.fillRoundedRectangle (micX - bodyLen, micY - 3.6f * micScale, bodyLen * 0.72f, 7.2f * micScale, 2.0f);
                g.setColour (BrandColors::mutedText);
                g.fillRoundedRectangle (micX - bodyLen * 0.32f, micY - 4.2f * micScale, bodyLen * 0.32f, 8.4f * micScale, 2.0f);
            }

            g.setColour (BrandColors::signalOrange);
            g.fillEllipse (micX - 2.5f, micY - 2.5f, 5.0f, 5.0f);
        }

        // Drag hint pill
        const juce::String hintTxt = isSpanish ? "Arrastra el mic" : "Drag mic";
        g.setColour (BrandColors::headerInsetBg.withAlpha (0.85f));
        g.fillRoundedRectangle (cabImgRect.getRight() - 88.0f, cabImgRect.getY() + 6.0f, 82.0f, 17.0f, 4.0f);
        g.setColour (isHoveringCab || isDraggingMic ? BrandColors::electricBlue : BrandColors::mutedText);
        g.setFont (bodyFont.withHeight (9.5f));
        g.drawText (hintTxt, static_cast<int> (cabImgRect.getRight() - 88), static_cast<int> (cabImgRect.getY() + 6), 82, 17, juce::Justification::centred);

        // Bottom live telemetry HUD bar (#0D1017)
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
        g.setColour (BrandColors::headerInsetBg.withAlpha (0.94f));
        g.fillRect (hudBar);
        g.setColour (BrandColors::borderSubtle);
        g.drawHorizontalLine (static_cast<int> (hudBar.getY()), hudBar.getX(), hudBar.getRight());
        g.setColour (BrandColors::pureWhite);
        g.setFont (bodyFont.withHeight (10.5f));
        g.drawText (hudText, hudBar.toNearestInt(), juce::Justification::centred, false);
    }

    g.setColour (isHoveringCab || isDraggingMic ? BrandColors::electricBlue : BrandColors::borderSubtle);
    g.drawRoundedRectangle (cabImgRect, 6.0f, 1.0f);
}

void MCToneLabEditor::paint (juce::Graphics& g)
{
    // Main body background (#151A24)
    g.fillAll (BrandColors::charcoalBg);

    // Header Bar (#0D1017) separated by 1px #2B3548 border
    g.setColour (BrandColors::headerInsetBg);
    g.fillRect (0, 0, getWidth(), 79);
    g.setColour (BrandColors::borderSubtle);
    g.drawLine (0.0f, 79.5f, static_cast<float> (getWidth()), 79.5f, 1.0f);

    // Official flat 2D Don - Key Audio logo (assets/don-key-audio-logo.png)
    // Integrated background, generous negative space, NO border/box around it, NO deformation
    if (donKeyLogoImg.isValid())
    {
        g.drawImage (donKeyLogoImg, juce::Rectangle<float> (20.0f, 14.0f, 184.0f, 52.0f),
                     juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

    // Header text structure:
    // 1. Top line (Plugin Title): #F1F5F9 in Montserrat Bold
    // 2. Bottom line (Author): "By Manuel Camargo" in #F97316 in Inter SemiBold
    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (17.5f));
    g.drawText ("Don key Guitar Amp", 220, 17, 200, 24, juce::Justification::left);

    g.setColour (BrandColors::signalOrange);
    g.setFont (bodyFont.withHeight (12.0f).boldened());
    g.drawText ("By Manuel Camargo", 220, 42, 200, 18, juce::Justification::left);

    // Segmented Input/Output LED Meters in #0D1017 inset
    drawSegmentedMeter (g, 678, 14, "IN",  smoothedInDb);
    drawSegmentedMeter (g, 916, 14, "OUT", smoothedOutDb);

    // Gate status LED (#34D399 open / #FB7185 closed)
    g.setColour (gateOpen ? BrandColors::emeraldReady : BrandColors::coralPeak);
    g.fillEllipse (808.0f, 12.0f, 7.0f, 7.0f);

    // Flat 2D pedalboard rail (#0D1017 inset with #2B3548 1px rim)
    g.setColour (BrandColors::headerInsetBg);
    g.fillRoundedRectangle (22.0f, 194.0f, 688.0f, 16.0f, 4.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawRoundedRectangle (22.0f, 194.0f, 688.0f, 16.0f, 4.0f, 1.0f);

    // Tube Preamp / Power Amp Section
    drawTubeAmpChassis (g, juce::Rectangle<float> (16.0f, 324.0f, 700.0f, 168.0f));

    // Cab & Mic Panel (#151A24 + 1px #2B3548)
    juce::Rectangle<float> cabPanel (730.0f, 94.0f, 434.0f, 398.0f);
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (cabPanel, 8.0f);
    g.setColour ((currentPedagogyKey.startsWith ("cab_") || currentPedagogyKey.startsWith ("mic_"))
                     ? BrandColors::electricBlue
                     : BrandColors::borderSubtle);
    g.drawRoundedRectangle (cabPanel.reduced (0.5f), 8.0f, 1.0f);

    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (13.5f));
    g.drawText ("CABINET IR & MICROPHONE", 746, 106, 280, 22, juce::Justification::left);

    // Cabinet & Microphone Interactive Visualizer
    drawCabinetAndMic (g, juce::Rectangle<float> (746.0f, 142.0f, 224.0f, 224.0f));

    // Pedagogical Inspector Panel (#151A24 + 1px #2B3548)
    juce::Rectangle<float> pedPanel (16.0f, 506.0f, static_cast<float> (getWidth() - 32), 238.0f);
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (pedPanel, 8.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawRoundedRectangle (pedPanel.reduced (0.5f), 8.0f, 1.0f);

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
        g.setColour (active ? BrandColors::controlBg : BrandColors::headerInsetBg);
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (active ? BrandColors::signalOrange : BrandColors::borderSubtle);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);

        g.setColour (active ? BrandColors::pureWhite : BrandColors::mutedText);
        g.setFont (bodyFont.withHeight (9.5f).withExtraKerningFactor (0.10f));
        g.drawText (chain[i], pill.toNearestInt(), juce::Justification::centred);
        if (i < chain.size() - 1)
        {
            g.setColour (BrandColors::gridLineRef);
            g.drawText (juce::String::fromUTF8 ("→"), static_cast<int> (cx + 106), 520, 18, 24, juce::Justification::centred);
        }
        cx += 124.0f;
    }

    const auto& entry = PedagogyDatabase::get (currentPedagogyKey);
    const auto title      = isSpanish ? entry.titleEs : entry.titleEn;
    const auto emulating  = isSpanish ? entry.emulatingEs : entry.emulatingEn;
    const auto whatItDoes = isSpanish ? entry.whatItDoesEs : entry.whatItDoesEn;
    const auto proTip     = isSpanish ? entry.proTipEs : entry.proTipEn;

    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (17.0f));
    g.drawText (title, 30, 558, getWidth() - 60, 24, juce::Justification::left);

    g.setColour (BrandColors::electricBlue);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawText (emulating, 30, 584, getWidth() - 60, 20, juce::Justification::left);

    g.setColour (BrandColors::pureWhite.withAlpha (0.90f));
    g.setFont (bodyFont.withHeight (13.5f));
    g.drawFittedText (whatItDoes, 30, 612, getWidth() - 60, 72, juce::Justification::topLeft, 4);

    g.setColour (BrandColors::amberRef);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawFittedText ((isSpanish ? "Consejo: " : "Pro Tip: ") + proTip, 30, 690, getWidth() - 60, 40, juce::Justification::topLeft, 2);
}

void MCToneLabEditor::resized()
{
    presetBox.setBounds (434, 23, 224, 34);

    inGainSlider.setBounds (700, 10, 48, 48);
    inLabel.setBounds      (700, 58, 48, 14);

    gateSlider.setBounds (760, 10, 48, 48);
    gateLabel.setBounds  (760, 58, 48, 14);

    outGainSlider.setBounds (854, 10, 48, 48);
    outLabel.setBounds      (854, 58, 48, 14);

    langButton.setBounds    (956, 23, 74, 34);
    creditsButton.setBounds (1040, 23, 124, 34);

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
