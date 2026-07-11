/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SettingsMenu.h"

typedef CoveSplitGateAudioProcessor::Channel _Channel;
typedef CoveSplitGateAudioProcessor::Band _Band;

//==============================================================================
CoveSplitGateAudioProcessorEditor::CoveSplitGateAudioProcessorEditor(CoveSplitGateAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), vts(p.getVts(false)), hiddenVts(p.getVts(true)),
    crossoverAttach(*vts.getParameter("crossover"), crossoverSlider),
    lowBypassAttach(*vts.getParameter("lowBypass"), lowBypassButton),
    lowThresholdAttach(*vts.getParameter("lowThreshold"), lowThresholdSlider),
    lowRatioAttach(*vts.getParameter("lowRatio"), lowRatioSlider),
    lowAttachAttach(*vts.getParameter("lowAttack"), lowAttackSlider),
    lowReleaseAttach(*vts.getParameter("lowRelease"), lowReleaseSlider),
    lowHoldAttach(*vts.getParameter("lowHold"), lowHoldSlider),
    lowMuteAttach(*vts.getParameter("lowMute"), lowMuteButton),
    highBypassAttach(*vts.getParameter("highBypass"), highBypassButton),
    highThresholdAttach(*vts.getParameter("highThreshold"), highThresholdSlider),
    highRatioAttach(*vts.getParameter("highRatio"), highRatioSlider),
    highAttachAttach(*vts.getParameter("highAttack"), highAttackSlider),
    highReleaseAttach(*vts.getParameter("highRelease"), highReleaseSlider),
    highHoldAttach(*vts.getParameter("highHold"), highHoldSlider),
    highMuteAttach(*vts.getParameter("highMute"), highMuteButton),
    coveLogoButton("Cove Logo", juce::DrawableButton::ButtonStyle::ImageFitted),
    splitLogoButton("Split Gate Logo", juce::DrawableButton::ButtonStyle::ImageFitted),
    advancedMenuButton("Advanced Settings", juce::DrawableButton::ButtonStyle::ImageFitted),
    isStereo(*hiddenVts.getRawParameterValue("waveformStereo") > 0.5f ? true : false), // ternary to figure out if isStereo is on
    audioVisualizerLow(getNumChannels()),
    audioVisualizerHigh(getNumChannels()),
    audioVisualizerPostGateLow(getNumChannels()),
    audioVisualizerPostGateHigh(getNumChannels())
    
