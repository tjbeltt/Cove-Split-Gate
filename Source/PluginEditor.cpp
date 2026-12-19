/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    // Shift-drag uses the same dB-per-pixel as the main threshold knob (its drag sensitivity is 250 px for the full range)
    constexpr float thresholdSpanDb = 92.0f;        // -80 .. +12
    constexpr float thresholdDragPixels = 250.0f;
}

//==============================================================================
CoveSplitGateAudioProcessorEditor::CoveSplitGateAudioProcessorEditor(CoveSplitGateAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), vts(p.getVts(false)),
    crossoverAttach(*vts.getParameter("crossover"), crossoverSlider),
    lowMuteAttach(*vts.getParameter("lowMute"), lowMuteButton),
    highMuteAttach(*vts.getParameter("highMute"), highMuteButton),
    thresholdAttach(*vts.getParameter("threshold"), thresholdSlider),
    lowOffsetAttach(*vts.getParameter("lowThresholdOffset"), [this](float v) { currentOffset = v; updateSplitDisplay(); }),
    ratioAttach(*vts.getParameter("ratio"), ratioSlider),
    cleanupAttach(*vts.getParameter("cleanup"), cleanupSlider),
    attackAttach(*vts.getParameter("attack"), attackSlider),
    releaseAttach(*vts.getParameter("release"), releaseSlider),
    coveLogoButton("Cove Logo", juce::DrawableButton::ButtonStyle::ImageFitted),
    splitLogoButton("Split Gate Logo", juce::DrawableButton::ButtonStyle::ImageFitted)
{
    LookAndFeel::setDefaultLookAndFeel(&coveLNF);
    setColoursForLNF(coveLNF);

    // Mute buttons: outline colour matches the band's gain reduction arc
    styleMuteButton(lowMuteButton, activeColours[2]);
    styleMuteButton(highMuteButton, activeColours[3]);
    lowMuteButton.setButtonText("Mute Low");
    highMuteButton.setButtonText("Mute High");

    // Crossover
    addAndMakeVisible(crossoverSlider);
    crossoverSlider.setSliderStyle(Slider::SliderStyle::LinearHorizontal);
    crossoverSlider.setTextBoxStyle(Slider::TextBoxAbove, false, 105, 20);
    setLabelStyle(crossoverLabel, Justification::centredLeft, 12.0f);

    // Knobs
    styleKnob(thresholdSlider, thresholdLabel, KnobSize::Big);

    // Shift + drag: move the low band's threshold relative to the shared one (second thumb)
    setLabelStyle(splitHintLabel, Justification::centred, 11.0f);
    thresholdSlider.onValueChange = [this]() { updateSplitDisplay(); };
    thresholdSlider.onSplitStart = [this]() { lowOffsetAttach.beginGesture(); };
    thresholdSlider.onSplitDrag = [this](float pixels)
    {
        const float mainDb = static_cast<float>(thresholdSlider.getValue());
        const float lowestOffset = static_cast<float>(thresholdSlider.getMinimum()) - mainDb;  // keeps the low band inside the knob's range
        const float highestOffset = static_cast<float>(thresholdSlider.getMaximum()) - mainDb;
        const float newOffset = juce::jlimit(lowestOffset, highestOffset,
            currentOffset + pixels * (thresholdSpanDb / thresholdDragPixels));
        lowOffsetAttach.setValueAsPartOfGesture(newOffset);
    };
    thresholdSlider.onSplitEnd = [this]() { lowOffsetAttach.endGesture(); };
    thresholdSlider.onSplitReset = [this]() { lowOffsetAttach.setValueAsCompleteGesture(0.0f); };
    lowOffsetAttach.sendInitialUpdate();
    styleKnob(cleanupSlider, cleanupLabel, KnobSize::Medium);
    styleKnob(ratioSlider, ratioLabel, KnobSize::Medium);
    styleKnob(attackSlider, attackLabel, KnobSize::Small);
    styleKnob(releaseSlider, releaseLabel, KnobSize::Small);

    // Gain reduction ring (sits on top of the threshold knob, never takes clicks)
    addAndMakeVisible(grRing);
    grRing.setColours(activeColours[1].withAlpha(0.45f), activeColours[3], activeColours[2]);

    setLabelStyle(versionLabel, Justification::bottomRight, 11.0f);

    // Header buttons
    addAndMakeVisible(coveLogoButton);
    cove_logo->replaceColour(Colours::black, activeColours[2]);
    coveLogoButton.setImages(cove_logo.get());
    coveLogoButton.onClick = [this]() {
        juce::URL link("https://www.patreon.com/CoveDSP");
        link.launchInDefaultBrowser();
        };

    addAndMakeVisible(splitLogoButton);
    splitgate_logo->replaceColour(Colours::black, activeColours[3]);
    splitLogoButton.setImages(splitgate_logo.get());
    splitLogoButton.onClick = [this]() {
        juce::URL link("https://github.com/realPivot/Cove-Split-Gate");
        link.launchInDefaultBrowser();
        };

    setSize(440, 486);

    startTimerHz(30); // gain reduction ring refresh
}

