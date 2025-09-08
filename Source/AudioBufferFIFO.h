/*
  ==============================================================================

    AudioBufferFIFO.h
    Created: 6 Feb 2025 9:40:01pm
    Author:  tjbac

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class AudioBufferFifo
{
public:
    AudioBufferFifo(int numChannels, int bufferSize)
        : abstractFifo(bufferSize),
        buffer(numChannels, bufferSize)
    {
    }

    void push(const float** channelData, int numChannels, int numSamples)
    {
        int start1, size1, start2, size2;
        abstractFifo.prepareToWrite(numSamples, start1, size1, start2, size2);

        if (size1 > 0)
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.copyFrom(ch, start1, channelData[ch], size1);

        if (size2 > 0)
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.copyFrom(ch, start2, channelData[ch] + size1, size2);

        abstractFifo.finishedWrite(size1 + size2);
    }

    void pull(juce::AudioBuffer<float>& destBuffer, int maxSamples)
    {
        int start1, size1, start2, size2;
        abstractFifo.prepareToRead(maxSamples, start1, size1, start2, size2);

        if (size1 > 0)
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                destBuffer.copyFrom(ch, 0, buffer, ch, start1, size1);

        if (size2 > 0)
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                destBuffer.copyFrom(ch, size1, buffer, ch, start2, size2);

        abstractFifo.finishedRead(size1 + size2);
    }

    int getNumAvailable() const { return abstractFifo.getNumReady(); }

private:
    juce::AbstractFifo abstractFifo;
    juce::AudioBuffer<float> buffer;
};