{

    //setLookAndFeel(&coveLNF);
    LookAndFeel::setDefaultLookAndFeel(&coveLNF);
    setColoursForLNF(coveLNF);

    // Make sure that before the constructor has finished, you've set the
    // editor's size to whatever you need it to be.
    setSize(400, 550);

    // Meters
    //setMeterStyle(lowMeterL, Gui::Meter::Horizontal, Gui::Meter::Left);
    //setMeterStyle(lowMeterR, Gui::Meter::Horizontal, Gui::Meter::Left);
    //setMeterStyle(highMeterL, Gui::Meter::Horizontal, Gui::Meter::Left);
    //setMeterStyle(highMeterR, Gui::Meter::Horizontal, Gui::Meter::Left);

    hiddenVts.addParameterListener("waveformSpeed", this);
    hiddenVts.addParameterListener("waveformStereo", this);

    audioVisualizerLow.setColours(activeColours[3], activeColours[4]);
    audioVisualizerHigh.setColours(activeColours[3], activeColours[4]);


    audioVisualizerPostGateLow.setColours(juce::Colours::transparentBlack, juce::Colour(activeColours[0].withAlpha(0.7f)));
    audioVisualizerPostGateHigh.setColours(juce::Colours::transparentBlack, juce::Colour(activeColours[0].withAlpha(0.7f)));

    audioVisualizerPostGateLow.setOpaque(false);
    audioVisualizerPostGateHigh.setOpaque(false);

    

    for (int i = 0; i < visualizers.size(); i++) {
        addAndMakeVisible(visualizers[i]);
    }

    updateVisualizerSettings(*hiddenVts.getRawParameterValue("waveformSpeed"));
    updateVisualizerSettings(isStereo);

    startTimerHz(60); // how fast should rms value be updated for meters. Meter framerate updated in meter component.

    // Buttons
    addAndMakeVisible(lowBypassButton);
    auto lowBypassValue = (*vts.getRawParameterValue("lowBypass") >= 0.5f) ? true : false;
    lowBypassButton.setToggleState(lowBypassValue, juce::dontSendNotification);
    lowBypassValue ? setGateState(LowBand, false) : setGateState(LowBand, true);
    lowBypassButton.onStateChange = [this]() {
        auto state = lowBypassButton.getToggleState();
        switch (state) {
        case true:
            setGateState(GateBand::LowBand, false);
            break;
        case false:
            setGateState(GateBand::LowBand, true);
            break;
        }
        };
    
        
    addAndMakeVisible(highBypassButton);
    auto highBypassValue = (*vts.getRawParameterValue("highBypass") >= 0.5f) ? true : false;
    highBypassButton.setToggleState(highBypassValue, juce::dontSendNotification);
    highBypassValue ? setGateState(HighBand, false) : setGateState(HighBand, true);
    highBypassButton.onClick = [this]() {
        auto state = highBypassButton.getToggleState();
        switch (state) {
        case true:
            setGateState(GateBand::HighBand, false);
            break;
        case false:
            setGateState(GateBand::HighBand, true);
            break;
        }
        };
    
    addAndMakeVisible(coveLogoButton);
    cove_logo->replaceColour(Colours::black, activeColours[2]);
    coveLogoButton.setImages(cove_logo.get());
    coveLogoButton.onClick = [this]() {
        juce::URL link("https://www.patreon.com/CoveDSP");
        link.launchInDefaultBrowser();
        };

    /* This doesn't seem to be working. I'm not going to worry about it for now.
    coveLogoButton.onStateChange = [this]() {
        auto state = coveLogoButton.getState();
        auto color = _RoseQuartz;
        switch (state)
        {
        case Button::ButtonState::buttonDown:
            cove_logo->replaceColour(_RoseQuartz, _RoseQuartz.darker());
            cove_logo->replaceColour(_RoseQuartz.brighter(), _RoseQuartz.darker());
            coveLogoButton.repaint();
            break;

        case Button::ButtonState::buttonOver:
            cove_logo->replaceColour(_RoseQuartz.darker(), _RoseQuartz.brighter());
            cove_logo->replaceColour(_RoseQuartz, _RoseQuartz.brighter());
            coveLogoButton.repaint();
            break;

        case Button::ButtonState::buttonNormal:
            cove_logo->replaceColour(_RoseQuartz.darker(), _RoseQuartz);
            cove_logo->replaceColour(_RoseQuartz.brighter(), _RoseQuartz);
            coveLogoButton.repaint();
            break;
        }
        };
    */

    addAndMakeVisible(splitLogoButton);
    splitgate_logo->replaceColour(Colours::black, activeColours[3]);
    splitLogoButton.setImages(splitgate_logo.get());
    splitLogoButton.onClick = [this]() {
        juce::URL link("https://github.com/realPivot/Cove-Split-Gate");
        link.launchInDefaultBrowser();
        };
    

    addAndMakeVisible(advancedMenuButton);
    gearIcon->replaceColour(Colours::black, activeColours[3]);
    advancedMenuButton.setImages(gearIcon.get());
    advancedMenuButton.onClick = [this]() {
        auto buttonBounds = advancedMenuButton.getBounds().reduced(7);
        auto screenBounds = advancedMenuButton.getParentComponent()->localAreaToGlobal(buttonBounds);

        showPersistentSettingsMenu(buttonBounds, screenBounds);
        };

    addAndMakeVisible(lowMuteButton);
    lowMuteButton.setToggleable(true);
    lowMuteButton.setClickingTogglesState(true);
    lowMuteButton.setButtonText("Mute");

    addAndMakeVisible(highMuteButton);
    highMuteButton.setToggleable(true);
    highMuteButton.setClickingTogglesState(true);
    highMuteButton.setButtonText("Mute");

    // Sliders
    auto smallSliderTextBoxWidth = 70;
    auto bigSliderTextBoxWidth = 105;
    auto textBoxHeight = 20;
    auto sliderStyle = Slider::SliderStyle::LinearHorizontal;

    setSliderStyle(crossoverSlider, sliderStyle, Slider::TextBoxAbove, bigSliderTextBoxWidth, textBoxHeight, " hz", 0);

    setSliderStyle(lowThresholdSlider, sliderStyle, Slider::TextBoxRight, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(lowRatioSlider, sliderStyle, Slider::TextBoxRight, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(lowAttackSlider, sliderStyle, Slider::TextBoxRight, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(lowReleaseSlider, sliderStyle, Slider::TextBoxRight, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(lowHoldSlider, sliderStyle, Slider::TextBoxRight, smallSliderTextBoxWidth, textBoxHeight);

    setSliderStyle(highThresholdSlider, sliderStyle, Slider::TextBoxLeft, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(highRatioSlider, sliderStyle, Slider::TextBoxLeft, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(highAttackSlider, sliderStyle, Slider::TextBoxLeft, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(highReleaseSlider, sliderStyle, Slider::TextBoxLeft, smallSliderTextBoxWidth, textBoxHeight);
    setSliderStyle(highHoldSlider, sliderStyle, Slider::TextBoxLeft, smallSliderTextBoxWidth, textBoxHeight);

    lowThresholdSlider.valueFromTextFunction = [](const String &text) {
        auto input = text.retainCharacters("-0123456789.+");
        double value = input.getDoubleValue();
        return Decibels::decibelsToGain<double>(value, -80.f);
        };

    highThresholdSlider.valueFromTextFunction = [](const String& text) {
        auto input = text.retainCharacters("-0123456789.+");
        double value = input.getDoubleValue();
        return Decibels::decibelsToGain<double>(value, -80.f);
        };

    // Labels
    setLabelStyle(crossoverLabel, Justification::centredBottom);
    setLabelStyle(thresholdLabel, Justification::centredTop);
    setLabelStyle(ratioLabel, Justification::centredTop);
    setLabelStyle(attackLabel, Justification::centredTop);
    setLabelStyle(releaseLabel, Justification::centredTop);
    setLabelStyle(holdLabel, Justification::centredTop);
    setLabelStyle(versionLabel, Justification::topRight);

}

CoveSplitGateAudioProcessorEditor::~CoveSplitGateAudioProcessorEditor()
{
    LookAndFeel::setDefaultLookAndFeel(nullptr);
    hiddenVts.removeParameterListener("waveformSpeed", this);
    hiddenVts.removeParameterListener("waveformStereo", this);

    lowPreBuffer.clear();
    highPreBuffer.clear();
    lowPostBuffer.clear();
    highPostBuffer.clear();
}

int CoveSplitGateAudioProcessorEditor::getNumChannels() {
    return isStereo ? 2 : 1;
}

void CoveSplitGateAudioProcessorEditor::showPersistentSettingsMenu(juce::Rectangle<int> buttonPosition, juce::Rectangle<int> screenPosition)
{

    // Create the custom menu component
    auto menuComponent = std::make_unique<SettingsMenu>(
        hiddenVts.getParameterAsValue("waveformGain"), 
        hiddenVts.getParameterAsValue("waveformStereo"), 
        hiddenVts.getParameterAsValue("waveformSpeed"));
    menuComponent.get()->setSize(150, 150);

    // Create the CallOutBox
    juce::CallOutBox& box = juce::CallOutBox::launchAsynchronously(
        std::move(menuComponent),
        screenPosition.translated(0, buttonPosition.getHeight()), // set position of calloutbox to screen position below the advanced menu button
        nullptr);
}

void CoveSplitGateAudioProcessorEditor::updateVisualizerSettings(double value) {
    for (int i = 0; i < visualizers.size(); i++) {
        visualizers[i]->setBufferSize(audioProcessor.getCBufferSize() / value);
        visualizers[i]->setSamplesPerBlock(128);
        visualizers[i]->clear();
    }
}

void CoveSplitGateAudioProcessorEditor::updateVisualizerSettings(bool value) {
    int numChannels = value ? 2 : 1;
    audioVisualizerLow.setNumChannels(numChannels);
    audioVisualizerHigh.setNumChannels(numChannels);
    audioVisualizerPostGateHigh.setNumChannels(numChannels);
    audioVisualizerPostGateLow.setNumChannels(numChannels);

    audioVisualizerLow.clear();
    audioVisualizerHigh.clear();
    audioVisualizerPostGateLow.clear();
    audioVisualizerPostGateHigh.clear();
}

void CoveSplitGateAudioProcessorEditor::parameterChanged(const String& parameterID, float newValue) {
    if (parameterID == "waveformSpeed") {
        updateVisualizerSettings(newValue);
    }

    if (parameterID == "waveformStereo") {
        isStereo = newValue > 0.5f ? true : false; // set isStereo to true / false
        updateVisualizerSettings(isStereo);
    }
}

// Deprecated call
void CoveSplitGateAudioProcessorEditor::updateVisualizer(const juce::AudioBuffer<float>& buffer, GateBand band, PreOrPost when)
{ 
    // update the visualizer with buffer sent from audio processor
    juce::AudioBuffer<float> tempBuffer(buffer);

    if (!isStereo) {
        tempBuffer = convertToMono(tempBuffer);
    }


    if (when == PreOrPost::preGate) {
        switch (band) {
        case GateBand::LowBand:
            audioVisualizerLow.pushBuffer(tempBuffer);
            break;
        case GateBand::HighBand:
            audioVisualizerHigh.pushBuffer(tempBuffer);
            break;
        }
    }
    else if (when == PreOrPost::postGate)
    {
        switch (band) {
        case GateBand::LowBand:
            audioVisualizerPostGateLow.pushBuffer(tempBuffer);
            break;
        case GateBand::HighBand:
            audioVisualizerPostGateHigh.pushBuffer(tempBuffer);
            break;
        }
    }

}

// There seems to be some desync going on in this version of this function
void CoveSplitGateAudioProcessorEditor::updateVisualizer(GateBand band, PreOrPost when) 
{
    const size_t cBufferSize = 512;
    if (when == PreOrPost::preGate) {
        if (band == GateBand::LowBand) {
            float leftChannel[cBufferSize] = { 0 };
            float rightChannel[cBufferSize] = { 0 };
            float* channels[] = { leftChannel, rightChannel };
            size_t samplesRead = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low, CoveSplitGateAudioProcessor::preGate).read(leftChannel, rightChannel, cBufferSize);
            juce::AudioBuffer<float> tempBuffer(channels, 2, static_cast<int>(samplesRead));

            if (!isStereo) {
                tempBuffer = convertToMono(tempBuffer);
            }
            audioVisualizerLow.pushBuffer(tempBuffer);
            }

        if (band == GateBand::HighBand) {

            float leftChannel[cBufferSize] = { 0 };
            float rightChannel[cBufferSize] = { 0 };
            float* channels[] = { leftChannel, rightChannel };
            size_t samplesRead = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high, CoveSplitGateAudioProcessor::preGate).read(leftChannel, rightChannel, cBufferSize);
            juce::AudioBuffer<float> tempBuffer(channels, 2, static_cast<int>(samplesRead));

            if (!isStereo) {
                tempBuffer = convertToMono(tempBuffer);
            }
            audioVisualizerHigh.pushBuffer(tempBuffer);
        }
    }
    else if (when == PreOrPost::postGate)
    {
        if (band == GateBand::LowBand) {
            float leftChannel[cBufferSize] = { 0 };
            float rightChannel[cBufferSize] = { 0 };
            float* channels[] = { leftChannel, rightChannel };
            size_t samplesRead = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low, CoveSplitGateAudioProcessor::postGate).read(leftChannel, rightChannel, cBufferSize);
            juce::AudioBuffer<float> tempBuffer(channels, 2, static_cast<int>(samplesRead));

            if (!isStereo) {
                tempBuffer = convertToMono(tempBuffer);
            }
            audioVisualizerPostGateLow.pushBuffer(tempBuffer);
        }
        if (band == GateBand::HighBand) {
            float leftChannel[cBufferSize] = { 0 };
            float rightChannel[cBufferSize] = { 0 };
            float* channels[] = { leftChannel, rightChannel };
            size_t samplesRead = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high, CoveSplitGateAudioProcessor::postGate).read(leftChannel, rightChannel, cBufferSize);
            juce::AudioBuffer<float> tempBuffer(channels, 2, static_cast<int>(samplesRead));

            if (!isStereo) {
                tempBuffer = convertToMono(tempBuffer);
            }
            audioVisualizerPostGateHigh.pushBuffer(tempBuffer);
        }
    }
}

void CoveSplitGateAudioProcessorEditor::updateVisualizer()
{
    /*
    lowPreBuffer.clear();
    highPreBuffer.clear();
    lowPostBuffer.clear();
    highPostBuffer.clear();

    const size_t cBufferSize = 512;
    float l_PreLow[cBufferSize] = { 0 };
    float r_PreLow[cBufferSize] = { 0 };
    float l_PreHigh[cBufferSize] = { 0 };
    float r_PreHigh[cBufferSize] = { 0 };
    float l_PostLow[cBufferSize] = { 0 };
    float r_PostLow[cBufferSize] = { 0 };
    float l_PostHigh[cBufferSize] = { 0 };
    float r_PostHigh[cBufferSize] = { 0 };

    float* pre_LowChannels[] = { l_PreLow, r_PreLow };
    float* pre_HighChannels[] = { l_PreHigh, r_PreHigh };
    float* post_LowChannels[] = { l_PostLow, r_PostLow };
    float* post_HighChannels[] = { l_PostHigh, r_PostHigh };
    

    size_t samples_PreLow = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low, CoveSplitGateAudioProcessor::preGate).read(l_PreLow, r_PreLow, cBufferSize);
    size_t samples_PreHigh = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high, CoveSplitGateAudioProcessor::preGate).read(l_PreHigh, r_PreHigh, cBufferSize);
    size_t samples_PostLow = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low, CoveSplitGateAudioProcessor::postGate).read(l_PostLow, r_PostLow, cBufferSize);
    size_t samples_PostHigh = audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high, CoveSplitGateAudioProcessor::postGate).read(l_PostHigh, r_PostHigh, cBufferSize);

    lowPreBuffer.setDataToReferTo(pre_LowChannels, 2, static_cast<int>(samples_PreLow));
    highPreBuffer.setDataToReferTo(pre_HighChannels, 2, static_cast<int>(samples_PreHigh));
    lowPostBuffer.setDataToReferTo(post_LowChannels, 2, static_cast<int>(samples_PostLow));
    highPostBuffer.setDataToReferTo(post_HighChannels, 2, static_cast<int>(samples_PostHigh));

    if (!isStereo) {
        lowPreBuffer = convertToMono(lowPreBuffer);
        highPreBuffer = convertToMono(highPreBuffer);
        lowPostBuffer = convertToMono(lowPostBuffer);
        highPostBuffer = convertToMono(highPostBuffer);
    }
    
    audioVisualizerLow.pushBuffer(lowPreBuffer);
    audioVisualizerHigh.pushBuffer(highPreBuffer);
    audioVisualizerPostGateLow.pushBuffer(lowPostBuffer);
    audioVisualizerPostGateHigh.pushBuffer(highPostBuffer);
    */

    const size_t maxSamples = 512;
    float leftData[maxSamples] = { 0 };
    float rightData[maxSamples] = { 0 };

    // Helper function to read and push buffer
    auto readAndPush = [&](SharedCircularBuffer& buffer, AudioVisualiserComponent& vis) {
        size_t samplesRead = buffer.read(leftData, rightData, maxSamples);
        if (samplesRead > 0) {
            const float* channels[] = { leftData, rightData };
            AudioBuffer<float> tempBuffer(2, static_cast<int>(samplesRead));
            tempBuffer.copyFrom(0, 0, leftData, static_cast<int>(samplesRead));
            tempBuffer.copyFrom(1, 0, rightData, static_cast<int>(samplesRead));

            if (!isStereo) {
                tempBuffer = convertToMono(tempBuffer);
            }
            vis.pushBuffer(tempBuffer);
        }
    };

    readAndPush(audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low,
        CoveSplitGateAudioProcessor::preGate), audioVisualizerLow);
    readAndPush(audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high,
        CoveSplitGateAudioProcessor::preGate), audioVisualizerHigh);
    readAndPush(audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::low,
        CoveSplitGateAudioProcessor::postGate), audioVisualizerPostGateLow);
    readAndPush(audioProcessor.getCircularBuffer(CoveSplitGateAudioProcessor::high,
        CoveSplitGateAudioProcessor::postGate), audioVisualizerPostGateHigh);

}

