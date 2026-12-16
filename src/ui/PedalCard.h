#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <cmath>

namespace mctonelab
{

/** Don - Key Audio — Slate Navy Studio flat 2D palette. */
namespace BrandColors
{
    inline const juce::Colour headerInsetBg  { 0xff0d1017 }; // #0D1017 Cabecera e insets profundos
    inline const juce::Colour charcoalBg     { 0xff151a24 }; // #151A24 Fondo del cuerpo principal
    inline const juce::Colour surfaceCard    { 0xff151a24 }; // #151A24 Paneles principales
    inline const juce::Colour controlBg      { 0xff1d2432 }; // #1D2432 Botones, selectores, dials
    inline const juce::Colour surfaceSubtle  { 0xff1d2432 }; // #1D2432
    inline const juce::Colour borderSubtle   { 0xff2b3548 }; // #2B3548 Bordes y separadores 1 px
    inline const juce::Colour gridLineSub    { 0xff1f2737 }; // #1F2737 Cuadrícula / ref secundaria
    inline const juce::Colour gridLineRef    { 0xff374357 }; // #374357 Cuadrícula / ref secundaria
    inline const juce::Colour pureWhite      { 0xfff1f5f9 }; // #F1F5F9 Texto principal
    inline const juce::Colour mutedText      { 0xff94a3b8 }; // #94A3B8 Texto secundario
    inline const juce::Colour signalOrange   { 0xfff97316 }; // #F97316 Naranja Señal
    inline const juce::Colour electricBlue   { 0xff38bdf8 }; // #38BDF8 Azul Eléctrico / Cian
    inline const juce::Colour amberRef       { 0xfffbbf24 }; // #FBBF24 Ámbar
    inline const juce::Colour emeraldReady   { 0xff34d399 }; // #34D399 Esmeralda
    inline const juce::Colour coralPeak      { 0xfffb7185 }; // #FB7185 Rosa / Coral
}

/** Flat 2D minimalist studio rotary dial (#1D2432 body, #2B3548 1px rim, #0D1017 track). */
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

        const float arcRadius = radius - 2.5f;
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (BrandColors::headerInsetBg);
        g.strokePath (bgArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (sliderPos > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc (centre.x, centre.y, arcRadius, arcRadius, 0.0f, rotaryStartAngle, toAngle, true);
            g.setColour (accent);
            g.strokePath (valArc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        const float capR = radius * 0.66f;
        g.setColour (BrandColors::controlBg);
        g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (BrandColors::borderSubtle);
        g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        juce::Path pointer;
        const float pLen = capR * 0.84f;
        pointer.addRoundedRectangle (-1.2f, -pLen, 2.4f, pLen * 0.52f, 1.0f);
        pointer.applyTransform (juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y));
        g.setColour (accent);
        g.fillPath (pointer);
    }
};

/** Flat 2D amp dial adapting accent across Clean (#38BDF8), Crunch (#FBBF24), and Lead (#F97316). */
class AmpKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setVoicingStyle (int style) noexcept { voicingStyle = juce::jlimit (0, 2, style); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        auto centre = bounds.getCentre();
        auto toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        const juce::Colour accent = (voicingStyle == 0) ? BrandColors::electricBlue
                                  : (voicingStyle == 1) ? BrandColors::amberRef
                                                        : BrandColors::signalOrange;

        // Clean 0..10 scale ticks & numbers
        const float tickOuter = radius - 1.0f;
        const float tickInner = radius - 4.5f;
        const float numRadius = radius - 9.5f;
        g.setFont (juce::Font (juce::FontOptions (8.5f, juce::Font::bold)));

        for (int i = 0; i <= 10; ++i)
        {
            const float norm = static_cast<float> (i) / 10.0f;
            const float ang = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
            const float sinA = std::sin (ang);
            const float cosA = -std::cos (ang);

            const bool major = (i % 2 == 0);
            const float r0 = major ? tickInner : (tickInner + 1.5f);
            g.setColour (major ? BrandColors::gridLineRef : BrandColors::borderSubtle);
            g.drawLine (centre.x + sinA * r0, centre.y + cosA * r0,
                        centre.x + sinA * tickOuter, centre.y + cosA * tickOuter,
                        major ? 1.2f : 0.8f);

            if (major)
            {
                const float nx = centre.x + sinA * numRadius;
                const float ny = centre.y + cosA * numRadius;
                g.setColour (BrandColors::mutedText);
                g.drawText (juce::String (i),
                            juce::Rectangle<float> (nx - 8.0f, ny - 5.5f, 16.0f, 11.0f),
                            juce::Justification::centred, false);
            }
        }

