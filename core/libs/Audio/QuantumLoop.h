#pragma once

#include <cstdint>

// Independent, allocation-free texture sustain. This is an original time-domain
// implementation, not a port of Koala's unpublished Quantum Loop algorithm.
// A voice reads only the selected PCM region. Four fixed overlapping read heads
// diffuse its endpoint region. Variation controls the spread of read positions;
// Decay starts at Freeze, independently of pitch and the instrument envelope.
class QuantumLoop
{
  public:
    bool reset(const int16_t* samples, uint32_t frames, uint32_t start, uint32_t end,
               bool reverse = false, uint32_t seed = 1, uint8_t variation = 50);
    void setVariation(uint8_t percent);
    void setDecay(float seconds, float sampleRate = 44100.0f);
    bool finished() const { return cursor >= end - begin && tailLevel <= 0; }
    void stop() { data = nullptr; }
    bool active() const { return data != nullptr; }
    int16_t next(float rate, bool interpolate = true);
    uint32_t position() const;

  private:
    struct Head
    {
        float phase = 0;
        uint32_t offset = 0;
    } heads[4];
    const int16_t* data = nullptr;
    uint32_t begin = 0, end = 0, cursor = 0;
    uint32_t regionStart = 0, regionLength = 0, windowLength = 1, fadeLength = 1;
    uint32_t random = 1;
    float fraction = 0, dc = 0;
    float tailLevel = 1, decayStep = 0, restoreStep = 1.0f / 441.0f;
    bool backwards = false;

    uint32_t nextOffset();
    float read(uint32_t frame, float fraction, bool interpolate) const;
    float sustain(float rate, bool interpolate);
};