juce::AudioBuffer<float> CoveSplitGateAudioProcessorEditor::convertToMono(juce::AudioBuffer<float>& stereoBuffer) {
                                                                                // Check the number of channels in the stereo buffer
    jassert(stereoBuffer.getNumChannels() >= 2);                                // Ensure it's at least stereo

    juce::AudioBuffer<float> monoBuffer(1, stereoBuffer.getNumSamples());       // Instantiate monoBuffer

    const int numSamples = stereoBuffer.getNumSamples();
    auto* monoData = monoBuffer.getWritePointer(0);                             // Pointer to the mono channel data

    const auto* leftChannel = stereoBuffer.getReadPointer(0);                   // Pointer to left channel
    const auto* rightChannel = stereoBuffer.getReadPointer(1);                  // Pointer to right channel

    for (int sample = 0; sample < numSamples; ++sample)
    {
        monoData[sample] = (leftChannel[sample] + rightChannel[sample]) * 0.5f; // Average for mono
    }

    return monoBuffer;
}

void CoveSplitGateAudioProcessorEditor::setMeterStyle(Gui::Meter& meter, Gui::Meter::MeterStyle style, Gui::Meter::FillDirection direction) 
{
    addAndMakeVisible(meter);
    meter.setThresholdEnabled(true);
    meter.setStyle(style);
    meter.setFillDirection(direction);
}