CoveSplitGateAudioProcessorEditor::~CoveSplitGateAudioProcessorEditor()
{
    stopTimer();
    LookAndFeel::setDefaultLookAndFeel(nullptr);
}

//==============================================================================
// Styling helpers
void CoveSplitGateAudioProcessorEditor::styleKnob(juce::Slider& slider, juce::Label& label, KnobSize size)
{
    addAndMakeVisible(slider);
    slider.setSliderStyle(Slider::SliderStyle::RotaryHorizontalVerticalDrag);
    slider.setRotaryParameters(rotaryStart, rotaryEnd, true);

    const int textW = size == KnobSize::Big ? 96 : (size == KnobSize::Medium ? 76 : 64);
    const int textH = size == KnobSize::Big ? bigKnobTextHeight : (size == KnobSize::Medium ? 20 : 18);
    slider.setTextBoxStyle(Slider::TextBoxBelow, false, textW, textH);
    slider.setMouseDragSensitivity(size == KnobSize::Big ? 250 : 180);

    // Primary controls get the strong accent, secondary (attack / release) the softer one
    const auto fill = size == KnobSize::Small ? activeColours[2] : activeColours[3];
    slider.setColour(Slider::rotarySliderOutlineColourId, activeColours[1]);
    slider.setColour(Slider::rotarySliderFillColourId, fill);
    slider.setColour(Slider::thumbColourId, activeColours[4]);
    slider.setColour(Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    slider.setColour(Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);

    setLabelStyle(label, Justification::centredTop, size == KnobSize::Big ? 16.0f : 14.0f);
}

void CoveSplitGateAudioProcessorEditor::setLabelStyle(juce::Label& label, juce::Justification justification, float fontSize)
{
    addAndMakeVisible(label);
    label.setJustificationType(justification);
    label.setFont(label.getFont().withHeight(fontSize));
    label.setInterceptsMouseClicks(false, false);
}

void CoveSplitGateAudioProcessorEditor::styleMuteButton(juce::TextButton& button, juce::Colour outline)
{
    addAndMakeVisible(button);
    button.setToggleable(true);
    button.setClickingTogglesState(true);
    button.setColour(TextButton::buttonColourId, juce::Colours::transparentBlack);
    button.setColour(TextButton::buttonOnColourId, outline);
    button.setColour(TextButton::textColourOffId, activeColours[4]);
    button.setColour(TextButton::textColourOnId, activeColours[0]);
    button.setColour(ComboBox::outlineColourId, outline);
}

void CoveSplitGateAudioProcessorEditor::setColoursForLNF(CoveLookAndFeel& lnf) {
    auto darkerAmount = .1f;

    // Light to Dark
    juce::Colour colour_01 = activeColours[0].darker(darkerAmount * .5f);
    juce::Colour colour_02 = activeColours[1].darker(darkerAmount * 1.1f);
    juce::Colour colour_03 = activeColours[2].darker(darkerAmount * 1.3f);
    juce::Colour colour_04 = activeColours[3].darker(darkerAmount * 1.5f);
    juce::Colour colour_05 = activeColours[4].darker(darkerAmount * 2.f);

    // Lightest
    lnf.setColour(ResizableWindow::backgroundColourId, colour_01);

    // Medium-Light
    lnf.setColour(TextEditor::ColourIds::backgroundColourId, colour_02);
    lnf.setColour(Slider::ColourIds::trackColourId, colour_02);
    lnf.setColour(Slider::ColourIds::textBoxBackgroundColourId, colour_02);

    // Medium
    lnf.setColour(Slider::backgroundColourId, colour_03);

    // Medium-Dark
    lnf.setColour(Slider::thumbColourId, colour_04);
    lnf.setColour(ToggleButton::tickColourId, colour_04);

    // Darkest
    lnf.setColour(Label::textColourId, colour_05);
    lnf.setColour(TextEditor::textColourId, colour_05);
    lnf.setColour(Slider::ColourIds::textBoxTextColourId, colour_05);
    lnf.setColour(Slider::ColourIds::textBoxOutlineColourId, colour_05);
    lnf.setColour(ToggleButton::tickDisabledColourId, colour_05);

    // Rotary defaults (individual knobs override these in styleKnob)
    lnf.setColour(Slider::rotarySliderOutlineColourId, colour_02);
    lnf.setColour(Slider::rotarySliderFillColourId, colour_04);

    lnf.setColour(TextButton::ColourIds::buttonColourId, juce::Colours::transparentWhite);
    lnf.setColour(TextButton::textColourOnId, colour_05);
    lnf.setColour(TextButton::textColourOffId, colour_03);
    lnf.setColour(TextButton::buttonOnColourId, colour_02);
    lnf.setColour(ComboBox::outlineColourId, juce::Colours::transparentWhite);
}

//==============================================================================
void CoveSplitGateAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    auto bgColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    g.fillAll (bgColour);

    // Header band
    auto bgGradient = juce::ColourGradient(bgColour, 0, (float)headerArea.getBottom(), bgColour.brighter(), 0, (float)headerArea.getY(), false);
    g.setGradientFill(bgGradient);
    g.fillRect(headerArea);

    // Subtle panel behind the main knobs
    g.setColour(activeColours[1].withAlpha(0.18f));
    g.fillRect(mainPanelArea);
    g.setColour(activeColours[1].withAlpha(0.6f));
    g.drawRect(mainPanelArea, 1);

    // Small legend for the gain reduction ring
    {
        const int x = mainPanelArea.getX() + 10;
        int y = mainPanelArea.getY() + 8;
        g.setFont(11.0f);

        g.setColour(activeColours[4]);
        g.drawText("Gain reduction", x, y, 100, 14, juce::Justification::centredLeft);
        y += 16;

        g.setColour(activeColours[3]);
        g.fillEllipse((float)x, (float)y + 3.0f, 8.0f, 8.0f);
        g.setColour(activeColours[4]);
        g.drawText("High", x + 14, y, 60, 14, juce::Justification::centredLeft);
        y += 16;

        g.setColour(activeColours[2]);
        g.fillEllipse((float)x, (float)y + 3.0f, 8.0f, 8.0f);
        g.setColour(activeColours[4]);
        g.drawText("Low", x + 14, y, 60, 14, juce::Justification::centredLeft);
    }
}

