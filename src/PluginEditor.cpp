#include "PluginEditor.h"
#include "BinaryData.h"

using namespace mctonelab;

MCToneLabEditor::MCToneLabEditor (MCToneLabProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (1180, 760);

    montserratTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize);
    interTypeface      = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);

    titleFont = juce::Font (juce::FontOptions (montserratTypeface).withHeight (16.0f));
    bodyFont  = juce::Font (juce::FontOptions (interTypeface).withHeight (13.0f));

    donKeyLogoImg = juce::ImageCache::getFromMemory (BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);
    cabImg        = juce::ImageCache::getFromMemory (BinaryData::cab_4x12_jpg, BinaryData::cab_4x12_jpgSize);

    // Header: Presets
    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::surfaceCard);
    presetBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    presetBox.setColour (juce::ComboBox::textColourId, BrandColors::pureWhite);
    presetBox.onChange = [this]
    {
        processor.setCurrentProgram (presetBox.getSelectedId() - 1);
    };
    addAndMakeVisible (presetBox);

    langButton.setColour (juce::TextButton::buttonColourId, BrandColors::surfaceSubtle);
    langButton.setColour (juce::TextButton::textColourOffId, BrandColors::electricBlue);
    langButton.onClick = [this]
    {
        isSpanish = ! isSpanish;
        langButton.setButtonText (isSpanish ? "ES / EN" : "EN / ES");
        repaint();
    };
    addAndMakeVisible (langButton);

    creditsButton.setColour (juce::TextButton::buttonColourId, BrandColors::signalOrange);
    creditsButton.setColour (juce::TextButton::textColourOffId, BrandColors::pureWhite);
    creditsButton.onClick = [this] { creditsOverlay->setVisible (true); };
    addAndMakeVisible (creditsButton);

    auto setupMiniKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& name, juce::Colour col, const juce::String& pedKey)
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
        l.setFont (bodyFont.withHeight (10.5f));
        l.setColour (juce::Label::textColourId, BrandColors::mutedText);
        addAndMakeVisible (l);
    };

    setupMiniKnob (inGainSlider,  inLabel,   "IN",   BrandColors::electricBlue, "welcome");
    setupMiniKnob (gateSlider,    gateLabel, "GATE", BrandColors::electricBlue, "gate");
    setupMiniKnob (outGainSlider, outLabel,  "OUT",  BrandColors::signalOrange, "welcome");

    inAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "inGain", inGainSlider);
    gateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "gateThresh", gateSlider);
    outAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "outGain", outGainSlider);

    // 4 Photorealistic Pedal Cards
    odCard = std::make_unique<PedalCard> (
        processor.apvts, "Green Screamer", "Emula: TS808 Overdrive",
        juce::ImageCache::getFromMemory (BinaryData::pedal_overdrive_jpg, BinaryData::pedal_overdrive_jpgSize),
        BrandColors::signalOrange, "odOn",
        juce::StringArray { "odDrive", "odTone", "odLevel" },
        juce::StringArray { "DRIVE", "TONE", "LEVEL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("od"); });
    addAndMakeVisible (*odCard);

    fuzzCard = std::make_unique<PedalCard> (
        processor.apvts, "Big Fuzz", "Emula: Big Muff Pi",
        juce::ImageCache::getFromMemory (BinaryData::pedal_fuzz_jpg, BinaryData::pedal_fuzz_jpgSize),
        BrandColors::signalOrange, "fuzzOn",
        juce::StringArray { "fuzzSustain", "fuzzTone", "fuzzVol" },
        juce::StringArray { "SUSTAIN", "TONE", "VOL" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("fuzz"); });
    addAndMakeVisible (*fuzzCard);

    chorusCard = std::make_unique<PedalCard> (
        processor.apvts, "Analog Chorus", "Emula: Boss CE-2",
        juce::ImageCache::getFromMemory (BinaryData::pedal_chorus_jpg, BinaryData::pedal_chorus_jpgSize),
        BrandColors::electricBlue, "chorusOn",
        juce::StringArray { "chorusRate", "chorusDepth", "chorusMix" },
        juce::StringArray { "RATE", "DEPTH", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("chorus"); });
    addAndMakeVisible (*chorusCard);

    delayCard = std::make_unique<PedalCard> (
        processor.apvts, "Tape Echo", "Emula: Roland RE-201",
        juce::ImageCache::getFromMemory (BinaryData::pedal_delay_jpg, BinaryData::pedal_delay_jpgSize),
        BrandColors::signalOrange, "delayOn",
        juce::StringArray { "delayTime", "delayFeedback", "delayMix" },
        juce::StringArray { "TIME", "F.BACK", "MIX" },
        titleFont, bodyFont,
        [this] { setPedagogyKey ("delay"); });
    addAndMakeVisible (*delayCard);

    // Amp Section
    ampBypassBtn.setClickingTogglesState (true);
    ampBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::charcoalBg);
    ampBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
    ampBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
    ampBypassBtn.onClick = [this] { setPedagogyKey ("amp"); };
    addAndMakeVisible (ampBypassBtn);
    ampBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "ampOn", ampBypassBtn);

    ampVoicingBox.addItem ("Clean (US)", 1);
    ampVoicingBox.addItem ("Crunch (UK)", 2);
    ampVoicingBox.addItem ("Lead (Hi-Gain)", 3);
    ampVoicingBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::charcoalBg);
    ampVoicingBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    ampVoicingBox.onChange = [this] { setPedagogyKey ("amp"); };
    addAndMakeVisible (ampVoicingBox);
    ampVoicingAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "ampVoicing", ampVoicingBox);

    setupMiniKnob (ampGainSlider,   ampGainLbl,   "GAIN",   BrandColors::signalOrange, "amp");
    setupMiniKnob (ampBassSlider,   ampBassLbl,   "BASS",   BrandColors::electricBlue, "amp");
    setupMiniKnob (ampMidSlider,    ampMidLbl,    "MID",    BrandColors::electricBlue, "amp");
    setupMiniKnob (ampTrebleSlider, ampTrebleLbl, "TREBLE", BrandColors::electricBlue, "amp");
    setupMiniKnob (ampMasterSlider, ampMasterLbl, "MASTER", BrandColors::signalOrange, "amp");

    ampGainAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampGain", ampGainSlider);
    ampBassAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampBass", ampBassSlider);
    ampMidAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampMid", ampMidSlider);
    ampTrebleAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampTreble", ampTrebleSlider);
    ampMasterAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "ampMaster", ampMasterSlider);

    // Cab & Mic Section
    cabBypassBtn.setClickingTogglesState (true);
    cabBypassBtn.setColour (juce::TextButton::buttonColourId, BrandColors::charcoalBg);
    cabBypassBtn.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
    cabBypassBtn.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
    addAndMakeVisible (cabBypassBtn);
    cabBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (processor.apvts, "cabOn", cabBypassBtn);

    cabTypeBox.addItem ("British 4x12 V30 (Marshall)", 1);
    cabTypeBox.addItem ("American 2x12 Twin (Fender)", 2);
    cabTypeBox.addItem ("British 2x12 Blue (Vox AC30)", 3);
    cabTypeBox.addItem ("Modern 4x12 G12T-75", 4);
    cabTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::charcoalBg);
    cabTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    cabTypeBox.onChange = [this]
    {
        setPedagogyKey ("cab_" + juce::String (cabTypeBox.getSelectedId() - 1));
    };
    addAndMakeVisible (cabTypeBox);
    cabTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "cabType", cabTypeBox);

    micTypeBox.addItem ("Dynamic 57 (Shure SM57)", 1);
    micTypeBox.addItem ("Ribbon 121 (Royer R-121)", 2);
    micTypeBox.addItem ("Condenser 414 (AKG C414)", 3);
    micTypeBox.addItem ("Dynamic 421 (MD 421)", 4);
    micTypeBox.setColour (juce::ComboBox::backgroundColourId, BrandColors::charcoalBg);
    micTypeBox.setColour (juce::ComboBox::outlineColourId, BrandColors::borderSubtle);
    micTypeBox.onChange = [this]
    {
        setPedagogyKey ("mic_" + juce::String (micTypeBox.getSelectedId() - 1));
    };
    addAndMakeVisible (micTypeBox);
    micTypeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (processor.apvts, "micType", micTypeBox);

    setupMiniKnob (micAxisSlider, micAxisLbl, "AXIS (CTR-EDGE)", BrandColors::electricBlue, "mic_placement");
    setupMiniKnob (micDistSlider, micDistLbl, "DIST (CLS-ROOM)", BrandColors::electricBlue, "mic_placement");
    micAxisAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "micAxis", micAxisSlider);
    micDistAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, "micDistance", micDistSlider);

    creditsOverlay = std::make_unique<CreditsOverlay> (titleFont, bodyFont);
    addChildComponent (*creditsOverlay);

    startTimerHz (24);
}

