#include "UsbConfigCompatibility.h"
#include "mtStructs.h"
#include <gtest/gtest.h>
#include <cstddef>

TEST(UsbConfig, LegacyMultitrackSelectionsKeepTheirInputAndOutputDirections)
{
    EXPECT_EQ(usbConfigCompatibility::upgradeLegacyImxAudioMode(0), 0);
    EXPECT_EQ(usbConfigCompatibility::upgradeLegacyImxAudioMode(1), 1);
    EXPECT_EQ(usbConfigCompatibility::upgradeLegacyImxAudioMode(2), 3);
    EXPECT_EQ(usbConfigCompatibility::upgradeLegacyImxAudioMode(3), 5);
}

TEST(UsbConfig, NewSpeedFieldDoesNotMoveExistingCommonSettings)
{
    static_assert(offsetof(strMtConfig::strCommonValues, usbSpeedMode) == 4);
    static_assert(sizeof(strMtConfig::strCommonValues) == 6);
    static_assert(usbConfigCompatibility::kLegacyCommonBytes == 4);
    static_assert(usbConfigCompatibility::kInlineMixCommonBytes == 6);
}
