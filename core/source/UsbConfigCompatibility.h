#pragma once
#include <cstdint>

namespace usbConfigCompatibility
{
// The pre-Speed common group was four bytes on every model. Interim SideTracker
// v11 used two extra bytes for Perf FX Mix; they are not USB Speed data.
constexpr uint16_t kLegacyCommonBytes = 4;
constexpr uint16_t kInlineMixCommonBytes = 6;
constexpr uint8_t upgradeLegacyImxAudioMode(uint8_t mode)
{
    return mode == 2 ? 3 : mode == 3 ? 5 : mode;
}
}
