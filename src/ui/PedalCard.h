#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <cmath>

namespace mctonelab
{

/** Don - Key Audio (Classic Rack Hardware) — Pultec Blue & Warm Analog Palette. */
namespace BrandColors
{
    // Fondos y Chasis
    inline const juce::Colour bgCanvas         { 0xff121212 }; // --bg-canvas
    inline const juce::Colour chassisPrimary   { 0xff3b5d7a }; // --chassis-primary (Azul Pultec Clásico)
    inline const juce::Colour chassisHighlight { 0xff4d7496 }; // --chassis-highlight
    inline const juce::Colour chassisDarkEdge  { 0xff1e3244 }; // --chassis-dark-edge
    inline const juce::Colour panelInset       { 0xff16202a }; // --panel-inset

    // Controles y Perillas
    inline const juce::Colour knobBody            { 0xff1a1a1a }; // --knob-body
    inline const juce::Colour knobCap             { 0xff262626 }; // --knob-cap
    inline const juce::Colour knobIndicatorMain   { 0xffe8ecf0 }; // --knob-indicator-main
    inline const juce::Colour knobIndicatorAccent { 0xffe07a3f }; // --knob-indicator-accent
    inline const juce::Colour buttonSurface       { 0xff23272e }; // --button-surface
    inline const juce::Colour readoutBg           { 0xff11161d }; // --readout-bg

    // Medición y Estados
    inline const juce::Colour vuBgLight   { 0xfff2c572 }; // --vu-bg-light
    inline const juce::Colour vuBgShadow  { 0xffc9963e }; // --vu-bg-shadow
    inline const juce::Colour vuNeedle    { 0xff1c1c1c }; // --vu-needle
    inline const juce::Colour vuDanger    { 0xffd93829 }; // --vu-danger
    inline const juce::Colour ledPowerOn  { 0xffff4d36 }; // --led-power-on

    // Tipografía y Líneas
    inline const juce::Colour textPrimary   { 0xffe8ecf0 }; // --text-primary
    inline const juce::Colour textSecondary { 0xffb0beca }; // --text-secondary
    inline const juce::Colour borderDivider { juce::Colour (92, 125, 153).withAlpha (0.45f) }; // rgba(92, 125, 153, 0.45)

