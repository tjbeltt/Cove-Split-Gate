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
        totalWritten += numSamples;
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
        totalRead += samplesToRead;
        return samplesToRead;
    }

    // Get the number of samples available for reading.
    // Deliberately computed from the unbounded write/read counters rather than the wrapped
    // writeIndex/readIndex: comparing wrapped indices can't distinguish "empty" from "exactly
    // one (or more) full laps behind" - if a write advances writeIndex by a multiple of
    // bufferSize, it lands back on readIndex and looks empty even though data was written.
    // This bites for real when numSamples per write (the host's audio block size) is 1024,
    // matching bufferSize exactly, and the reader never saw anything.
    size_t availableToRead() const
    {
        uint64_t written = totalWritten.load();
        uint64_t read = totalRead.load();
        uint64_t notYetRead = written - read;
        return static_cast<size_t>(juce::jmin<uint64_t>(notYetRead, static_cast<uint64_t>(bufferSize)));
    }

private:
    size_t bufferSize;
    std::atomic<size_t> writeIndex;
    std::atomic<size_t> readIndex;
    std::atomic<uint64_t> totalWritten{ 0 };
    std::atomic<uint64_t> totalRead{ 0 };

    std::vector<float> dataLeft;
    std::vector<float> dataRight;
};