void CoveSplitGateAudioProcessorEditor::setSliderStyle(juce::Slider& slider, juce::Slider::SliderStyle style, juce::Slider::TextEntryBoxPosition textBoxPosition, int textBoxWidth, int textBoxHeight, juce::String suffix, int numDecimalPlaces) 
{
    addAndMakeVisible(slider);
    slider.setSliderStyle(style);
    slider.setTextBoxStyle(textBoxPosition, false, textBoxWidth, textBoxHeight);
    slider.setNumDecimalPlacesToDisplay(numDecimalPlaces);
    if (suffix.isNotEmpty()) {
        slider.setTextValueSuffix(suffix);
    }
}

void CoveSplitGateAudioProcessorEditor::setLabelStyle(juce::Label& label, juce::Justification justification) 
{
    addAndMakeVisible(label);
    label.setJustificationType(justification);
    label.setInterceptsMouseClicks(false, false);
}

void CoveSplitGateAudioProcessorEditor::setColoursForLNF(CoveLookAndFeel& lnf) {
    std::array<Gui::Meter*, 4> meters = { &lowMeterL, &lowMeterR, &highMeterL, &highMeterR };

    auto darkerAmount = .1f;

    // Light to Dark 
    juce::Colour colour_01 = activeColours[0].darker(darkerAmount * .5f);
    juce::Colour colour_02 = activeColours[1].darker(darkerAmount * 1.1);
    juce::Colour colour_03 = activeColours[2].darker(darkerAmount * 1.3);
    juce::Colour colour_04 = activeColours[3].darker(darkerAmount * 1.5f);
    juce::Colour colour_05 = activeColours[4].darker(darkerAmount * 2.f);

    // Lightest
    lnf.setColour(ResizableWindow::backgroundColourId, colour_01);

    // Medium-Light
    lnf.setColour(TextEditor::ColourIds::backgroundColourId, colour_02);
    lnf.setColour(Slider::ColourIds::trackColourId, colour_02);
    lnf.setColour(Slider::ColourIds::textBoxBackgroundColourId, colour_02);
    lnf.setColour(Slider::ColourIds::textBoxOutlineColourId, colour_02);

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

    for (int i = 0; i < 4; i++) {
        meters[i]->setColour(Gui::Meter::Background, colour_04);
        meters[i]->setColour(Gui::Meter::Threshold, colour_04.interpolatedWith(colour_02, 0.5f));
        meters[i]->setColour(Gui::Meter::Level, colour_02);
        meters[i]->setColour(Gui::Meter::Peak, colour_03);
    }

    lnf.setColour(TextButton::ColourIds::buttonColourId, juce::Colours::transparentBlack);
    lnf.setColour(TextButton::ColourIds::buttonColourId, juce::Colours::transparentWhite);
    lnf.setColour(TextButton::textColourOnId, colour_05);
    lnf.setColour(TextButton::textColourOffId, colour_03);
    lnf.setColour(TextButton::buttonOnColourId, colour_02);
    lnf.setColour(ComboBox::outlineColourId, juce::Colours::transparentWhite);

}

