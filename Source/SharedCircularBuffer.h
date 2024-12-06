#pragma once

#include <juce_core/juce_core.h>
#include <atomic>

class SharedCircularBuffer
{
public:
    SharedCircularBuffer(size_t bufferSize)
        : bufferSize(bufferSize),
        writeIndex(0),
        readIndex(0),
        dataLeft(bufferSize, 0.0f),
        dataRight(bufferSize, 0.0f)
    {
    }

    // Write stereo samples into the buffer
    void write(const float* leftChannel, const float* rightChannel, size_t numSamples)
    {
        for (size_t i = 0; i < numSamples; ++i)
        {
            size_t currentIndex = (writeIndex + i) % bufferSize;

            dataLeft[currentIndex] = leftChannel[i];
            dataRight[currentIndex] = rightChannel[i];
        }

        writeIndex = (writeIndex + numSamples) % bufferSize;
    }

    // Read stereo samples from the buffer
    size_t read(float* leftChannel, float* rightChannel, size_t numSamples)
    {
        size_t samplesToRead = juce::jmin(numSamples, availableToRead());

        for (size_t i = 0; i < samplesToRead; ++i)
        {
            size_t currentIndex = (readIndex + i) % bufferSize;

            leftChannel[i] = dataLeft[currentIndex];
            rightChannel[i] = dataRight[currentIndex];
        }

        readIndex = (readIndex + samplesToRead) % bufferSize;
        return samplesToRead;
    }

    // Get the number of samples available for reading
    size_t availableToRead() const
    {
        if (writeIndex >= readIndex)
            return writeIndex - readIndex;

        return bufferSize - (readIndex - writeIndex);
    }

private:
    size_t bufferSize;
    std::atomic<size_t> writeIndex;
    std::atomic<size_t> readIndex;

    std::vector<float> dataLeft;
    std::vector<float> dataRight;
};
