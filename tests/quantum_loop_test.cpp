#include "QuantumLoop.h"
#include "mtStructs.h"
#include <gtest/gtest.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

namespace
{
std::vector<int16_t> tone(unsigned length)
{
    std::vector<int16_t> samples(length);
    for (unsigned i = 0; i < length; ++i)
        samples[i] = 12000 * std::sin(i * 0.062689377f);
    return samples;
}
}

TEST(QuantumLoop, EmptyInvalidAndStoppedVoicesAreSilent)
{
    QuantumLoop voice;
    EXPECT_FALSE(voice.active());
    EXPECT_EQ(voice.next(1), 0);
    auto samples = tone(100);
    EXPECT_FALSE(voice.reset(nullptr, 100, 0, 100));
    EXPECT_FALSE(voice.reset(samples.data(), 0, 0, 100));
    EXPECT_FALSE(voice.reset(samples.data(), 100, 100, 100));
    EXPECT_FALSE(voice.reset(samples.data(), 100, 90, 10));
    EXPECT_TRUE(voice.reset(samples.data(), 100, 0, 100));
    voice.stop();
    EXPECT_FALSE(voice.active());
    EXPECT_EQ(voice.next(1), 0);
}

TEST(QuantumLoop, AttackPlaysTheSelectedPcmBeforeTheTransition)
{
    const auto samples = tone(10000);
    for (bool reverse : {false, true})
    {
        QuantumLoop voice;
        ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 100, 9000, reverse));
        for (unsigned i = 0; i < 8000; ++i)
            EXPECT_EQ(voice.next(1), samples[reverse ? 8999 - i : 100 + i]);
    }
}

TEST(QuantumLoop, SustainsAfterTheEndAndKeepsThePlayheadAtTheFreezePoint)
{
    const auto samples = tone(8192);
    QuantumLoop voice;
    ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 0, samples.size()));
    for (unsigned i = 0; i < samples.size(); ++i) voice.next(1);
    double energy = 0;
    for (unsigned i = 0; i < 44100; ++i)
    {
        const double value = voice.next(1);
        energy += value * value;
    }
    EXPECT_TRUE(voice.active());
    EXPECT_EQ(voice.position(), samples.size() - 1);
    EXPECT_GT(std::sqrt(energy / 44100), 100);
}

TEST(QuantumLoop, StereoChannelsKeepTheirTimingAndRemainIndependent)
{
    const auto left = tone(8192);
    auto right = left;
    for (auto& sample : right) sample = -sample;
    QuantumLoop l, r;
    ASSERT_TRUE(l.reset(left.data(), left.size(), 50, 8000, false, 17));
    ASSERT_TRUE(r.reset(right.data(), right.size(), 50, 8000, false, 17));
    for (unsigned i = 0; i < 24000; ++i)
        EXPECT_EQ(l.next(0.75f), -r.next(0.75f));
    l.stop();
    EXPECT_TRUE(r.active());
}

TEST(QuantumLoop, ProcessingOtherVoicesDoesNotChangeTheResult)
{
    const auto samples = tone(8192);
    QuantumLoop first, reference, other;
    ASSERT_TRUE(first.reset(samples.data(), samples.size(), 0, 8000, false, 5));
    ASSERT_TRUE(reference.reset(samples.data(), samples.size(), 0, 8000, false, 5));
    ASSERT_TRUE(other.reset(samples.data(), samples.size(), 0, 7000, true, 99));
    for (unsigned i = 0; i < 20000; ++i)
    {
        other.next(2);
        EXPECT_EQ(first.next(1), reference.next(1));
    }
}

TEST(QuantumLoop, ResetReproducesTheAttackAndTailWithoutOldVoiceState)
{
    const auto samples = tone(8192);
    QuantumLoop voice;
    std::vector<int16_t> first(16000);
    ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 0, 8000, false, 42));
    for (auto& sample : first) sample = voice.next(1.5f);
    ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 0, 8000, false, 42));
    for (const auto sample : first) EXPECT_EQ(voice.next(1.5f), sample);
}

