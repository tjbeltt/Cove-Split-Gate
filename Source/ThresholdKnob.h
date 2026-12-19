/*
  ==============================================================================

    ThresholdKnob.h

    A rotary slider that behaves normally, except that when the split modifier
    (Shift by default) is held at the start of a click or drag, the mouse is
    NOT passed to the slider. Instead it is reported through the onSplit*
    callbacks, which the editor uses to move the low band's threshold offset.

    Shift + double-click reports onSplitReset (re-link the bands).

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class ThresholdKnob : public juce::Slider
{
public:
    std::function<void()> onSplitStart, onSplitEnd, onSplitReset;
    std::function<void(float pixels)> onSplitDrag; // same direction convention as the knob: right / up = positive

    // JUCE can't tell left Shift from right Shift, so either one counts.
    int splitModifierFlags = juce::ModifierKeys::shiftModifier;

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.mods.isLeftButtonDown() && e.mods.testFlags(splitModifierFlags))
        {
            splitDragging = true;
            lastPosition = e.position;
            if (onSplitStart) onSplitStart();
            return;
        }

        splitDragging = false;
        juce::Slider::mouseDown(e);
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (splitDragging)
        {
            const auto delta = e.position - lastPosition;
            lastPosition = e.position;
            if (onSplitDrag) onSplitDrag(delta.x - delta.y);
            return;
        }

        juce::Slider::mouseDrag(e);
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (splitDragging)
        {
            splitDragging = false;
            if (onSplitEnd) onSplitEnd();
            return;
        }

        juce::Slider::mouseUp(e);
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (e.mods.testFlags(splitModifierFlags))
        {
            if (onSplitReset) onSplitReset();
            return;
        }

        juce::Slider::mouseDoubleClick(e);
    }

private:
    bool splitDragging = false;
    juce::Point<float> lastPosition;
};
