/*
  ==============================================================================

    GainReductionRing.h

    Two thin arcs drawn just outside a rotary knob showing how much gain the
    gate is removing: the outer arc is the HIGH band, the inner arc is the LOW
    band. They follow the knob's own sweep and fill from the right-hand end
    back toward the left, so more gain reduction = a longer arc.

    Purely visual: it never takes mouse clicks.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class GainReductionRing : public juce::Component
{
public:
    GainReductionRing()
    {
        setInterceptsMouseClicks(false, false);
        setOpaque(false);
    }

    void setColours(juce::Colour newTrack, juce::Colour newHigh, juce::Colour newLow)
    {
        trackColour = newTrack;
        highColour = newHigh;
        lowColour = newLow;
        repaint();
    }

    // Geometry is in this component's local coordinates. knobRadius is the outer edge of the knob's own arc.
    void setKnobGeometry(juce::Point<float> newCentre, float newKnobRadius, float newStartAngle, float newEndAngle)
    {
        centre = newCentre;
        knobRadius = newKnobRadius;
        startAngle = newStartAngle;
        endAngle = newEndAngle;
        repaint();
    }

    // Instant attack, steady fall so short dips stay readable
    void setLevels(float lowDb, float highDb)
    {
        const auto fall = [](float shown, float target)
        {
            return target >= shown ? target : juce::jmax(target, shown - decayDbPerFrame);
        };

        const float newLow = fall(lowShownDb, lowDb);
        const float newHigh = fall(highShownDb, highDb);

        if (std::abs(newLow - lowShownDb) > 0.01f || std::abs(newHigh - highShownDb) > 0.01f)
        {
            lowShownDb = newLow;
            highShownDb = newHigh;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        if (knobRadius <= 0.0f)
            return;

        drawArc(g, knobRadius + 6.0f, highShownDb, highColour);  // outer: high band
        drawArc(g, knobRadius + 11.0f, lowShownDb, lowColour);   // inner-most of the two: low band
    }

private:
    static constexpr float maxDb = 30.0f;          // gain reduction that fills the whole sweep
    static constexpr float decayDbPerFrame = 1.5f; // at the editor's 30 Hz refresh
    static constexpr float lineWidth = 3.0f;

    void drawArc(juce::Graphics& g, float radius, float reductionDb, juce::Colour colour)
    {
        juce::Path track;
        track.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, startAngle, endAngle, true);
        g.setColour(trackColour);
        g.strokePath(track, juce::PathStrokeType(lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float fraction = juce::jlimit(0.0f, 1.0f, reductionDb / maxDb);
        if (fraction < 0.005f)
            return;

        const float from = endAngle - fraction * (endAngle - startAngle);
        juce::Path value;
        value.addCentredArc(centre.x, centre.y, radius, radius, 0.0f, from, endAngle, true);
        g.setColour(colour);
        g.strokePath(value, juce::PathStrokeType(lineWidth, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    juce::Colour trackColour = juce::Colours::grey.withAlpha(0.3f);
    juce::Colour highColour = juce::Colours::darkslateblue;
    juce::Colour lowColour = juce::Colours::rosybrown;

    juce::Point<float> centre;
    float knobRadius = 0.0f, startAngle = 0.0f, endAngle = 0.0f;
    float lowShownDb = 0.0f, highShownDb = 0.0f;
};