void CoveSplitGateAudioProcessorEditor::timerCallback() {
    grRing.setLevels(audioProcessor.getGainReductionDb(CoveSplitGateAudioProcessor::low),
                     audioProcessor.getGainReductionDb(CoveSplitGateAudioProcessor::high));
}

void CoveSplitGateAudioProcessorEditor::updateSplitDisplay()
{
    auto& props = thresholdSlider.getProperties();

    if (std::abs(currentOffset) > 0.05f)
    {
        const auto lowBandColour = activeColours[2].darker(0.15f);
        const double lowDb = juce::jlimit(thresholdSlider.getMinimum(), thresholdSlider.getMaximum(),
                                          thresholdSlider.getValue() + currentOffset);

        props.set("secondThumbPos", thresholdSlider.valueToProportionOfLength(lowDb));
        props.set("secondThumbColour", static_cast<juce::int64>(lowBandColour.getARGB()));

        splitHintLabel.setText("Low " + juce::String(lowDb, 1) + " dB   |   Shift + double-click to relink", juce::dontSendNotification);
        splitHintLabel.setColour(Label::textColourId, lowBandColour);
    }
    else
    {
        props.remove("secondThumbPos");
        props.remove("secondThumbColour");

        splitHintLabel.setText("Shift + drag to split the low band", juce::dontSendNotification);
        splitHintLabel.setColour(Label::textColourId, activeColours[4].withAlpha(0.5f));
    }

    thresholdSlider.repaint();
}

