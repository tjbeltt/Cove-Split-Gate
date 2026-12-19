/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "CoveLookAndFeel.h"
#include "GainReductionRing.h"
#include "ThresholdKnob.h"

//==============================================================================
/**
    Layout (top to bottom):
      header      - Split Gate logo | Cove logo
      crossover   - Mute LOW | crossover slider | Mute HIGH
      main knobs  - Cleanup (low end) | big linked Threshold with gain reduction ring | Ratio (high band)
                    (Shift + drag on Threshold splits the low band off with a second thumb)
      small knobs - Attack | Release
*/
class CoveSplitGateAudioProcessorEditor  :  public juce::AudioProcessorEditor,
                                            public juce::Timer
{
public:
    CoveSplitGateAudioProcessorEditor (CoveSplitGateAudioProcessor&);
    ~CoveSplitGateAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

    void timerCallback() override;

    void setColoursForLNF(CoveLookAndFeel& lnf);

private:
    enum class KnobSize { Big, Medium, Small };

    void styleKnob(juce::Slider& slider, juce::Label& label, KnobSize size);
    void setLabelStyle(juce::Label& label, juce::Justification justification, float fontSize = 14.0f);
    void styleMuteButton(juce::TextButton& button, juce::Colour outline);
    void layoutKnob(juce::Slider& slider, juce::Label& label, juce::Rectangle<int> area);
    void updateSplitDisplay();

    // Knob sweep, shared by the rotary sliders and the gain reduction ring
    static constexpr float rotaryStart = juce::MathConstants<float>::pi * 1.2f;
    static constexpr float rotaryEnd = juce::MathConstants<float>::pi * 2.8f;
    static constexpr int bigKnobTextHeight = 24;

    CoveSplitGateAudioProcessor& audioProcessor;
    AudioProcessorValueTreeState& vts;
    CoveLookAndFeel coveLNF;

    // Palette
    const juce::Colour _Isabelline = juce::Colour(242, 233, 228);
    const juce::Colour _PaleDogwood = juce::Colour(201, 173, 167);
    const juce::Colour _RoseQuartz = juce::Colour(154, 140, 152);
    const juce::Colour _UltraViolet = juce::Colour(74, 78, 105);
    const juce::Colour _SpaceCadet = juce::Colour(34, 34, 59);

    const std::array<juce::Colour, 5> activeColours{_Isabelline, _PaleDogwood, _RoseQuartz, _UltraViolet, _SpaceCadet};

    // Crossover
    juce::Slider crossoverSlider;
    juce::SliderParameterAttachment crossoverAttach;

    // Mute buttons
    juce::TextButton lowMuteButton;
    juce::ButtonParameterAttachment lowMuteAttach;
    juce::TextButton highMuteButton;
    juce::ButtonParameterAttachment highMuteAttach;

    // Linked controls
    ThresholdKnob thresholdSlider;
    juce::SliderParameterAttachment thresholdAttach;

    // Low band threshold offset (Shift + drag on the threshold knob)
    juce::ParameterAttachment lowOffsetAttach;
    float currentOffset = 0.0f;

    juce::Slider ratioSlider;
    juce::SliderParameterAttachment ratioAttach;

    juce::Slider cleanupSlider;
    juce::SliderParameterAttachment cleanupAttach;

    juce::Slider attackSlider;
    juce::SliderParameterAttachment attackAttach;

    juce::Slider releaseSlider;
    juce::SliderParameterAttachment releaseAttach;

    GainReductionRing grRing;

    // Labels
    juce::Label thresholdLabel{"ThresholdLabel", "Threshold"};
    juce::Label ratioLabel{"RatioLabel", "Ratio"};
    juce::Label cleanupLabel{"CleanupLabel", "Cleanup"};
    juce::Label attackLabel{"AttackLabel", "Attack"};
    juce::Label releaseLabel{"ReleaseLabel", "Release"};
    juce::Label crossoverLabel{"CrossoverLabel", "Crossover"};
    juce::Label splitHintLabel{"SplitHintLabel", ""};
    juce::Label versionLabel{"VersionLabel", JucePlugin_VersionString};

    // Artwork
    std::unique_ptr<Drawable> cove_logo = juce::Drawable::createFromImageData(BinaryData::COVE_TextOnly_svg, BinaryData::COVE_TextOnly_svgSize);
    std::unique_ptr<Drawable> splitgate_logo = juce::Drawable::createFromImageData(BinaryData::SplitGate_Logo_svg, BinaryData::SplitGate_Logo_svgSize);

    juce::DrawableButton coveLogoButton;
    juce::DrawableButton splitLogoButton;

    juce::Rectangle<int> headerArea, mainPanelArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoveSplitGateAudioProcessorEditor)
};