        // Value arc
        const float arcR = radius * 0.54f;
        juce::Path bgArc;
        bgArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (BrandColors::headerInsetBg);
        g.strokePath (bgArc, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (sliderPos > 0.005f)
        {
            juce::Path valArc;
            valArc.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStartAngle, toAngle, true);
            g.setColour (accent);
            g.strokePath (valArc, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Flat 2D dial body
        const float capR = radius * 0.44f;
        g.setColour (BrandColors::controlBg);
        g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (BrandColors::borderSubtle);
        g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        juce::Path pointer;
        pointer.addRoundedRectangle (-1.2f, -capR * 0.86f, 2.4f, capR * 0.54f, 0.8f);
        pointer.applyTransform (juce::AffineTransform::rotation (toAngle).translated (centre.x, centre.y));
        g.setColour (accent);
        g.fillPath (pointer);
    }

private:
    int voicingStyle = 1;
};

/** Flat 2D button LookAndFeel (#1D2432 base, #2B3548 1px border, #F97316 active). */
class HardwareButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto b = button.getLocalBounds().toFloat().reduced (0.5f);
        const bool isOn = button.getToggleState();

        juce::Colour fill = isOn ? button.findColour (juce::TextButton::buttonOnColourId) : backgroundColour;
        if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter (0.08f);
        if (shouldDrawButtonAsDown)
            fill = fill.darker (0.08f);

        g.setColour (fill);
        g.fillRoundedRectangle (b, 5.0f);

        g.setColour (isOn ? fill.brighter (0.20f) : BrandColors::borderSubtle);
        g.drawRoundedRectangle (b, 5.0f, 1.0f);
    }
};

/** Flat 2D ComboBox LookAndFeel (#1D2432 fill, 1px #2B3548 border). */
class StudioComboBoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        auto b = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
        g.setColour (BrandColors::controlBg);
        g.fillRoundedRectangle (b, 5.0f);

        g.setColour (box.hasKeyboardFocus (true) ? BrandColors::electricBlue : BrandColors::borderSubtle);
        g.drawRoundedRectangle (b, 5.0f, 1.0f);

        const float arrowX = static_cast<float> (width) - 18.0f;
        const float arrowY = static_cast<float> (height) * 0.5f - 2.0f;
        juce::Path arrow;
        arrow.addTriangle (arrowX, arrowY, arrowX + 8.0f, arrowY, arrowX + 4.0f, arrowY + 5.0f);
        g.setColour (BrandColors::mutedText);
        g.fillPath (arrow);
    }
};