void CoveSplitGateAudioProcessorEditor::layoutKnob(juce::Slider& slider, juce::Label& label, juce::Rectangle<int> area)
{
    label.setBounds(area.removeFromBottom(18));
    slider.setBounds(area);
}

void CoveSplitGateAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    // Header: split gate logo | cove logo
    headerArea = area.removeFromTop(56);
    auto header = headerArea.reduced(14, 8);
    splitLogoButton.setBounds(header.removeFromLeft(120));
    coveLogoButton.setBounds(header.removeFromRight(100));

    area.removeFromTop(8);

    // Crossover row: Mute Low | slider | Mute High, mute buttons lined up with the slider track
    auto crossoverRow = area.removeFromTop(62).reduced(14, 4);
    const int muteW = 74, muteH = 22;
    const int trackY = crossoverRow.getY() + 20 + (crossoverRow.getHeight() - 20) / 2; // below the 20px text box
    lowMuteButton.setBounds(crossoverRow.getX(), trackY - muteH / 2, muteW, muteH);
    highMuteButton.setBounds(crossoverRow.getRight() - muteW, trackY - muteH / 2, muteW, muteH);
    crossoverSlider.setBounds(crossoverRow.reduced(muteW + 10, 0));
    crossoverLabel.setBounds(crossoverSlider.getX(), crossoverRow.getY(), 70, 20);

    // Small knobs along the bottom: attack | release (+ version in the corner)
    area.removeFromBottom(8);
    auto smallRow = area.removeFromBottom(100);
    {
        const int knobW = 90, gap = 20;
        auto centred = smallRow.withSizeKeepingCentre(knobW * 2 + gap, smallRow.getHeight());
        layoutKnob(attackSlider, attackLabel, centred.removeFromLeft(knobW));
        centred.removeFromLeft(gap);
        layoutKnob(releaseSlider, releaseLabel, centred);
    }
    versionLabel.setBounds(getLocalBounds().removeFromBottom(18).reduced(8, 0));

    // Main knobs: Cleanup (low end) | big linked Threshold | Ratio (high band)
    mainPanelArea = area.reduced(10, 2);
    auto row = area.reduced(16, 4);
    const int centreWidth = 190;
    const int sideWidth = (row.getWidth() - centreWidth) / 2;
    auto left = row.removeFromLeft(sideWidth);
    auto right = row.removeFromRight(sideWidth);
    auto centre = row;

    // Centre column: label under the knob; the knob is inset so the gain reduction ring has room around it
    splitHintLabel.setBounds(centre.removeFromBottom(16).withSizeKeepingCentre(280, 16));
    thresholdLabel.setBounds(centre.removeFromBottom(18));
    const auto ringArea = centre;
    thresholdSlider.setBounds(ringArea.reduced(16));

    grRing.setBounds(ringArea);
    {
        // Same geometry CoveLookAndFeel::drawRotarySlider uses: slider area minus the text box, reduced by 6
        auto knobBounds = thresholdSlider.getBounds().withTrimmedBottom(bigKnobTextHeight).toFloat().reduced(6.0f);
        const auto localCentre = knobBounds.getCentre() - ringArea.getPosition().toFloat();
        const float knobRadius = juce::jmin(knobBounds.getWidth(), knobBounds.getHeight()) / 2.0f;
        grRing.setKnobGeometry(localCentre, knobRadius, rotaryStart, rotaryEnd);
    }

    // nudged down a little to clear the ring legend in the panel's top-left corner
    layoutKnob(cleanupSlider, cleanupLabel, left.withSizeKeepingCentre(sideWidth, 130).translated(0, 12));
    layoutKnob(ratioSlider, ratioLabel, right.withSizeKeepingCentre(sideWidth, 130).translated(0, 12));
}