TEST(QuantumLoop, ShortSelectionsHighPitchesAndBothDirectionsStayInsideTheInput)
{
    for (unsigned length : {1u, 2u, 3u, 7u, 511u, 4097u})
        for (bool reverse : {false, true})
            for (float rate : {0.03125f, 1.0f, 3.7f, 128.0f})
            {
                // Exact allocation makes boundary reads visible to ASan.
                const auto samples = tone(length);
                QuantumLoop voice;
                ASSERT_TRUE(voice.reset(samples.data(), length, 0, length, reverse));
                for (unsigned i = 0; i < 4096; ++i)
                {
                    const int value = voice.next(rate, (i & 1) != 0);
                    EXPECT_LE(std::abs(value), 24000); // Includes bounded DC-blocker transients.
                    EXPECT_LT(voice.position(), length);
                }
            }
}

TEST(QuantumLoop, SamplesOutsideTheSelectionNeverContributeToTheSustain)
{
    auto a = tone(8192), b = a;
    std::fill(b.begin(), b.begin() + 1000, 32767);
    std::fill(b.begin() + 7000, b.end(), -32768);
    QuantumLoop first, second;
    ASSERT_TRUE(first.reset(a.data(), a.size(), 1000, 7000));
    ASSERT_TRUE(second.reset(b.data(), b.size(), 1000, 7000));
    for (unsigned i = 0; i < 20000; ++i) EXPECT_EQ(first.next(1), second.next(1));
}

TEST(QuantumLoop, SilenceAndInvalidPitchInputsRemainSafe)
{
    const std::array<int16_t, 128> silence{};
    QuantumLoop voice;
    ASSERT_TRUE(voice.reset(silence.data(), silence.size(), 0, UINT32_MAX));
    for (float rate : {0.0f, -1.0f, std::numeric_limits<float>::infinity(),
                       std::numeric_limits<float>::quiet_NaN()})
        for (unsigned i = 0; i < 256; ++i) EXPECT_EQ(voice.next(rate), 0);
}

TEST(QuantumLoop, TransitionIsSmoothAndFrozenDcDecaysToSilence)
{
    const std::vector<int16_t> samples(8192, 16000);
    QuantumLoop voice;
    ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 0, samples.size()));
    int previous = voice.next(1);
    for (unsigned i = 1; i < 24000; ++i)
    {
        const int value = voice.next(1);
        EXPECT_LE(std::abs(value - previous), 100);
        previous = value;
    }
    EXPECT_NEAR(previous, 0, 1);
}

TEST(QuantumLoop, ModeRoundTripsInTheExistingInstrumentLayout)
{
    static_assert(playModeGranular == 7 && playModeQuantumLoop == 8);
    static_assert(sizeof(strInstrument) == 372);
    static_assert(sizeof(QuantumLoop) <= 128, "Keep voice state small on Original Tracker");
    auto original = defaultInstrumentParams;
    original.playMode = playModeQuantumLoop;
    original.startPoint = 1000;
    original.endPoint = 42000;
    std::array<unsigned char, sizeof(strInstrument)> bytes;
    std::memcpy(bytes.data(), &original, bytes.size());
    strInstrument restored;
    std::memcpy(&restored, bytes.data(), bytes.size());
    EXPECT_EQ(restored.playMode, playModeQuantumLoop);
    EXPECT_EQ(restored.startPoint, 1000);
    EXPECT_EQ(restored.endPoint, 42000);
    EXPECT_FALSE(isPlayModeStreamable(restored.playMode));
    EXPECT_TRUE(isPlayModeStreamable(playModeSingleShot));
    EXPECT_TRUE(isPlayModeStreamable(playModeLoopForward));
}

TEST(QuantumLoop, DecayStartsAtFreezeAndItsDurationIsIndependentOfPitch)
{
    const auto samples = tone(4096);
    for (float rate : {1.0f, 2.0f})
    {
        QuantumLoop voice;
        ASSERT_TRUE(voice.reset(samples.data(), samples.size(), 0, samples.size()));
        voice.setDecay(0.5f, 1000); // 500 output frames, regardless of playback pitch.
        for (unsigned i = 0; i < unsigned(samples.size() / rate); ++i) voice.next(rate);
        EXPECT_FALSE(voice.finished());
        for (unsigned i = 0; i < 490; ++i) voice.next(rate);
        EXPECT_FALSE(voice.finished());
        for (unsigned i = 0; i < 20; ++i) voice.next(rate);
        EXPECT_TRUE(voice.finished());
        EXPECT_EQ(voice.next(rate), 0);
    }
}