class PedalCard : public juce::Component
{
public:
    PedalCard (juce::AudioProcessorValueTreeState& apvts,
               const juce::String& title,
               const juce::String& subtitle,
               const juce::Image& bgImage,
               juce::Colour enclosureTintIn,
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
          enclosureTint (enclosureTintIn),
          accent (accentColour),
          titleFont (titleFontIn),
          bodyFont (bodyFontIn),
          inspectCallback (std::move (onInspect))
    {
        bypassButton.setClickingTogglesState (true);
        bypassButton.setButtonText ("ON / BYPASS");
        bypassButton.setLookAndFeel (&buttonLaf);
        bypassButton.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
        bypassButton.setColour (juce::TextButton::buttonOnColourId, BrandColors::signalOrange);
        bypassButton.setColour (juce::TextButton::textColourOffId, BrandColors::mutedText);
        bypassButton.setColour (juce::TextButton::textColourOnId, BrandColors::pureWhite);
        bypassButton.onClick = [this] { repaint(); if (inspectCallback) inspectCallback(); };
        addAndMakeVisible (bypassButton);
        bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, bypassParamId, bypassButton);

        infoButton.setButtonText ("?");
        infoButton.setTooltip (juce::String::fromUTF8 ("Ver explicación pedagógica"));
        infoButton.setLookAndFeel (&buttonLaf);
        infoButton.setColour (juce::TextButton::buttonColourId, BrandColors::controlBg);
        infoButton.setColour (juce::TextButton::textColourOffId, BrandColors::electricBlue);
        infoButton.onClick = [this] { if (inspectCallback) inspectCallback(); };
        addAndMakeVisible (infoButton);

        for (int i = 0; i < 3 && i < knobParamIds.size(); ++i)
        {
            auto s = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
            s->setLookAndFeel (&knobLaf);
            s->setColour (juce::Slider::rotarySliderFillColourId, accent);
            s->setPopupDisplayEnabled (true, true, this);
            s->onDragStart = [this] { if (inspectCallback) inspectCallback(); };
            addAndMakeVisible (*s);

            auto l = std::make_unique<juce::Label> ("", knobLabels[i]);
            l->setJustificationType (juce::Justification::centred);
            l->setFont (bodyFont.withHeight (9.5f).withExtraKerningFactor (0.12f));
            l->setColour (juce::Label::textColourId, BrandColors::pureWhite);
            addAndMakeVisible (*l);

            knobAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, knobParamIds[i], *s));
            knobs.push_back (std::move (s));
            labels.push_back (std::move (l));
        }
    }

    ~PedalCard() override
    {
        bypassButton.setLookAndFeel (nullptr);
        infoButton.setLookAndFeel (nullptr);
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

        // Flat 2D Slate Navy panel base
        g.setColour (BrandColors::surfaceCard);
        g.fillRoundedRectangle (b, 8.0f);

        if (image.isValid())
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addRoundedRectangle (b.reduced (1.0f), 7.0f);
            g.reduceClipRegion (clip);

            g.setOpacity (isOn ? 0.72f : 0.40f);
            g.drawImage (image, b, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);

            // Clean flat-friendly Slate Navy + enclosure tint wash
            g.setColour (enclosureTint.withAlpha (isOn ? 0.24f : 0.36f));
            g.fillRect (b);

            juce::ColourGradient legibility (BrandColors::headerInsetBg.withAlpha (0.78f), b.getCentreX(), b.getY(),
                                             BrandColors::headerInsetBg.withAlpha (0.85f), b.getCentreX(), b.getBottom(), false);
            legibility.addColour (0.50, BrandColors::headerInsetBg.withAlpha (0.12f));
            g.setGradientFill (legibility);
            g.fillRect (b);
        }

        // Crisp 1px border (#2B3548 default, #F97316 when active, #38BDF8 when hovered)
        g.setColour (isHovered ? BrandColors::electricBlue
                               : (isOn ? BrandColors::signalOrange : BrandColors::borderSubtle));
        g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);

        g.setColour (BrandColors::pureWhite);
        g.setFont (titleFont.withHeight (14.5f));
        g.drawText (pedalTitle, 12, 10, getWidth() - 42, 18, juce::Justification::left);

        g.setColour (BrandColors::electricBlue);
        g.setFont (bodyFont.withHeight (10.5f));
        g.drawText (pedalSubtitle, 12, 28, getWidth() - 42, 14, juce::Justification::left);

        // Flat 2D status LED (Emerald ready when active, subtle border color when bypassed)
        auto ledBounds = juce::Rectangle<float> (b.getCentreX() - 3.5f, b.getBottom() - 44.0f, 7.0f, 7.0f);
        g.setColour (isOn ? BrandColors::emeraldReady : BrandColors::gridLineRef);
        g.fillEllipse (ledBounds);
    }

    void resized() override
    {
        infoButton.setBounds (getWidth() - 30, 10, 20, 20);

        const int knobY = 52;
        const int knobW = (getWidth() - 16) / 3;
        for (size_t i = 0; i < knobs.size(); ++i)
        {
            const int x = 8 + static_cast<int> (i) * knobW;
            knobs[i]->setBounds (x, knobY, knobW, 54);
            labels[i]->setBounds (x, knobY + 54, knobW, 15);
        }

        bypassButton.setBounds (12, getHeight() - 33, getWidth() - 24, 23);
    }

private:
    juce::String pedalTitle;
    juce::String pedalSubtitle;
    juce::Image image;
    juce::Colour enclosureTint;
    juce::Colour accent;
    juce::Font titleFont;
    juce::Font bodyFont;
    std::function<void()> inspectCallback;
    bool isHovered = false;

    StudioKnobLookAndFeel knobLaf;
    HardwareButtonLookAndFeel buttonLaf;
    juce::TextButton bypassButton;
    juce::TextButton infoButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttach;

    std::vector<std::unique_ptr<juce::Slider>> knobs;
    std::vector<std::unique_ptr<juce::Label>> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> knobAttachments;
};

} // namespace mctonelab
