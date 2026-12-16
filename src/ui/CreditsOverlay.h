#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "PedalCard.h"

namespace mctonelab
{

class CreditsOverlay : public juce::Component
{
public:
    CreditsOverlay (const juce::Font& titleFontIn, const juce::Font& bodyFontIn)
        : titleFont (titleFontIn), bodyFont (bodyFontIn)
    {
        donKeyLogoImg = juce::ImageCache::getFromMemory (BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);
        badgeImg      = juce::ImageCache::getFromMemory (BinaryData::logo_camargo_jpg, BinaryData::logo_camargo_jpgSize);

        closeBtn.setButtonText ("Cerrar / Close");
        closeBtn.setLookAndFeel (&buttonLaf);
        closeBtn.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
        closeBtn.setColour (juce::TextButton::textColourOffId, BrandColors::electricBlue);
        closeBtn.onClick = [this] { setVisible (false); };
        addAndMakeVisible (closeBtn);
    }

    ~CreditsOverlay() override
    {
        closeBtn.setLookAndFeel (nullptr);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (BrandColors::headerInsetBg.withAlpha (0.90f));

        auto card = getLocalBounds().reduced (150, 75).toFloat();
        g.setColour (BrandColors::surfaceCard);
        g.fillRoundedRectangle (card, 8.0f);
        g.setColour (BrandColors::borderSubtle);
        g.drawRoundedRectangle (card, 8.0f, 1.0f);

        auto inner = card.reduced (36.0f);

        // Flat 2D Don - Key Audio logo with generous negative space and no border
        if (donKeyLogoImg.isValid())
        {
            auto dkArea = inner.removeFromTop (72.0f);
            g.drawImage (donKeyLogoImg, dkArea, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        }

        inner.removeFromTop (14.0f);

        if (badgeImg.isValid())
        {
            auto bArea = inner.removeFromTop (125.0f);
            g.drawImage (badgeImg, bArea, juce::RectanglePlacement::centred | juce::RectanglePlacement::onlyReduceInSize);
        }

        inner.removeFromTop (16.0f);

        g.setColour (BrandColors::pureWhite);
        g.setFont (titleFont.withHeight (20.0f));
        g.drawText (juce::String::fromUTF8 ("Don key Guitar Amp VST3 — By Manuel Camargo"), inner.removeFromTop (28.0f), juce::Justification::centred);

        g.setColour (BrandColors::electricBlue);
        g.setFont (bodyFont.withHeight (11.5f).withExtraKerningFactor (0.18f));
        g.drawText ("DON - KEY AUDIO  |  PEDAGOGICAL GUITAR SUITE", inner.removeFromTop (22.0f), juce::Justification::centred);

        inner.removeFromTop (12.0f);

        g.setColour (BrandColors::pureWhite);
        g.setFont (bodyFont.withHeight (13.5f));
        g.drawFittedText (
            juce::String::fromUTF8 (
                "Free & Open Source Guitar Pedalboard, Tube Preamp, Cabinet IR & Microphone Emulator for macOS (Universal arm64 + x86_64).\n\n"
                "Designed with a pedagogical mission: helping guitarists and engineers understand how classic pedals, cabinets, and microphones shape electric guitar tone.\n\n"
                "• Author & Concept: Manuel Camargo\n"
                "• Brand & Visual Identity: Don - Key Audio\n"
                "• License: GNU General Public License v3.0 (GPLv3)\n"
                "• GitHub: github.com/manueljcamargop/mc-tonelab-vst3"),
            inner.toNearestInt(), juce::Justification::centredTop, 10);
    }

    void resized() override
    {
        auto card = getLocalBounds().reduced (150, 75);
        closeBtn.setBounds (card.getCentreX() - 80, card.getBottom() - 48, 160, 32);
    }

private:
    juce::Font titleFont;
    juce::Font bodyFont;
    juce::Image donKeyLogoImg;
    juce::Image badgeImg;
    HardwareButtonLookAndFeel buttonLaf;
    juce::TextButton closeBtn;
};

} // namespace mctonelab