void CoveSplitGateAudioProcessorEditor::setGateState(GateBand band, bool state /*Value to set for the band*/) {
    switch (band)
    {
    case GateBand::LowBand:
        lowMeterL.setThresholdEnabled(!state);
        lowMeterR.setThresholdEnabled(!state);
        lowThresholdSlider.setEnabled(!state);
        lowRatioSlider.setEnabled(!state);
        lowAttackSlider.setEnabled(!state);
        lowReleaseSlider.setEnabled(!state);
        lowHoldSlider.setEnabled(!state);
        break;

    case GateBand::HighBand:
        highMeterL.setThresholdEnabled(!state);
        highMeterR.setThresholdEnabled(!state);
        highThresholdSlider.setEnabled(!state);
        highRatioSlider.setEnabled(!state);
        highAttackSlider.setEnabled(!state);
        highReleaseSlider.setEnabled(!state);
        highHoldSlider.setEnabled(!state);
        break;
    }

}

//==============================================================================
void CoveSplitGateAudioProcessorEditor::paint (juce::Graphics& g)
{
    // (Our component is opaque, so we must completely fill the background with a solid colour)
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));

    g.setColour (juce::Colours::white);
    g.setFont (15.0f);

    auto area = getLocalBounds();
    auto verticalSegment = area.getHeight() / 8;
    auto logoBand = area.removeFromTop(verticalSegment);
    auto top = area.removeFromTop(verticalSegment);
    auto header = area.removeFromTop(verticalSegment);
    auto leftHeader = header.removeFromLeft(header.getWidth() / 2);
    auto rightHeader = header;

    auto topQuarter = top.getWidth() / 4;
    auto topLeft = top.removeFromLeft(topQuarter);
    auto topRight = top.removeFromRight(topQuarter);

    auto leftSide = area.removeFromLeft(area.getWidth() / 2);
    auto rightSide = area;
    
    auto bgColour = getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
    auto bgGradient = juce::ColourGradient(bgColour, 0, logoBand.getBottom(), bgColour.brighter(), 0, logoBand.getY(),false);
    
    g.setGradientFill(bgGradient);
    g.fillRect(logoBand);

    lowpassSVG.get()->setDrawableTransform(AffineTransform::translation(topLeft.getCentre().translated(0, -25)));
    lowpassSVG->draw(g, 1.0f);

    highpassSVG.get()->setDrawableTransform(AffineTransform::translation(highBypassButton.getX(), topRight.getCentreY() - 25));
    highpassSVG->draw(g, 1.f);

    crossoverSVG.get()->setDrawableTransform(AffineTransform::translation(top.getCentre().translated( -(crossoverSVG.get()->getWidth() / 2), crossoverSVG.get()->getHeight() + 5)));
    crossoverSVG->draw(g, 1.f);

    // Debug
    if (debug)
    {
        auto& random = juce::Random::getSystemRandom();
        g.setColour(juce::Colours::red);
        g.drawLine(getWidth() / 4.f, getHeight(), getWidth() / 4.f, 0, 1.f); // Draw 25% Vertical Line
        g.drawLine(getWidth() / 2.f, getHeight(), getWidth() / 2.f, 0, 1.f); // Draw Center Vertical Line
        g.drawLine((getWidth() / 4.f) * 3.f, getHeight(), (getWidth() / 4.f) * 3.f, 0, 1.f); // Draw 75% Vertical Line
        g.drawLine(getWidth(), getHeight() / 2.f, 0, getHeight() / 2.f, 1.f); // Draw Center Horizontal Line

        g.setColour(juce::Colours::pink);
        g.drawLine(debugRect.getWidth() / 2.f, getHeight(), debugRect.getWidth() / 2.f, 0, 1.f); // Draw Vertical Line halfway in left component
        g.drawLine(debugRect_2.getX() + (debugRect_2.getWidth() / 2), getHeight(), debugRect_2.getX() + (debugRect_2.getWidth() / 2), 0, 1.f); // Draw Vertical line halfway in right component

        
        for (int i = 0; i < rectangles.size(); i++)
        {
            g.setColour(juce::Colour(random.nextInt(256), random.nextInt(256), random.nextInt(256)));
            g.drawRect(rectangles[i]);
        }
    }

    
}