    // Semantic aliases
    inline const juce::Colour charcoalBg   = panelInset;
    inline const juce::Colour surfaceCard  = panelInset;
    inline const juce::Colour controlBg    = buttonSurface;
    inline const juce::Colour borderSubtle = borderDivider;
    inline const juce::Colour pureWhite    = textPrimary;
    inline const juce::Colour mutedText    = textSecondary;
    inline const juce::Colour signalOrange = knobIndicatorAccent;
    inline const juce::Colour electricBlue = vuBgLight;
    inline const juce::Colour amberRef     = vuBgLight;
}

/** Draws a slotted steel rack screw in a recessed chassis dimple. */
inline void drawRackScrew (juce::Graphics& g, float cx, float cy)
{
    g.setColour (BrandColors::panelInset);
    g.fillEllipse (cx - 8.5f, cy - 8.5f, 17.0f, 17.0f);

    juce::ColourGradient headGrad (juce::Colour (0xff6b7c8d), cx - 4.0f, cy - 5.0f,
                                  juce::Colour (0xff25303c), cx + 4.0f, cy + 5.0f, false);
    g.setGradientFill (headGrad);
    g.fillEllipse (cx - 6.5f, cy - 6.5f, 13.0f, 13.0f);

    g.setColour (juce::Colours::white.withAlpha (0.25f));
    g.drawEllipse (cx - 6.5f, cy - 6.5f, 13.0f, 13.0f, 0.8f);

    // Angled screwdriver slot
    g.setColour (juce::Colour (0xff10141a));
    g.drawLine (cx - 3.6f, cy - 2.2f, cx + 3.6f, cy + 2.2f, 1.6f);
    g.drawLine (cx - 2.2f, cy + 3.6f, cx + 2.2f, cy - 3.6f, 1.2f);
}

/** Draws the compact Don - Key AUDIO vertical-bar wing mark (#e07a3f, #f2c572, #e8ecf0). */
inline void drawDonKeyWingLogo (juce::Graphics& g, juce::Rectangle<float> bounds)
{
    static constexpr float heights[] = {
        0.52f, 0.92f, 0.78f, 0.62f, 0.44f, 0.28f, 0.24f,
        0.28f, 0.44f, 0.62f, 0.78f, 0.92f, 0.52f
    };
    static constexpr float bottomCut[] = {
        0.34f, 0.06f, 0.02f, 0.02f, 0.02f, 0.04f, 0.06f,
        0.04f, 0.02f, 0.02f, 0.02f, 0.06f, 0.34f
    };
    const int n = static_cast<int> (sizeof (heights) / sizeof (heights[0]));
    const float barW = 2.0f;
    const float step = 3.4f;
    const float totalW = static_cast<float> (n - 1) * step + barW;
    const float startX = bounds.getCentreX() - totalW * 0.5f;
    const float maxH = bounds.getHeight() - 4.0f;
    const float baseBot = bounds.getBottom() - 2.0f;

    for (int i = 0; i < n; ++i)
    {
        const float t = static_cast<float> (i) / static_cast<float> (n - 1);
        juce::Colour col = BrandColors::knobIndicatorAccent; // #e07a3f
        if (t > 0.62f)
            col = BrandColors::knobIndicatorMain; // #e8ecf0
        else if (t > 0.36f)
            col = BrandColors::vuBgLight; // #f2c572

        const float yBot = baseBot - bottomCut[i] * maxH * 0.45f;
        const float yTop = baseBot - heights[i] * maxH;
        const float bx = startX + static_cast<float> (i) * step;

        g.setColour (col);
        g.fillRoundedRectangle (bx, yTop, barW, juce::jmax (3.0f, yBot - yTop), 0.9f);
    }
}

/** Shared Classic Rack Hardware rotary knob renderer (fluted #1a1a1a skirt, #262626 dome, machined center, #e8ecf0/#e07a3f pointer). */
inline void drawRackRotaryKnob (juce::Graphics& g, juce::Rectangle<float> bounds,
                                float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                                bool showNumbers, bool hasMachinedInsert,
                                juce::Colour accentOverride)
{
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre  = bounds.getCentre();
    const float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Scale tick marks: endpoints #e07a3f, 12 o'clock #f2c572, rest #e8ecf0
    const int totalTicks = 10;
    const float tickOuter = radius - 1.0f;
    const float tickInner = radius - (showNumbers ? 4.5f : 5.0f);
    const float numRadius = radius - 9.5f;
    if (showNumbers)
        g.setFont (juce::Font (juce::FontOptions (8.0f, juce::Font::bold)));

    for (int i = 0; i <= totalTicks; ++i)
    {
        const float norm = static_cast<float> (i) / static_cast<float> (totalTicks);
        const float ang = rotaryStartAngle + norm * (rotaryEndAngle - rotaryStartAngle);
        const float sinA = std::sin (ang);
        const float cosA = -std::cos (ang);

        const bool isEnd    = (i == 0 || i == totalTicks);
        const bool isCenter = (i == totalTicks / 2);
        const bool isMajor  = (i % 2 == 0);

        juce::Colour tickCol = BrandColors::knobIndicatorMain.withAlpha (isMajor ? 0.85f : 0.42f);
        if (isEnd)
            tickCol = BrandColors::knobIndicatorAccent;
        else if (isCenter)
            tickCol = BrandColors::vuBgLight;

        const float r0 = isMajor ? tickInner : (tickInner + 1.5f);
        g.setColour (tickCol);
        g.drawLine (centre.x + sinA * r0, centre.y + cosA * r0,
                    centre.x + sinA * tickOuter, centre.y + cosA * tickOuter,
                    (isEnd || isCenter || isMajor) ? 1.3f : 0.9f);

        if (showNumbers && isMajor)
        {
            const float nx = centre.x + sinA * numRadius;
            const float ny = centre.y + cosA * numRadius;
            g.setColour (isEnd ? BrandColors::knobIndicatorAccent
                               : (isCenter ? BrandColors::vuBgLight : BrandColors::textPrimary));
            g.drawText (juce::String (i),
                        juce::Rectangle<float> (nx - 8.0f, ny - 5.5f, 16.0f, 11.0f),
                        juce::Justification::centred, false);
        }
    }

    const float skirtR = radius * (showNumbers ? 0.50f : 0.68f);

    // Soft shadow on chassis
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillEllipse (centre.x - skirtR + 1.2f, centre.y - skirtR + 2.6f, skirtR * 2.0f, skirtR * 2.0f);

    // Black fluted skirt (#1a1a1a)
    g.setColour (BrandColors::knobBody);
    g.fillEllipse (centre.x - skirtR, centre.y - skirtR, skirtR * 2.0f, skirtR * 2.0f);

    // Subtle fluted notches around perimeter
    const int numFlutes = 16;
    for (int f = 0; f < numFlutes; ++f)
    {
        const float fa = toAngle + static_cast<float> (f) * (juce::MathConstants<float>::twoPi / static_cast<float> (numFlutes));
        const float fx0 = centre.x + std::sin (fa) * (skirtR * 0.78f);
        const float fy0 = centre.y - std::cos (fa) * (skirtR * 0.78f);
        const float fx1 = centre.x + std::sin (fa) * (skirtR * 0.97f);
        const float fy1 = centre.y - std::cos (fa) * (skirtR * 0.97f);
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawLine (fx0, fy0, fx1, fy1, 1.0f);
    }

    // Satin dome (#262626)
    const float capR = skirtR * 0.78f;
    juce::ColourGradient domeGrad (BrandColors::knobCap.brighter (0.14f), centre.x - capR * 0.3f, centre.y - capR,
                                   BrandColors::knobBody, centre.x + capR * 0.3f, centre.y + capR, false);
    g.setGradientFill (domeGrad);
    g.fillEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.14f));
    g.drawEllipse (centre.x - capR, centre.y - capR, capR * 2.0f, capR * 2.0f, 0.9f);

    // Dark machined center insert on large knobs
    if (hasMachinedInsert)
    {
        const float insR = capR * 0.56f;
        juce::ColourGradient insGrad (juce::Colour (0xff14161a), centre.x, centre.y - insR,
                                      juce::Colour (0xff23262c), centre.x, centre.y + insR, false);
        g.setGradientFill (insGrad);
        g.fillEllipse (centre.x - insR, centre.y - insR, insR * 2.0f, insR * 2.0f);
        g.setColour (BrandColors::borderDivider);
        g.drawEllipse (centre.x - insR, centre.y - insR, insR * 2.0f, insR * 2.0f, 0.8f);
    }

    // Pointer in #e8ecf0 with #e07a3f tip and engraved shadow
    {
        juce::Graphics::ScopedSaveState ps (g);
        g.addTransform (juce::AffineTransform::rotation (toAngle, centre.x, centre.y));

        const float pLen = capR * 0.92f;
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillRoundedRectangle (-1.2f + 0.7f, -pLen + 0.7f, 2.4f, pLen * 0.58f, 0.9f);

        g.setColour (BrandColors::knobIndicatorMain);
        g.fillRoundedRectangle (-1.2f, -pLen * 0.72f, 2.4f, pLen * 0.32f, 0.8f);

        g.setColour (accentOverride);
        g.fillRoundedRectangle (-1.2f, -pLen, 2.4f, pLen * 0.34f, 0.9f);
    }
}

