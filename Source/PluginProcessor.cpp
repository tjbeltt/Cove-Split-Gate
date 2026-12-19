/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "math.h"
#include "SliderUtils.h"


float calcLogSkew(float min, float max) // skew factor algorithm from jucestepbystep.wordpress.com/logarithmic-sliders/
{
    float mid = sqrtf(min * max);
    float output = (log10(.5) / log10((mid - min) / (max - min)));
    return output;
}

AudioProcessorValueTreeState::ParameterLayout createParameterLayout() { // Default parameter layout
    // One linked set of controls drives both bands.
    // (Parameter IDs changed from the old per-band layout, so sessions saved with the old UI will load at defaults.)
    auto attackMsMin = .3f;
    auto attackMsMax = 200.f;
    auto releaseMsMin = 30.f;
    auto releaseMsMax = 500.f;
    auto ratioLow = 1.0f;
    auto ratioHigh = 30.0f;

    std::vector < std::unique_ptr<RangedAudioParameter>> params;

    // Attributes -------------------------------------------------------------------------------------------------------------------------------------------------
    auto frequencyAttribute = AudioParameterFloatAttributes()
        .withStringFromValueFunction([](auto x, auto) {
            if (x < 1000.0f)
                return juce::String(juce::roundToInt(x)) + " Hz";
            return juce::String(x / 1000.0f, 2) + " kHz";
        })
        .withValueFromStringFunction([](const juce::String& text) {
            float v = text.getFloatValue();
            if (text.containsIgnoreCase("k"))
                v *= 1000.0f;
            return v;
        });

    auto timeAttribute = AudioParameterFloatAttributes().withStringFromValueFunction([](auto x, auto) {
        if (x < 10) {
            return juce::String(x, 2) + juce::String(" ms");
        }
        else if (x < 100 && x >= 10) {
            return juce::String(x, 1) + juce::String(" ms");
        }
        else {
            return juce::String((double)juce::roundToInt(x), 0, false) + juce::String(" ms");
        }
        });

    auto thresholdAttribute = AudioParameterFloatAttributes().withStringFromValueFunction([](auto x, auto) {
        return juce::String(x, 1) + " dB";
        });

    auto offsetAttribute = AudioParameterFloatAttributes().withStringFromValueFunction([](auto x, auto) {
        return juce::String(x > 0.0f ? "+" : "") + juce::String(x, 1) + " dB";
        });

    auto ratioAttribute = AudioParameterFloatAttributes().withStringFromValueFunction([](auto x, auto) {
        return juce::String(double(x), 1, false) + ":1";
        });

    auto cleanupAttribute = AudioParameterFloatAttributes().withStringFromValueFunction([](auto x, auto) {
        return juce::String(juce::roundToInt(x)) + " %";
        });

    auto muteAttribute = AudioParameterBoolAttributes().withStringFromValueFunction([](auto x, auto) { return x ? "Mute" : "Disabled"; });

    // Parameters --------------------------------------------------------------------------------------------------------------------------------------------
    params.push_back(std::make_unique<AudioParameterFloat>("crossover", "Crossover Frequency", logRange(20.f, 20000.f), 633.f, frequencyAttribute));

    // Threshold is stored in dB (linear in dB): fully left = -80 dB, fully right = +12 dB
    params.push_back(std::make_unique<AudioParameterFloat>("threshold", "Threshold", juce::NormalisableRange<float>(-80.f, 12.f, 0.1f), -45.f, thresholdAttribute));

    // Low band threshold = shared threshold + this offset (clamped to the threshold range).
    // 0 dB = bands linked, which is the default.
    params.push_back(std::make_unique<AudioParameterFloat>("lowThresholdOffset", "Low Threshold Offset", juce::NormalisableRange<float>(-92.f, 92.f, 0.1f), 0.f, offsetAttribute));
    params.push_back(std::make_unique<AudioParameterFloat>("ratio", "Ratio", logRange(ratioLow, ratioHigh), 2.0f, ratioAttribute));
    params.push_back(std::make_unique<AudioParameterFloat>("cleanup", "Cleanup", juce::NormalisableRange<float>(0.f, 100.f, 0.1f), 0.f, cleanupAttribute));
    params.push_back(std::make_unique<AudioParameterFloat>("attack", "Attack", logRange(attackMsMin, attackMsMax), 1.f, timeAttribute));
    params.push_back(std::make_unique<AudioParameterFloat>("release", "Release", logRange(releaseMsMin, releaseMsMax), 50.f, timeAttribute));

    params.push_back(std::make_unique<AudioParameterBool>("lowMute", "Low Mute", false, muteAttribute));
    params.push_back(std::make_unique<AudioParameterBool>("highMute", "High Mute", false, muteAttribute));

    return { params.begin(), params.end() };
}

