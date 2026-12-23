#include "QuantumLoop.h"
#include <algorithm>
#include <cmath>

extern "C" const int16_t AudioWaveformSine[257];

namespace
{
// A Hann window from Tracker's existing sine table, with linear interpolation.
float window(float phase)
{
    float index = phase * 256.0f + 64.0f;
    if (index >= 256.0f) index -= 256.0f;
    const auto i = static_cast<unsigned>(index);
    const float cosine = AudioWaveformSine[i] +
      (index - i) * (AudioWaveformSine[i + 1] - AudioWaveformSine[i]);
    return 0.5f - cosine * (0.5f / 32768.0f);
}
}

bool QuantumLoop::reset(const int16_t* samples, uint32_t frames, uint32_t start,
                        uint32_t finish, bool reverse, uint32_t seed, uint8_t variation)
{
    stop();
    begin = std::min(start, frames);
    end = std::min(finish, frames);
    cursor = 0;
    fraction = dc = 0;
    tailLevel = 1;
    decayStep = 0;
    backwards = reverse;
    random = seed ? seed : 1;
    if (!samples || begin >= end) return false;

    const uint32_t length = end - begin;
    // Keep the original ~46 ms window independent of Variation. Short
    // selections shorten it once at note-on; live edits never change duration.
    windowLength = std::max<uint32_t>(1, std::min<uint32_t>(2048, length / 2));
    setVariation(variation);
    fadeLength = std::max<uint32_t>(1, std::min<uint32_t>(512, length / 4));
    for (unsigned i = 0; i < 4; ++i)
    {
        heads[i].phase = i * 0.25f;
        heads[i].offset = regionStart + nextOffset();
    }
    data = samples;
    return true;
}

void QuantumLoop::setVariation(uint8_t percent)
{
    const uint32_t amount = std::min<uint8_t>(percent, 100);
    // At 0 all heads repeat the same window immediately before Freeze.
    // At 50 the 2048-frame spread matches the original default; at 100 it
    // reaches 8192 frames. Selection boundaries always limit the region.
    const uint32_t spread = (8192 * amount * amount) / 10000;
    const uint32_t length = end > begin ? end - begin : 0;
    regionLength = std::min(windowLength + spread, length);
    regionStart = length - regionLength;
    // Existing heads keep their offsets until a zero-weight restart.
}

void QuantumLoop::setDecay(float seconds, float sampleRate)
{
    if (!(sampleRate > 0) || !std::isfinite(sampleRate)) sampleRate = 44100;
    if (!(seconds > 0) || !std::isfinite(seconds)) seconds = 0;
    seconds = std::min(seconds, 60.0f);
    decayStep = seconds > 0 ? 1.0f / (seconds * sampleRate) : 0;
    restoreStep = 1.0f / (0.01f * sampleRate);
}

uint32_t QuantumLoop::nextOffset()
{
    // Local deterministic randomness: stereo channels use the same seed, so
    // their read heads stay aligned without sharing writable processor state.
    random ^= random << 13;
    random ^= random >> 17;
    random ^= random << 5;
    return random % (regionLength - windowLength + 1);
}

float QuantumLoop::read(uint32_t frame, float part, bool interpolate) const
{
    const uint32_t length = end - begin;
    frame = std::min(frame, length - 1);
    const uint32_t neighbour = std::min(frame + 1, length - 1);
    const uint32_t a = backwards ? end - 1 - frame : begin + frame;
    const uint32_t b = backwards ? end - 1 - neighbour : begin + neighbour;
    return interpolate ? data[a] + part * (static_cast<float>(data[b]) - data[a]) : data[a];
}

float QuantumLoop::sustain(float rate, bool interpolate)
{
    float sum = 0, weights = 0;
    const float increment = rate / windowLength;
    for (auto& head : heads)
    {
        const float local = head.phase * windowLength;
        const auto frame = static_cast<uint32_t>(local);
        const float weight = window(head.phase);
        sum += weight * read(head.offset + frame, local - frame, interpolate);
        weights += weight;
        head.phase += increment;
        if (head.phase >= 1.0f)
        {
            // Bounded even for a one-frame selection at the highest pitch.
            head.phase -= std::floor(head.phase);
            head.offset = regionStart + nextOffset();
        }
    }
    const float value = sum / weights;
    // Suppress DC in frozen material without filtering the original attack.
    dc += 0.002f * (value - dc);
    return value - dc;
}

int16_t QuantumLoop::next(float rate, bool interpolate)
{
    if (!active() || finished()) return 0;
    if (!(rate > 0) || !std::isfinite(rate)) rate = 1;
    rate = std::min(rate, 128.0f);
    const uint32_t length = end - begin;
    float value;
    if (cursor < length)
    {
        value = read(cursor, fraction, interpolate);
        const uint32_t remaining = length - cursor;
        if (remaining <= fadeLength)
        {
            const float blend = std::min(1.0f, (fadeLength - remaining + fraction) / fadeLength);
            value += blend * (sustain(rate, interpolate) - value);
        }
        fraction += rate;
        const auto advance = static_cast<uint32_t>(fraction);
        fraction -= advance;
        cursor += std::min(advance, remaining);
    }
    else
    {
        // Cubic fade reaches silence gently at the selected duration.
        value = sustain(rate, interpolate) * tailLevel * tailLevel * tailLevel;
        tailLevel = decayStep > 0 ? std::max(0.0f, tailLevel - decayStep)
                                 : std::min(1.0f, tailLevel + restoreStep);
    }
    return static_cast<int16_t>(std::clamp(value, -32768.0f, 32767.0f));
}

uint32_t QuantumLoop::position() const
{
    if (!active()) return 0;
    const uint32_t frame = std::min(cursor, end - begin - 1);
    return backwards ? end - 1 - frame : begin + frame;
}