void CoveSplitGateAudioProcessorEditor::timerCallback() {
    // Metering
    lowMeterL.setLevel(audioProcessor.getRmsValue(_Channel::left, _Band::low));
    lowMeterR.setLevel(audioProcessor.getRmsValue(_Channel::right, _Band::low));
    highMeterL.setLevel(audioProcessor.getRmsValue(_Channel::left, _Band::high));
    highMeterR.setLevel(audioProcessor.getRmsValue(_Channel::right, _Band::high));

    auto lowSliderValue = lowThresholdSlider.getValue();
    lowMeterL.setThresholdValue(lowSliderValue);
    lowMeterR.setThresholdValue(lowSliderValue);

    auto highSliderValue = highThresholdSlider.getValue();
    highMeterL.setThresholdValue(highSliderValue);
    highMeterR.setThresholdValue(highSliderValue);

    // Visualizers
    updateVisualizer();
}

void CoveSplitGateAudioProcessorEditor::resized()
{
    rectangles.clear();
    auto area = getLocalBounds();
    auto verticalSegment = area.getHeight() / 8;

    auto logoBand = area.removeFromTop(verticalSegment);
    auto top = area.removeFromTop(verticalSegment);
    auto header = area.removeFromTop(verticalSegment);
    auto leftHeader = header.removeFromLeft(header.getWidth() / 2);
    auto rightHeader = header;

    auto topQuarter = top.getWidth() / 4;
    auto topLeft = top.removeFromLeft(topQuarter);
    auto topRight = top.removeFromRight(topQuarter);

    auto leftSide = area.removeFromLeft(area.getWidth() / 2);
    auto rightSide = area;

    rectangles.push_back(leftHeader);
    rectangles.push_back(rightHeader);
    rectangles.push_back(topLeft);
    rectangles.push_back(topRight);
    rectangles.push_back(leftSide);
    rectangles.push_back(rightSide);


    // Top
    lowBypassButton.setBounds(topLeft.reduced(15).translated(32,10));

    lowMuteButton.setBounds(topLeft.getX(), lowBypassButton.getY(), 50, 25);
    lowMuteButton.setCentrePosition(lowMuteButton.getBounds().getCentreX(), lowBypassButton.getBounds().getCentreY());

    highBypassButton.setBounds(topRight.reduced(15).transformed(juce::AffineTransform::translation(13, 10)));

    highMuteButton.setBounds(topRight.getRight() - 50, highBypassButton.getY(), 50, 25);
    highMuteButton.setCentrePosition(highMuteButton.getBounds().getCentreX(), highBypassButton.getBounds().getCentreY());

    crossoverSlider.setBounds(top.reduced(2));

    // Meter
    /*
    lowMeterL.setBounds(leftHeader.removeFromTop(leftHeader.getHeight() / 2).reduced(2));
    lowMeterR.setBounds(leftHeader.reduced(2));
    highMeterL.setBounds(rightHeader.removeFromTop(rightHeader.getHeight() / 2).reduced(2));
    highMeterR.setBounds(rightHeader.reduced(2));
    */
    // Waveform
    audioVisualizerLow.setBounds(leftHeader.removeFromTop(leftHeader.getHeight()).reduced(2));
    audioVisualizerPostGateLow.setBounds(audioVisualizerLow.getBounds());
    audioVisualizerHigh.setBounds(rightHeader.removeFromTop(rightHeader.getHeight()).reduced(2));
    audioVisualizerPostGateHigh.setBounds(audioVisualizerHigh.getBounds());

    // Left
    const int amountOfLeftComponents = 5;
    auto heightLeftComponents = leftSide.getHeight() / amountOfLeftComponents;
    std::array<juce::Rectangle<int>, amountOfLeftComponents> leftComponents;

    for (int i = 0; i < amountOfLeftComponents; i++) {
        leftComponents[i] = leftSide.removeFromTop(heightLeftComponents);
        rectangles.push_back(leftComponents[i]);
    }
    auto startingPos = 0;

    lowThresholdSlider.setBounds(leftComponents[startingPos]);
    lowRatioSlider.setBounds(leftComponents[startingPos + 1]);
    lowAttackSlider.setBounds(leftComponents[startingPos + 2]);
    lowReleaseSlider.setBounds(leftComponents[startingPos + 3]);
    lowHoldSlider.setBounds(leftComponents[startingPos + 4]);


    const int amountOfRightComponents = 5;
    auto heightRightComponents = rightSide.getHeight() / amountOfRightComponents;
    std::array<juce::Rectangle<int>, amountOfRightComponents> rightComponents;

    for (int i = 0; i < amountOfRightComponents; i++) {
        rightComponents[i] = rightSide.removeFromTop(heightRightComponents);
        rectangles.push_back(rightComponents[i]);
    }
    
    highThresholdSlider.setBounds(rightComponents[startingPos]);
    highRatioSlider.setBounds(rightComponents[startingPos + 1]);
    highAttackSlider.setBounds(rightComponents[startingPos + 2]);
    highReleaseSlider.setBounds(rightComponents[startingPos + 3]);
    highHoldSlider.setBounds(rightComponents[startingPos + 4]);

    // Labels
    auto textTop = getLocalBounds().removeFromTop(verticalSegment);
    auto bottomText = getLocalBounds().removeFromBottom(verticalSegment * jmax(amountOfLeftComponents, amountOfRightComponents));
    auto heightTextComponents = bottomText.getHeight() / (jmax(amountOfLeftComponents, amountOfRightComponents) * 2);
    std::array <juce::Rectangle<int>, jmax(amountOfLeftComponents, amountOfRightComponents) * 2> textComponents;
    for (int i = 0; i < textComponents.size(); i++) {
        textComponents[i] = bottomText.removeFromTop(heightTextComponents);
        //rectangles.push_back(textComponents[i]);
    }

    thresholdLabel.setBounds(textComponents[startingPos * 2]);
    ratioLabel.setBounds(textComponents[(startingPos * 2) + 2]);
    attackLabel.setBounds(textComponents[(startingPos * 2) + 4]);
    releaseLabel.setBounds(textComponents[(startingPos * 2) + 6]);
    holdLabel.setBounds(textComponents[(startingPos * 2) + 8]);

    
    //juce::Rectangle<int> bottom = Rectangle<int>(juce::Point<int>(0, jmax(lowHoldSlider.getBottom(), highHoldSlider.getBottom())), juce::Point<int>(getRight(), getBottom()));

    auto logoBandWidthInThird = logoBand.getWidth() / 3;
    auto logoBandLeft = logoBand.removeFromLeft(logoBandWidthInThird);
    auto logoBandMiddle = logoBand.removeFromLeft(logoBandWidthInThird);
    auto logoBandRight = logoBand;

    rectangles.push_back(logoBandLeft);
    rectangles.push_back(logoBandMiddle);
    rectangles.push_back(logoBandRight);

    //lowMuteButton.setBounds(bottomLeft.getX(), bottomLeft.getY(), 50,25);
    //lowMuteButton.setCentrePosition(bottomLeft.getCentre());
    coveLogoButton.setBounds(logoBandRight.reduced(20));
    coveLogoButton.setTopRightPosition(getLocalBounds().getRight(), 0);
    coveLogoButton.setCentrePosition(coveLogoButton.getBounds().getCentreX(), logoBandMiddle.getCentreY());

    versionLabel.setBounds(logoBandRight);

    splitLogoButton.setBounds(logoBandLeft);
    auto logoBandMiddleSize = logoBandMiddle.reduced(logoBandMiddle.getWidth() / 3, logoBandMiddle.getHeight() / 3);

    advancedMenuButton.setSize(logoBandMiddleSize.getWidth(), logoBandMiddleSize.getHeight());

    advancedMenuButton.setBounds(logoBandMiddleSize);
    
    //highMuteButton.setBounds(bottomRight.getX(), bottomRight.getY(), 50, 25);
    //highMuteButton.setCentrePosition(bottomRight.getCentre());
    

}