/** LookAndFeel for rack knobs (header, pedals, cab) with #11161d numeric popup readout. */
class StudioKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider& slider) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (2.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const bool isLarge = (radius >= 28.0f);
        auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        if (accent == juce::Colour())
            accent = BrandColors::knobIndicatorAccent;

        drawRackRotaryKnob (g, bounds, sliderPos, rotaryStartAngle, rotaryEndAngle,
                            false, isLarge, accent);
    }

    void drawBubble (juce::Graphics& g, juce::BubbleComponent&,
                     const juce::Point<float>&, const juce::Rectangle<float>& body) override
    {
        g.setColour (BrandColors::readoutBg);
        g.fillRoundedRectangle (body, 4.0f);
        g.setColour (BrandColors::borderDivider);
        g.drawRoundedRectangle (body, 4.0f, 1.0f);
    }

    juce::Font getSliderPopupFont (juce::Slider&) override
    {
        return juce::Font (juce::FontOptions (11.5f, juce::Font::bold));
    }
};

/** LookAndFeel for the 5 Tube Amp knobs with 0..10 engraved scale and machined center insert. */
class AmpKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void setVoicingStyle (int style) noexcept { voicingStyle = juce::jlimit (0, 2, style); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float rotaryStartAngle,
                           const float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
        const juce::Colour accent = (voicingStyle == 0) ? BrandColors::vuBgLight
                                  : (voicingStyle == 1) ? BrandColors::knobIndicatorAccent
                                                        : BrandColors::ledPowerOn;
        drawRackRotaryKnob (g, bounds, sliderPos, rotaryStartAngle, rotaryEndAngle,
                            true, true, accent);
    }

    void drawBubble (juce::Graphics& g, juce::BubbleComponent&,
                     const juce::Point<float>&, const juce::Rectangle<float>& body) override
    {
        g.setColour (BrandColors::readoutBg);
        g.fillRoundedRectangle (body, 4.0f);
        g.setColour (BrandColors::borderDivider);
        g.drawRoundedRectangle (body, 4.0f, 1.0f);
    }

    juce::Font getSliderPopupFont (juce::Slider&) override
    {
        return juce::Font (juce::FontOptions (11.5f, juce::Font::bold));
    }

