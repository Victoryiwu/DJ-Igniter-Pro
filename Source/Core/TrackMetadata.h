#pragma once

#include <JuceHeader.h>

namespace igniter
{
struct TrackMetadata
{
    juce::String id;
    juce::File source;
    juce::String title;
    juce::String artist;
    juce::String album;
    juce::String genre;
    juce::String musicalKey;
    double durationSeconds = 0.0;
    double bpm = 0.0;
    double sampleRate = 0.0;
    int channels = 0;
    bool bpmAnalysed = false;
    bool keyAnalysed = false;
    bool waveformCached = false;
};
}