AudioProcessorValueTreeState::ParameterLayout createHiddenParameterLayout() { // Layout for non-automatable parameters
    std::vector < std::unique_ptr<RangedAudioParameter>> params;
    auto bypassAttribute = AudioParameterBoolAttributes().withStringFromValueFunction([](auto x, auto) { return x ? "On" : "Off"; });

    params.push_back(std::make_unique<AudioParameterFloat>("waveformGain", "WaveformGain", Decibels::decibelsToGain(-25.0), Decibels::decibelsToGain(50.0), Decibels::decibelsToGain(25.0)));
    params.push_back(std::make_unique<AudioParameterBool>("waveformStereo", "WaveformStereo", false, bypassAttribute));
    params.push_back(std::make_unique<AudioParameterFloat>("waveformSpeed", "WaveformSpeed", logRange(0.1f, 4.0f), 2.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
CoveSplitGateAudioProcessor::CoveSplitGateAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
    : AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
    )
#endif
    , dummyProcessor(), vts(*this, nullptr, "PARAMS", createParameterLayout()),
    hiddenVts(dummyProcessor, nullptr, "HIDDENPARAMS", createHiddenParameterLayout()),
    cBuffer_LowPre(cBufferSize), cBuffer_HighPre(cBufferSize), cBuffer_LowPost(cBufferSize), cBuffer_HighPost(cBufferSize)
    
{
    // set global parameters with value from vts
    crossoverParam = vts.getRawParameterValue("crossover");
    thresholdParam = vts.getRawParameterValue("threshold");
    lowThresholdOffsetParam = vts.getRawParameterValue("lowThresholdOffset");
    ratioParam = vts.getRawParameterValue("ratio");
    cleanupParam = vts.getRawParameterValue("cleanup");
    attackParam = vts.getRawParameterValue("attack");
    releaseParam = vts.getRawParameterValue("release");
    lowMute = vts.getRawParameterValue("lowMute");
    highMute = vts.getRawParameterValue("highMute");

    waveformGain = hiddenVts.getRawParameterValue("waveformGain");

    lp.setType(dsp::LinkwitzRileyFilterType::lowpass);
    hp.setType(dsp::LinkwitzRileyFilterType::highpass);
}

CoveSplitGateAudioProcessor::~CoveSplitGateAudioProcessor()
{
}

SharedCircularBuffer& CoveSplitGateAudioProcessor::getCircularBuffer(Band band, PreOrPost when)
{
    
        if (when == PreOrPost::preGate) {
            switch (band) { // check which band we are pushing buffer to
            case Band::low:
                return cBuffer_LowPre; // push relevant buffer
                break;
            case Band::high:
                return cBuffer_HighPre; // push relevant buffer
                break;
            }
        }
        else if (when == PreOrPost::postGate)
        {
            switch (band) { // check which band we are pushing buffer to
            case Band::low:
                return cBuffer_LowPost; // push relevant buffer
                break;
            case Band::high:
                return cBuffer_HighPost; // push relevant buffer
                break;
            }
        }
}

//==============================================================================
const juce::String CoveSplitGateAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool CoveSplitGateAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CoveSplitGateAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CoveSplitGateAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CoveSplitGateAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int CoveSplitGateAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int CoveSplitGateAudioProcessor::getCurrentProgram()
{
    return 0;
}

void CoveSplitGateAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String CoveSplitGateAudioProcessor::getProgramName (int index)
{
    return {};
}

void CoveSplitGateAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void CoveSplitGateAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{

    spec.sampleRate = sampleRate;
    spec.numChannels = getNumOutputChannels();
    spec.maximumBlockSize = samplesPerBlock;

    lp.prepare(spec);
    hp.prepare(spec);

    lowGate.prepare(spec.sampleRate, spec.maximumBlockSize);
    highGate.prepare(spec.sampleRate, spec.maximumBlockSize);

    for (auto& buffer : filterBuffers)
    {
        buffer.setSize(spec.numChannels, samplesPerBlock);
        buffer.clear();
    }

    lowGateBuffer.setSize(spec.numChannels, samplesPerBlock);
    highGateBuffer.setSize(spec.numChannels, samplesPerBlock);
    lowGateBuffer.clear();
    highGateBuffer.clear();
    
    lowBandRMSLeft.setCurrentAndTargetValue(-100.f);
    lowBandRMSRight.setCurrentAndTargetValue(-100.f);
    highBandRMSLeft.setCurrentAndTargetValue(-100.f);
    highBandRMSRight.setCurrentAndTargetValue(-100.f);

    
}

void CoveSplitGateAudioProcessor::releaseResources()
{
    lowGateBuffer.clear();
    highGateBuffer.clear();
    for (int i = 0; i < filterBuffers.size(); i++) {
        filterBuffers[i].clear();
    }

}

AudioProcessorValueTreeState& CoveSplitGateAudioProcessor::getVts(bool shouldReturnHiddenVTS) {
    if (!shouldReturnHiddenVTS)
        return vts;

    if (shouldReturnHiddenVTS)
        return hiddenVts;
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CoveSplitGateAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void CoveSplitGateAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{

    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    auto numSamples = buffer.getNumSamples();
    auto numChannels = buffer.getNumChannels();

    lp.setCutoffFrequency(*crossoverParam);
    hp.setCutoffFrequency(*crossoverParam);

    // In case we have more outputs than inputs, this code clears any output
    // channels that didn't contain input data, (because these aren't
    // guaranteed to be empty - they may contain garbage).
    // This is here to avoid people getting screaming feedback
    // when they first compile a plugin, but obviously you don't need to keep
    // this code if your algorithm always overwrites all the output channels.
    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    for (auto& fb : filterBuffers) // Copy input buffer to all filter buffers
    { fb = buffer; }

    // Set up Filter Buffers

    auto fb0Block = juce::dsp::AudioBlock<float>(filterBuffers[0]);
    auto fb1Block = juce::dsp::AudioBlock<float>(filterBuffers[1]);
    auto fb0Context = juce::dsp::ProcessContextReplacing<float>(fb0Block);
    auto fb1Context = juce::dsp::ProcessContextReplacing<float>(fb1Block);

    // Set Gate Params
    // Both bands share threshold / attack / release. The high band uses Ratio directly;
    // the low band sits at 1:1 until Cleanup raises it.
    const float thresholdDb = thresholdParam->load();
    const float lowThresholdDb = juce::jlimit(-80.0f, 12.0f, thresholdDb + lowThresholdOffsetParam->load());
    const float thresholdGain = Decibels::decibelsToGain(thresholdDb);
    const float lowThresholdGain = Decibels::decibelsToGain(lowThresholdDb);
    const float attackMs = attackParam->load();
    const float releaseMs = releaseParam->load();
    const float highRatioValue = ratioParam->load();
    const float cleanupAmount = juce::jlimit(0.0f, 1.0f, cleanupParam->load() / 100.0f);
    const float lowRatioValue = 1.0f + std::pow(cleanupAmount, cleanupCurve) * (cleanupMaxRatio - 1.0f);

    lowGate.setParameters(lowThresholdGain, lowRatioValue, attackMs, releaseMs, fixedHoldMs);
    highGate.setParameters(thresholdGain, highRatioValue, attackMs, releaseMs, fixedHoldMs);

    // Process Filters
    lp.process(fb0Context);
    hp.process(fb1Context);

    fb0Context.getInputBlock().copyTo(lowGateBuffer);
    fb1Context.getInputBlock().copyTo(highGateBuffer);

    // Process Expanders
    lowGate.process(lowGateBuffer);
    highGate.process(highGateBuffer);

    // Publish gain reduction for the editor's ring meter (worst of the two channels)
    {
        const auto lowGR = lowGate.getGainReduction();
        const auto highGR = highGate.getGainReduction();
        lowGainReductionDb.store(juce::jlimit(0.0f, 60.0f, juce::jmax(lowGR[0], lowGR[1])));
        highGainReductionDb.store(juce::jlimit(0.0f, 60.0f, juce::jmax(highGR[0], highGR[1])));
    }

    fb0Context.getOutputBlock().copyFrom(lowGateBuffer);
    fb1Context.getOutputBlock().copyFrom(highGateBuffer);

    buffer.clear();

    // sum filters back together
    auto addFilterBand = [nc = numChannels, ns = numSamples](auto& inputBuffer, const auto& source)
        {
            for (auto i = 0; i < nc; i++)
            {
                inputBuffer.addFrom(i, 0, source, i, 0, ns);
            }
        };

    
    // If not muted, add band to output buffer
    if (*lowMute < 0.5f) {
        addFilterBand(buffer, filterBuffers[0]); // add low band to output buffer if mute is not enabled
        //if (waveformGain != nullptr) filterBuffers[0].applyGain(waveformGainValue);
    }
    if (*highMute < 0.5f) {
        addFilterBand(buffer, filterBuffers[1]); // add high band to output buffer if mute is not enabled
        //if (waveformGain != nullptr) filterBuffers[1].applyGain(waveformGainValue);
    }
}

float CoveSplitGateAudioProcessor::getRmsValue(Channel channel, Band band) const
{
    switch (band) {
    case CoveSplitGateAudioProcessor::Band::low:
        if (channel == Channel::left)
            return lowBandRMSLeft.getCurrentValue();
        if (channel == Channel::right)
            return lowBandRMSRight.getCurrentValue();
        break;
    case CoveSplitGateAudioProcessor::Band::high:
        if (channel == Channel::left)
            return highBandRMSLeft.getCurrentValue();
        if (channel == Channel::right)
            return highBandRMSRight.getCurrentValue();
        break;
    }
}
    
float CoveSplitGateAudioProcessor::getGainReductionDb(Band band) const
{
    return band == Band::low ? lowGainReductionDb.load() : highGainReductionDb.load();
}

const size_t CoveSplitGateAudioProcessor::getCBufferSize()
{
    return cBufferSize;
}

//==============================================================================
bool CoveSplitGateAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* CoveSplitGateAudioProcessor::createEditor()
{
    return new CoveSplitGateAudioProcessorEditor (*this);
    //return new GenericAudioProcessorEditor(*this); // return generic editor
}

//==============================================================================
void CoveSplitGateAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto xml{ std::make_unique<juce::XmlElement>("SPLITGATE")};

    std::unique_ptr<juce::XmlElement> mainStateXML(vts.copyState().createXml());
    xml->addChildElement(mainStateXML.release()); // added to <STATE> tag

    std::unique_ptr<juce::XmlElement> hiddenStateXML(hiddenVts.copyState().createXml()); // added to <UA_STATE> tag
    xml->addChildElement(hiddenStateXML.release());

    copyXmlToBinary(*xml, destData);
}


void CoveSplitGateAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml{ getXmlFromBinary(data, sizeInBytes) };

    if (xml.get() != nullptr && xml->hasTagName("SPLITGATE")) {
        if (auto* mainStateXML = xml->getChildByName(vts.state.getType())) {
            vts.replaceState(juce::ValueTree::fromXml(*mainStateXML));
        }
        if (auto* hiddenStateXML = xml->getChildByName(hiddenVts.state.getType())) {
            hiddenVts.replaceState(juce::ValueTree::fromXml(*hiddenStateXML));
        }
    }

}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CoveSplitGateAudioProcessor();
}