TEST(QuantumLoop, VariationChangesTheSustainWithoutChangingTheOriginalAttack)
{
    const auto samples = tone(16384);
    QuantumLoop tight, diffuse;
    ASSERT_TRUE(tight.reset(samples.data(), samples.size(), 0, samples.size(), false, 1, 0));
    ASSERT_TRUE(diffuse.reset(samples.data(), samples.size(), 0, samples.size(), false, 1, 100));
    for (unsigned i = 0; i < samples.size() - 512; ++i)
        EXPECT_EQ(tight.next(1), diffuse.next(1));
    unsigned different = 0;
    for (unsigned i = 0; i < 20000; ++i) different += tight.next(1) != diffuse.next(1);
    EXPECT_GT(different, 1000);
}

TEST(QuantumLoop, LiveVariationAndDecayChangesKeepStereoAndShortSelectionsSafe)
{
    for (unsigned length : {1u, 7u, 511u, 4097u})
    {
        const auto samples = tone(length);
        QuantumLoop left, right;
        ASSERT_TRUE(left.reset(samples.data(), length, 0, length));
        ASSERT_TRUE(right.reset(samples.data(), length, 0, length));
        for (unsigned i = 0; i < 16000; ++i)
        {
            if (i % 128 == 0)
            {
                const auto variation = uint8_t((i / 128) % 2 ? 0 : 100);
                left.setVariation(variation);
                right.setVariation(variation);
                const float decay = (i / 128) % 2 ? 60.0f : 0;
                left.setDecay(decay);
                right.setDecay(decay);
            }
            EXPECT_EQ(left.next(3.7f), right.next(3.7f));
        }
    }
}

TEST(QuantumLoop, ControlsRoundTripWithoutTouchingOtherModesOrStreamingPreference)
{
    auto instrument = defaultInstrumentParams;
    EXPECT_EQ(instrument.quantumDecay(), 0);
    EXPECT_EQ(instrument.quantumVariation(), 50);
    instrument.setStreamPreferred(true);
    instrument.setQuantumSettings(19, 82);
    EXPECT_TRUE(instrument.isStreamPreferred());
    EXPECT_EQ(instrument.loopPoint1, defaultInstrumentParams.loopPoint1);
    EXPECT_EQ(instrument.loopPoint2, defaultInstrumentParams.loopPoint2);
    EXPECT_EQ(instrument.granular.grainLength, defaultInstrumentParams.granular.grainLength);
    std::array<unsigned char, sizeof(strInstrument)> bytes;
    std::memcpy(bytes.data(), &instrument, bytes.size());
    strInstrument loaded;
    std::memcpy(&loaded, bytes.data(), bytes.size());
    EXPECT_EQ(loaded.quantumDecay(), 19);
    EXPECT_EQ(loaded.quantumVariation(), 82);
    loaded.setStreamPreferred(false);
    EXPECT_EQ(loaded.quantumDecay(), 19);
    EXPECT_EQ(loaded.quantumVariation(), 82);
    loaded.setQuantumSettings(255, 255);
    EXPECT_EQ(loaded.quantumDecay(), 120);
    EXPECT_EQ(loaded.quantumVariation(), 100);
    loaded.name[1] = char(255);
    EXPECT_EQ(loaded.quantumDecay(), 0);
    EXPECT_EQ(loaded.quantumVariation(), 50);
}

TEST(QuantumLoop, ZeroVariationRepeatsTheSameWindowRegardlessOfRandomSeed)
{
    const auto samples = tone(16384);
    QuantumLoop first, second;
    ASSERT_TRUE(first.reset(samples.data(), samples.size(), 0, samples.size(), false, 1, 0));
    ASSERT_TRUE(second.reset(samples.data(), samples.size(), 0, samples.size(), false, 999, 0));
    for (unsigned i = 0; i < 24000; ++i) EXPECT_EQ(first.next(1), second.next(1));
}

TEST(QuantumLoop, VariationIntroducesPositionDifferencesBetweenSeeds)
{
    const auto samples = tone(16384);
    QuantumLoop first, second;
    ASSERT_TRUE(first.reset(samples.data(), samples.size(), 0, samples.size(), false, 1, 100));
    ASSERT_TRUE(second.reset(samples.data(), samples.size(), 0, samples.size(), false, 999, 100));
    for (unsigned i = 0; i < samples.size(); ++i)
    {
        first.next(1);
        second.next(1);
    }
    unsigned different = 0;
    for (unsigned i = 0; i < 8192; ++i) different += first.next(1) != second.next(1);
    EXPECT_GT(different, 1000);
}
