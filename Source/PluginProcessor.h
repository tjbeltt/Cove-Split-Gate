/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <../Source/Gate.h>
#include <../Source/DummyProcessor.h>
#include <../Source/SharedCircularBuffer.h>
using namespace juce;
using namespace dsp;

//==============================================================================
/**
*/
class CoveSplitGateAudioProcessor  : public juce::AudioProcessor
{
public:
    enum Band { // to define which band of audio is being referenced
        low,
        high
    };

    enum Channel { // to define which channel of audio is being referenced
        left,
        right
    };

    enum PreOrPost {
        preGate,
        postGate
    };

    // Tuning for the "Cleanup" control. Cleanup (0-100 %) raises the LOW band's ratio from 1:1
    // (no expansion) toward cleanupMaxRatio, following a cubic curve so the first half of the
    // knob is very gentle.
    static constexpr float cleanupMaxRatio = 8.0f;
    static constexpr float cleanupCurve = 3.0f;
    static constexpr float fixedHoldMs = 50.0f; // Hold is no longer user-facing

    //==============================================================================
    CoveSplitGateAudioProcessor();
    ~CoveSplitGateAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    float getRmsValue(Channel channel, Band band) const;

    // Current gain reduction in dB (0 = none), updated every audio block, for the editor's ring meter
    float getGainReductionDb(Band band) const;
    AudioProcessorValueTreeState& getVts(bool shouldReturnHiddenVTS);

    SharedCircularBuffer& getCircularBuffer(Band band, PreOrPost when);

    const size_t getCBufferSize();

private:
    ProcessSpec spec;
    AudioProcessorValueTreeState vts;

    DummyProcessorAudioProcessor dummyProcessor; // Processor to use in hidden apvts to store gui elements
    AudioProcessorValueTreeState hiddenVts;

    // Linked controls: one set drives both bands
    std::atomic<float>* crossoverParam = nullptr;
    std::atomic<float>* thresholdParam = nullptr;
    std::atomic<float>* lowThresholdOffsetParam = nullptr; // dB added to the shared threshold for the LOW band only
    std::atomic<float>* ratioParam = nullptr;
    std::atomic<float>* cleanupParam = nullptr;
    std::atomic<float>* attackParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* lowMute = nullptr;
    std::atomic<float>* highMute = nullptr;

    std::atomic<float>* waveformGain = nullptr;

    std::atomic<float> lowGainReductionDb{ 0.0f }, highGainReductionDb{ 0.0f };

    LinkwitzRileyFilter<float> lp, hp;
    Gate lowGate, highGate;
    std::array<AudioBuffer<float>, 2> filterBuffers;
    juce::AudioBuffer<float> lowGateBuffer;
    juce::AudioBuffer<float> highGateBuffer;

    const int cBufferSize = 1024;
    SharedCircularBuffer cBuffer_LowPre, cBuffer_HighPre, cBuffer_LowPost, cBuffer_HighPost;

    LinearSmoothedValue<float> lowBandRMSLeft, lowBandRMSRight, highBandRMSLeft, highBandRMSRight;
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CoveSplitGateAudioProcessor)
};