private:
    int voicingStyle = 1;
};

/** Classic Rack Hardware button: #16202a inset housing, #23272e body, subtle top glint, integrated active LED bar. */
class HardwareButtonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawButtonBackground (juce::Graphics& g, juce::Button& button,
                               const juce::Colour&,
                               bool shouldDrawButtonAsHighlighted,
                               bool shouldDrawButtonAsDown) override
    {
        auto housing = button.getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (BrandColors::panelInset);
        g.fillRoundedRectangle (housing, 5.0f);

        auto body = housing.reduced (1.5f);
        juce::Colour surface = BrandColors::buttonSurface;
        if (shouldDrawButtonAsHighlighted)
            surface = surface.brighter (0.08f);
        if (shouldDrawButtonAsDown)
            surface = surface.darker (0.10f);

        g.setColour (surface);
        g.fillRoundedRectangle (body, 4.0f);

        // Subtle top metallic glint
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.drawLine (body.getX() + 3.0f, body.getY() + 1.0f, body.getRight() - 3.0f, body.getY() + 1.0f, 1.0f);

        // Integrated active indicator bar (#ff4d36 / #e07a3f / #f2c572) on dark button
        const bool isOn = button.getToggleState();
        if (isOn)
        {
            juce::Colour ledCol = button.findColour (juce::TextButton::buttonOnColourId);
            if (ledCol == juce::Colour())
                ledCol = BrandColors::ledPowerOn;

            const float barW = juce::jmin (22.0f, body.getWidth() * 0.35f);
            juce::Rectangle<float> bar (body.getCentreX() - barW * 0.5f, body.getBottom() - 3.5f, barW, 2.2f);
            g.setColour (ledCol.withAlpha (0.35f));
            g.fillRoundedRectangle (bar.expanded (2.0f, 1.0f), 2.0f);
            g.setColour (ledCol);
            g.fillRoundedRectangle (bar, 1.1f);
        }

        g.setColour (BrandColors::borderDivider);
        g.drawRoundedRectangle (housing, 5.0f, 1.0f);
    }
};