MCToneLabEditor::~MCToneLabEditor()
{
    stopTimer();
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
    smoothedInDb  = smoothedInDb * 0.7f + processor.inputLevelDb.load() * 0.3f;
    smoothedOutDb = smoothedOutDb * 0.7f + processor.outputLevelDb.load() * 0.3f;
    gateOpen      = processor.gateIsOpen.load();
    repaint (0, 0, getWidth(), 86);
}

void MCToneLabEditor::paint (juce::Graphics& g)
{
    g.fillAll (BrandColors::charcoalBg);

    // Header Bar (flat matte with generous negative space)
    g.setColour (BrandColors::surfaceCard);
    g.fillRect (0, 0, getWidth(), 82);
    g.setColour (BrandColors::borderSubtle);
    g.drawLine (0.0f, 82.0f, static_cast<float> (getWidth()), 82.0f, 1.0f);

    // Official flat 2D Don - Key Audio logo with negative space
    if (donKeyLogoImg.isValid())
    {
        g.drawImage (donKeyLogoImg, juce::Rectangle<float> (20.0f, 16.0f, 196.0f, 50.0f),
                     juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
    }

    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (17.0f));
    g.drawText ("MC ToneLab", 232, 16, 170, 22, juce::Justification::left);

    g.setColour (BrandColors::electricBlue);
    g.setFont (bodyFont.withHeight (11.0f).withExtraKerningFactor (0.14f));
    g.drawText ("BY MANUEL CAMARGO", 232, 42, 200, 16, juce::Justification::left);

    // Input/Output Level Bars
    auto drawMeter = [&] (int x, const juce::String& label, float db)
    {
        g.setColour (BrandColors::charcoalBg);
        g.fillRoundedRectangle (static_cast<float> (x), 14.0f, 10.0f, 52.0f, 2.0f);
        float norm = juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 60.0f);
        g.setColour (norm > 0.85f ? BrandColors::signalOrange : BrandColors::electricBlue);
        float h = norm * 48.0f;
        g.fillRoundedRectangle (static_cast<float> (x + 2), 64.0f - h, 6.0f, h, 1.5f);
        g.setColour (BrandColors::mutedText);
        g.setFont (bodyFont.withHeight (9.5f));
        g.drawText (label, x - 5, 67, 20, 12, juce::Justification::centred);
    };
    drawMeter (664, "IN", smoothedInDb);
    drawMeter (922, "OUT", smoothedOutDb);

    // Gate LED
    g.setColour (gateOpen ? BrandColors::electricBlue : BrandColors::signalOrange);
    g.fillEllipse (756.0f, 12.0f, 7.0f, 7.0f);

    // Amp Panel Background
    juce::Rectangle<float> ampPanel (16.0f, 326.0f, 700.0f, 165.0f);
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (ampPanel, 8.0f);
    g.setColour (currentPedagogyKey == "amp" ? BrandColors::signalOrange : BrandColors::borderSubtle);
    g.drawRoundedRectangle (ampPanel, 8.0f, 1.0f);
    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (13.5f));
    g.drawText ("TUBE PREAMP / POWER AMP", 30, 336, 280, 20, juce::Justification::left);

    // Cab & Mic Panel Background
    juce::Rectangle<float> cabPanel (730.0f, 96.0f, 434.0f, 395.0f);
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (cabPanel, 8.0f);
    g.setColour ((currentPedagogyKey.startsWith ("cab_") || currentPedagogyKey.startsWith ("mic_"))
                     ? BrandColors::electricBlue
                     : BrandColors::borderSubtle);
    g.drawRoundedRectangle (cabPanel, 8.0f, 1.0f);

    g.setColour (BrandColors::pureWhite);
    g.setFont (titleFont.withHeight (13.5f));
    g.drawText ("CABINET IR & MICROPHONE", 746, 106, 280, 20, juce::Justification::left);

    // Photorealistic Cabinet Image + Interactive Mic Position Crosshair
    juce::Rectangle<float> cabImgRect (746.0f, 140.0f, 220.0f, 220.0f);
    if (cabImg.isValid())
    {
        juce::Graphics::ScopedSaveState ss (g);
        juce::Path p;
        p.addRoundedRectangle (cabImgRect, 6.0f);
        g.reduceClipRegion (p);
        g.setOpacity (cabBypassBtn.getToggleState() ? 0.90f : 0.30f);
        g.drawImage (cabImg, cabImgRect, juce::RectanglePlacement::centred);
    }

    const float axis = static_cast<float> (micAxisSlider.getValue());
    const float dist = static_cast<float> (micDistSlider.getValue());
    const float coneCenterX = cabImgRect.getX() + cabImgRect.getWidth() * 0.33f;
    const float coneCenterY = cabImgRect.getY() + cabImgRect.getHeight() * 0.33f;
    const float micX = coneCenterX + axis * 32.0f;
    const float micY = coneCenterY + dist * 16.0f;
    const float micR = 9.0f + dist * 6.0f;

    g.setColour (BrandColors::electricBlue);
    g.drawEllipse (micX - micR, micY - micR, micR * 2.0f, micR * 2.0f, 1.5f);
    g.setColour (BrandColors::signalOrange);
    g.fillEllipse (micX - 3.0f, micY - 3.0f, 6.0f, 6.0f);

    // Pedagogical Inspector Panel (Bottom)
    juce::Rectangle<float> pedPanel (16.0f, 504.0f, static_cast<float> (getWidth() - 32), 240.0f);
    g.setColour (BrandColors::surfaceCard);
    g.fillRoundedRectangle (pedPanel, 8.0f);
    g.setColour (BrandColors::borderSubtle);
    g.drawRoundedRectangle (pedPanel, 8.0f, 1.0f);

    // Signal Chain Flow Strip
    const juce::StringArray chain { "GUITAR", "GATE", "OVERDRIVE", "FUZZ", "TUBE AMP", "CHORUS", "TAPE ECHO", "CABINET IR", "MICROPHONE" };
    float cx = 30.0f;
    for (int i = 0; i < chain.size(); ++i)
    {
        bool active = (i == 1 && currentPedagogyKey == "gate")
                   || (i == 2 && currentPedagogyKey == "od")
                   || (i == 3 && currentPedagogyKey == "fuzz")
                   || (i == 4 && currentPedagogyKey == "amp")
                   || (i == 5 && currentPedagogyKey == "chorus")
                   || (i == 6 && currentPedagogyKey == "delay")
                   || (i == 7 && currentPedagogyKey.startsWith ("cab_"))
                   || (i == 8 && currentPedagogyKey.startsWith ("mic_"));

        g.setColour (active ? BrandColors::signalOrange : BrandColors::charcoalBg);
        g.fillRoundedRectangle (cx, 518.0f, 106.0f, 24.0f, 4.0f);
        g.setColour (active ? BrandColors::pureWhite : BrandColors::mutedText);
        g.setFont (bodyFont.withHeight (10.0f).withExtraKerningFactor (0.06f));
        g.drawText (chain[i], static_cast<int> (cx), 518, 106, 24, juce::Justification::centred);
        if (i < chain.size() - 1)
        {
            g.setColour (BrandColors::borderSubtle.brighter (0.5f));
            g.drawText ("->", static_cast<int> (cx + 106), 518, 18, 24, juce::Justification::centred);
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
    g.drawText (title, 30, 554, getWidth() - 60, 24, juce::Justification::left);

    g.setColour (BrandColors::electricBlue);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawText (emulating, 30, 580, getWidth() - 60, 20, juce::Justification::left);

    g.setColour (BrandColors::pureWhite.withAlpha (0.90f));
    g.setFont (bodyFont.withHeight (13.5f));
    g.drawFittedText (whatItDoes, 30, 608, getWidth() - 60, 74, juce::Justification::topLeft, 4);

    g.setColour (BrandColors::signalOrange);
    g.setFont (bodyFont.withHeight (13.0f));
    g.drawFittedText ((isSpanish ? "Consejo: " : "Pro Tip: ") + proTip, 30, 688, getWidth() - 60, 40, juce::Justification::topLeft, 2);
}

void MCToneLabEditor::resized()
{
    presetBox.setBounds (434, 24, 210, 32);

    inGainSlider.setBounds (682, 10, 48, 48);
    inLabel.setBounds (682, 58, 48, 14);

    gateSlider.setBounds (744, 10, 48, 48);
    gateLabel.setBounds (744, 58, 48, 14);

    outGainSlider.setBounds (858, 10, 48, 48);
    outLabel.setBounds (858, 58, 48, 14);

    langButton.setBounds (956, 24, 72, 32);
    creditsButton.setBounds (1038, 24, 126, 32);

    const int cardW = 166;
    const int cardH = 216;
    const int cardY = 96;
    odCard->setBounds     (16,                    cardY, cardW, cardH);
    fuzzCard->setBounds   (16 + (cardW + 12),     cardY, cardW, cardH);
    chorusCard->setBounds (16 + (cardW + 12) * 2, cardY, cardW, cardH);
    delayCard->setBounds  (16 + (cardW + 12) * 3, cardY, cardW, cardH);

    ampBypassBtn.setBounds (618, 334, 84, 26);
    ampVoicingBox.setBounds (28, 372, 160, 30);

    auto layoutAmpKnob = [] (juce::Slider& s, juce::Label& l, int x)
    {
        s.setBounds (x, 372, 78, 72);
        l.setBounds (x, 446, 78, 18);
    };
    layoutAmpKnob (ampGainSlider,   ampGainLbl,   208);
    layoutAmpKnob (ampBassSlider,   ampBassLbl,   304);
    layoutAmpKnob (ampMidSlider,    ampMidLbl,    400);
    layoutAmpKnob (ampTrebleSlider, ampTrebleLbl, 496);
    layoutAmpKnob (ampMasterSlider, ampMasterLbl, 592);

    cabBypassBtn.setBounds (1062, 104, 86, 26);
    cabTypeBox.setBounds (746, 374, 220, 30);
    micTypeBox.setBounds (746, 414, 220, 30);

    micAxisSlider.setBounds (994, 152, 140, 86);
    micAxisLbl.setBounds    (984, 240, 160, 18);

    micDistSlider.setBounds (994, 278, 140, 86);
    micDistLbl.setBounds    (984, 366, 160, 18);

    if (creditsOverlay != nullptr)
        creditsOverlay->setBounds (getLocalBounds());
}
