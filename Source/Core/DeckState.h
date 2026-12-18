#pragma once

#include <JuceHeader.h>
#include <vector>

namespace igniter
{
struct CuePoint
{
    juce::String name;
    double positionSeconds = 0.0;
    juce::Colour colour = juce::Colours::orange;
};

struct LoopRegion
{
    double startSeconds = 0.0;
    double endSeconds = 0.0;
    bool enabled = false;
};

struct DeckState
{
    juce::String trackId;
    bool loaded = false;
    bool playing = false;
    bool muted = false;
    double gain = 1.0;
    double pitchPercent = 0.0;
    double playbackPositionSeconds = 0.0;
    double detectedBpm = 0.0;
    double targetBpm = 0.0;
    juce::String musicalKey;
    std::vector<CuePoint> hotCues;
    LoopRegion loop;
};
}
