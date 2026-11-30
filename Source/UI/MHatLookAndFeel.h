#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Estetica M-HAT: paneles oscuros, knobs de anillo luminoso y lineas de neon.
// Acento amarillo de DJ MICHEL (el esquema de la referencia usa cian; cambiar
// "yellow" por otro color basta para probar otra paleta).
namespace mhat
{
    inline const juce::Colour yellow { 0xffffc400 };
    inline const juce::Colour bg     { 0xff0b0d10 };
    inline const juce::Colour panel  { 0xff12161b };
    inline const juce::Colour edge   { 0xff1e2530 };
}

class MHatLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MHatLookAndFeel()
    {
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, juce::Colours::white);
        setColour (juce::Slider::thumbColourId, mhat::yellow);
        setColour (juce::Slider::trackColourId, mhat::yellow);
        setColour (juce::Slider::backgroundColourId, mhat::edge);
        setColour (juce::ComboBox::backgroundColourId, mhat::edge);
        setColour (juce::ComboBox::textColourId, juce::Colours::white);
        setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::arrowColourId, mhat::yellow);
        setColour (juce::PopupMenu::backgroundColourId, mhat::panel);
        setColour (juce::ListBox::backgroundColourId, mhat::panel);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, const float startAngle, const float endAngle,
                           juce::Slider&) override
    {
        auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (6.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) / 2.0f;
        const auto centre = bounds.getCentre();
        const float angle = startAngle + sliderPos * (endAngle - startAngle);

        juce::Path track;
        track.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour (mhat::edge);
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.0f, startAngle, angle, true);

        // "brillo": trazo ancho y translucido bajo el trazo principal
        g.setColour (mhat::yellow.withAlpha (0.22f));
        g.strokePath (value, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (mhat::yellow);
        g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float r2 = radius * 0.68f;
        g.setColour (juce::Colour (0xff0f1318));
        g.fillEllipse (centre.x - r2, centre.y - r2, r2 * 2.0f, r2 * 2.0f);
        g.setColour (juce::Colour (0xff2a323d));
        g.drawEllipse (centre.x - r2, centre.y - r2, r2 * 2.0f, r2 * 2.0f, 1.5f);

        const float px = centre.x + r2 * 0.75f * std::sin (angle);
        const float py = centre.y - r2 * 0.75f * std::cos (angle);
        g.setColour (mhat::yellow);
        g.drawLine (centre.x, centre.y, px, py, 2.0f);
    }
};
