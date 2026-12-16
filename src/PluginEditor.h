#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "pedagogy/PedagogyDatabase.h"
#include "ui/PedalCard.h"
#include "ui/CreditsOverlay.h"

class MCToneLabEditor : public juce::AudioProcessorEditor,
                        private juce::Timer
{
public:
    explicit MCToneLabEditor (MCToneLabProcessor&);
    ~MCToneLabEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override;
    void setPedagogyKey (const juce::String& key);
    void updateMicFromPoint (juce::Point<float> pos);
    void updateMicLabels();
    void updateAmpTheme();
    void drawSegmentedMeter (juce::Graphics& g, int x, int y, const juce::String& label, float db) const;
    void drawTubeAmpChassis (juce::Graphics& g, juce::Rectangle<float> ampPanel) const;
    void drawInputJack (juce::Graphics& g, float cx, float cy) const;
    void drawCabinetAndMic (juce::Graphics& g, juce::Rectangle<float> cabImgRect) const;

    MCToneLabProcessor& processor;
    mctonelab::StudioKnobLookAndFeel     knobLaf;
    mctonelab::AmpKnobLookAndFeel        ampKnobLaf;
    mctonelab::HardwareButtonLookAndFeel buttonLaf;
    mctonelab::StudioComboBoxLookAndFeel comboLaf;

    juce::Typeface::Ptr montserratTypeface;
    juce::Typeface::Ptr interTypeface;
    juce::Font titleFont { juce::FontOptions (16.0f) };
    juce::Font bodyFont  { juce::FontOptions (13.0f) };

    juce::Image donKeyLogoImg;
    juce::Image cabImg;

    // Header controls
    juce::ComboBox presetBox;
    juce::TextButton langButton { "ES / EN" };
    juce::TextButton creditsButton { juce::String::fromUTF8 ("Créditos") };
    juce::Slider inGainSlider, gateSlider, outGainSlider;
    juce::Label inLabel, gateLabel, outLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inAttach, gateAttach, outAttach;

    // 4 Photorealistic Pedal Cards
    std::unique_ptr<mctonelab::PedalCard> odCard, fuzzCard, chorusCard, delayCard;

    // Amp Controls
    juce::TextButton ampBypassBtn { "AMP ON" };
    juce::ComboBox ampVoicingBox;
    juce::Slider ampGainSlider, ampBassSlider, ampMidSlider, ampTrebleSlider, ampMasterSlider;
    juce::Label ampGainLbl, ampBassLbl, ampMidLbl, ampTrebleLbl, ampMasterLbl;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ampBypassAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampVoicingAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ampGainAttach, ampBassAttach, ampMidAttach, ampTrebleAttach, ampMasterAttach;

    // Cab & Mic Controls
    juce::TextButton cabBypassBtn { "CAB ON" };
    juce::ComboBox cabTypeBox, micTypeBox;
    juce::Slider micAxisSlider, micDistSlider;
    juce::Label micAxisLbl, micDistLbl;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> cabBypassAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> cabTypeAttach, micTypeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> micAxisAttach, micDistAttach;

    // Pedagogical state
    juce::String currentPedagogyKey { "welcome" };
    bool isSpanish = true;
    bool isDraggingMic = false;
    bool isHoveringCab = false;

    // Metering
    float smoothedInDb  = -60.0f;
    float smoothedOutDb = -60.0f;
    bool gateOpen = true;

    std::unique_ptr<mctonelab::CreditsOverlay> creditsOverlay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MCToneLabEditor)
};