/** Classic Rack Hardware ComboBox: #16202a inset housing, #23272e body, #11161d readout feel, --border-divider rim. */
class StudioComboBoxLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawComboBox (juce::Graphics& g, int width, int height, bool,
                       int, int, int, int, juce::ComboBox& box) override
    {
        auto housing = juce::Rectangle<float> (0.5f, 0.5f, static_cast<float> (width) - 1.0f, static_cast<float> (height) - 1.0f);
        g.setColour (BrandColors::panelInset);
        g.fillRoundedRectangle (housing, 5.0f);

        auto body = housing.reduced (1.5f);
        g.setColour (BrandColors::readoutBg);
        g.fillRoundedRectangle (body, 4.0f);

        g.setColour (juce::Colours::white.withAlpha (0.07f));
        g.drawLine (body.getX() + 3.0f, body.getY() + 1.0f, body.getRight() - 3.0f, body.getY() + 1.0f, 1.0f);

        g.setColour (box.hasKeyboardFocus (true) ? BrandColors::vuBgLight : BrandColors::borderDivider);
        g.drawRoundedRectangle (housing, 5.0f, 1.0f);

        const float arrowX = static_cast<float> (width) - 18.0f;
        const float arrowY = static_cast<float> (height) * 0.5f - 2.0f;
        juce::Path arrow;
        arrow.addTriangle (arrowX, arrowY, arrowX + 8.0f, arrowY, arrowX + 4.0f, arrowY + 5.0f);
        g.setColour (BrandColors::textSecondary);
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
        bypassButton.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
        bypassButton.setColour (juce::TextButton::buttonOnColourId, BrandColors::ledPowerOn);
        bypassButton.setColour (juce::TextButton::textColourOffId, BrandColors::textSecondary);
        bypassButton.setColour (juce::TextButton::textColourOnId, BrandColors::textPrimary);
        bypassButton.onClick = [this] { repaint(); if (inspectCallback) inspectCallback(); };
        addAndMakeVisible (bypassButton);
        bypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, bypassParamId, bypassButton);

        infoButton.setButtonText ("?");
        infoButton.setTooltip (juce::String::fromUTF8 ("Ver explicación pedagógica"));
        infoButton.setLookAndFeel (&buttonLaf);
        infoButton.setColour (juce::TextButton::buttonColourId, BrandColors::buttonSurface);
        infoButton.setColour (juce::TextButton::textColourOffId, BrandColors::vuBgLight);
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
            l->setColour (juce::Label::textColourId, BrandColors::textPrimary);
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

        // Recessed hardware module inset (#16202a -> #11161d)
        juce::ColourGradient bgGrad (BrandColors::panelInset, b.getCentreX(), b.getY(),
                                     BrandColors::readoutBg,  b.getCentreX(), b.getBottom(), false);
        g.setGradientFill (bgGrad);
        g.fillRoundedRectangle (b, 7.0f);

        if (image.isValid())
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip;
            clip.addRoundedRectangle (b.reduced (1.5f), 6.0f);
            g.reduceClipRegion (clip);

            g.setOpacity (isOn ? 0.62f : 0.34f);
            g.drawImage (image, b, juce::RectanglePlacement::centred | juce::RectanglePlacement::fillDestination);

            g.setColour (enclosureTint.withAlpha (isOn ? 0.20f : 0.32f));
            g.fillRect (b);

            juce::ColourGradient vignette (BrandColors::panelInset.withAlpha (0.84f), b.getCentreX(), b.getY(),
                                           BrandColors::readoutBg.withAlpha (0.90f),  b.getCentreX(), b.getBottom(), false);
            vignette.addColour (0.50, BrandColors::panelInset.withAlpha (0.28f));
            g.setGradientFill (vignette);
            g.fillRect (b);
        }

        // Subtle metallic accent line at top of active pedal module
        if (isOn)
        {
            juce::ColourGradient topAccent (BrandColors::knobIndicatorAccent, b.getX() + 8.0f, b.getY() + 2.0f,
                                            BrandColors::vuBgLight,           b.getRight() - 8.0f, b.getY() + 2.0f, false);
            g.setGradientFill (topAccent);
            g.fillRect (b.getX() + 6.0f, b.getY() + 1.5f, b.getWidth() - 12.0f, 1.5f);
        }

        g.setColour (isHovered ? BrandColors::vuBgLight
                               : (isOn ? BrandColors::knobIndicatorAccent.withAlpha (0.80f) : BrandColors::borderDivider));
        g.drawRoundedRectangle (b.reduced (0.5f), 7.0f, 1.0f);

        g.setColour (BrandColors::textPrimary);
        g.setFont (titleFont.withHeight (14.0f));
        g.drawText (pedalTitle, 12, 10, getWidth() - 42, 18, juce::Justification::left);

        g.setColour (BrandColors::textSecondary);
        g.setFont (bodyFont.withHeight (10.5f));
        g.drawText (pedalSubtitle, 12, 28, getWidth() - 42, 14, juce::Justification::left);

        // Classic hardware pilot LED (#ff4d36 with subtle glow when active)
        auto ledBounds = juce::Rectangle<float> (b.getCentreX() - 4.0f, b.getBottom() - 45.0f, 8.0f, 8.0f);
        if (isOn)
        {
            g.setColour (BrandColors::ledPowerOn.withAlpha (0.35f));
            g.fillEllipse (ledBounds.expanded (3.5f));
            g.setColour (BrandColors::ledPowerOn);
        }
        else
        {
            g.setColour (juce::Colour (0xff3a1d1a));
        }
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
