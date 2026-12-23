#pragma once

#include "mtStructs.h"
#include <array>

// Screen order is independent of the IDs saved in instruments and projects.
namespace samplePlaybackModes
{
inline constexpr std::array<instrumentPlayMode, playModeCount> order = {
    playModeSingleShot, playModeLoopForward, playModeLoopBackward, playModePingpong,
    playModeQuantumLoop, playModeSlice, playModeBeatSlice, playModeWavetable, playModeGranular,
};

constexpr int indexOf(uint8_t mode)
{
    for (int i = 0; i < playModeCount; ++i)
        if (order[i] == mode) return i;
    return 0;
}

constexpr uint8_t at(int index)
{
    return order[index < 0 ? 0 : index >= playModeCount ? playModeCount - 1 : index];
}
}
