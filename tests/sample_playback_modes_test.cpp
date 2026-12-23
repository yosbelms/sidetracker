#include "SamplePlaybackModes.h"
#include <gtest/gtest.h>
#include <array>

TEST(SamplePlaybackModes, QuantumAppearsBetweenPingpongAndSlice)
{
    const int index = samplePlaybackModes::indexOf(playModePingpong);
    EXPECT_EQ(samplePlaybackModes::at(index + 1), playModeQuantumLoop);
    EXPECT_EQ(samplePlaybackModes::at(index + 2), playModeSlice);
    EXPECT_EQ(samplePlaybackModes::at(index + 3), playModeBeatSlice);
}

TEST(SamplePlaybackModes, EverySavedModeMapsToExactlyOneListEntry)
{
    std::array<bool, playModeCount> seen{};
    for (int index = 0; index < playModeCount; ++index)
    {
        const auto mode = samplePlaybackModes::at(index);
        ASSERT_LT(mode, playModeCount);
        EXPECT_FALSE(seen[mode]);
        seen[mode] = true;
        EXPECT_EQ(samplePlaybackModes::indexOf(mode), index);
    }
    for (bool present : seen) EXPECT_TRUE(present);
}

TEST(SamplePlaybackModes, NavigationClampsAtBothEnds)
{
    EXPECT_EQ(samplePlaybackModes::at(-4), playModeSingleShot);
    EXPECT_EQ(samplePlaybackModes::at(playModeCount + 4), playModeGranular);
    EXPECT_EQ(samplePlaybackModes::indexOf(255), 0);
}

TEST(SamplePlaybackModes, MovingTheListKeepsLegacyInstrumentIds)
{
    static_assert(playModeSlice == 4 && playModeBeatSlice == 5);
    static_assert(playModeWavetable == 6 && playModeGranular == 7);
    static_assert(playModeQuantumLoop == 8);
    EXPECT_EQ(samplePlaybackModes::at(samplePlaybackModes::indexOf(4)), playModeSlice);
    EXPECT_EQ(samplePlaybackModes::at(samplePlaybackModes::indexOf(5)), playModeBeatSlice);
}
