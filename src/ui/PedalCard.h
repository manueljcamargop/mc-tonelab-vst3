#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>

namespace mctonelab
{

namespace BrandColors
{
    inline const juce::Colour charcoalBg     { 0xff12141a }; // Carbón Estudio
    inline const juce::Colour surfaceCard    { 0xff181b23 };
    inline const juce::Colour surfaceSubtle  { 0xff222631 };
    inline const juce::Colour signalOrange   { 0xfff97316 }; // Naranja Señal
    inline const juce::Colour electricBlue   { 0xff38bdf8 }; // Azul Eléctrico
    inline const juce::Colour pureWhite      { 0xffffffff }; // Blanco Puro
    inline const juce::Colour mutedText      { 0xff9ca3af };
    inline const juce::Colour borderSubtle   { 0xff262b36 };
}

class StudioKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (4.0f);
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        auto centre = bounds.getCentre();

        // Flat minimal track
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (BrandColors::surfaceSubtle);
        g.strokePath (bgArc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        juce::Path valArc;
        valArc.addCentredArc (centre.x, centre.y, radius - 2.0f, radius - 2.0f, 0.0f, rotaryStartAngle, toAngle, true);
        g.setColour (accent);
        g.strokePath (valArc, juce::PathStrokeType (2.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Flat matte cap
        auto capR = radius * 0.66f;
        g.setColour (juce::Colour (0xff1c2029));
        g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (BrandColors::borderSubtle);
        g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Crisp pointer line
        juce::Path pointer;
        auto pLen = capR * 0.78f;
        pointer.addRoundedRectangle (-1.2f, -pLen, 2.4f, pLen * 0.55f, 1.0f);
        pointer.applyTransform (juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y));
        g.setColour (BrandColors::pureWhite);
        g.fillPath (pointer);
    }
};

class PedalCard : public juce::Component
{
public:
    PedalCard (juce::AudioProcessorValueTreeState& apvts,
               const juce::String& title,
               const juce::String& subtitle,
               const juce::Image& bgImage,
               juce::Colour accentColour,
               const juce::String& bypassParamId,
               const juce::StringArray& knobParamIds,
               const juce::StringArray& knobLabels,
               const juce::Font& titleFontIn,
               const juce::Font& bodyFontIn,
               std::function<void()> onInspect)
        : pedalTitle (title),
          pedalSubtitle (subtitle),
          image (bgImage),
          accent (accentColour),
          titleFont (titleFontIn),
          bodyFont (bodyFontIn),
          inspectCallback (std::move (onInspect))
    {
        bypassButton.setClickingTogglesState (true);
        bypassButton.setButtonText ("ON / BYPASS");
        bypassButton.setColour (juce::TextButton::buttonColourId, BrandColors::charcoalBg);
        bypassButton.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
        bypassButton.setColour (juce::TextButton::textColourOffId, BrandColors::mutedText);
        bypassButton.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
        addAndMakeVisible (bypassButton);
        bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, bypassParamId, bypassButton);

        infoButton.setButtonText ("?");
        infoButton.setTooltip ("Ver explicación pedagógica");
        infoButton.setColour (juce::TextButton::buttonColourId, BrandColors::surfaceSubtle);
        infoButton.setColour (juce::TextButton::textColourOffId, BrandColors::electricBlue);
        infoButton.onClick = [this] { if (inspectCallback) inspectCallback(); };
        addAndMakeVisible (infoButton);

        for (int i = 0; i < 3 && i < knobParamIds.size(); ++i)
        {
            auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            s->setLookAndFeel (&knobLaf);
            s->setColour (juce::Slider::rotarySliderFillColourId, accent);
            s->setPopupDisplayEnabled (true, true, this);
            addAndMakeVisible (*s);

            auto l = std::make_unique<juce::Label> ("", knobLabels[i]);
            l->setJustificationType (juce::Justification::centred);
            l->setFont (bodyFont.withHeight (10.5f));
            l->setColour (juce::Label::textColourId, BrandColors::pureWhite);
            addAndMakeVisible (*l);

            knobAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, knobParamIds[i], *s));
            knobs.push_back (std::move (s));
            labels.push_back (std::move (l));
        }
    }

    ~PedalCard() override
    {
        for (auto& k : knobs)
            k->setLookAndFeel (nullptr);
    }

    void mouseEnter (const juce::MouseEvent&) override
    {
        isHovered = true;
        repaint();
        if (inspectCallback) inspectCallback();
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        isHovered = false;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const bool isOn = bypassButton.getToggleState();

        g.setColour (BrandColors::surfaceCard);
        g.fillRoundedRectangle (b, 8.0f);

        if (image.isValid())
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addRoundedRectangle (b.reduced (1.0f), 7.5f);
            g.reduceClipRegion (clip);

            g.setOpacity (isOn ? 0.72f : 0.25f);
            g.drawImage (image, b, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);

            juce::ColourGradient grad (juce::Colour (0xe012141a), b.getCentreX(), b.getY(),
                                       juce::Colour (0xc812141a), b.getCentreX(), b.getBottom(), false);
            grad.addColour (0.5, juce::Colour (0x6012141a));
            g.setGradientFill (grad);
            g.fillRect (b);
        }

        // Minimal 1px border
        g.setColour (isHovered ? BrandColors::electricBlue : (isOn ? BrandColors::signalOrange.withAlpha (0.75f) : BrandColors::borderSubtle));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (BrandColors::pureWhite);
        g.setFont (titleFont.withHeight (14.0f));
        g.drawText (pedalTitle, 12, 10, getWidth() - 42, 18, juce::Justification::left);

        g.setColour (BrandColors::electricBlue);
        g.setFont (bodyFont.withHeight (10.5f));
        g.drawText (pedalSubtitle, 12, 28, getWidth() - 42, 14, juce::Justification::left);

        // Minimal flat LED dot
        auto ledBounds = juce::Rectangle<float> (b.getCentreX() - 4.0f, b.getBottom() - 44.0f, 8.0f, 8.0f);
        g.setColour (isOn ? BrandColors::signalOrange : BrandColors::surfaceSubtle);
        g.fillEllipse (ledBounds);
    }

    void resized() override
    {
        infoButton.setBounds (getWidth() - 30, 10, 20, 20);

        const int knobY = 50;
        const int knobW = (getWidth() - 16) / 3;
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            const int x = 8 + static_cast<int> (i) * knobW;
            knobs[i]->setBounds (x, knobY, knobW, 54);
            labels[i]->setBounds (x, knobY + 54, knobW, 16);
        }

        bypassButton.setBounds (14, getHeight() - 32, getWidth() - 28, 22);
    }

private:
    juce::String pedalTitle;
    juce::String pedalSubtitle;
    juce::Image image;
    juce::Colour accent;
    juce::Font titleFont;
    juce::Font bodyFont;
    std::function<void()> inspectCallback;
    bool isHovered = false;

    StudioKnobLookAndFeel knobLaf;
    juce::TextButton bypassButton;
    juce::TextButton infoButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> knobAttachments;
};

} // namespace mctonelab
