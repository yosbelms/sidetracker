#include "Audio.h"
#include "play_memory.h"
#include <algorithm>
#include <cr_section_macros.h>

AUDIO_CORE_FLASH void AudioPlayMemory::playQuantumLoop(uint8_t instrIdx, int8_t note)
{
    // Reuse point snapping, forced start/end, stereo point sharing and tuning.
    // Keep initialization atomic with respect to the audio callback. The nested
    // interrupt guards in playSingleShot are reference-counted by the platform.
    AudioNoInterrupts();
    quantumLoop.stop();
    instrIdx = std::min<uint8_t>(instrIdx, kSampleInstrumentsCount - 1);
    // Reject a pre-cache before point snapping or sample pointer arithmetic.
    // Normal mode selection and file loading promote Quantum instruments to RAM.
    if (mtProject.sampleMemory[instrIdx].isStreamed)
    {
        stop();
        AudioInterrupts();
        return;
    }
    playSingleShot(instrIdx, note);
    if (playing)
    {
        if (!quantumLoop.reset((const int16_t*)currentStartAddress, currentSampleLength,
                               pointsInSamples.start, pointsInSamples.end,
                               reverseDirectionFlag != 0, currentInstrIdx + 1u,
                               mtProject.instrument[currentInstrIdx].quantumVariation()))
        {
            playing = 0;
        }
        else
        {
            const auto& instrument = mtProject.instrument[currentInstrIdx];
            quantumDecaySetting = instrument.quantumDecay();
            quantumVariationSetting = instrument.quantumVariation();
            quantumLoop.setDecay(quantumDecaySetting * 0.5f, AUDIO_SAMPLE_RATE_EXACT);
            quantumLoop.setVariation(quantumVariationSetting);
        }
    }
    AudioInterrupts();
}

AUDIO_CORE_RAM audio_block_t* AudioPlayMemory::updateQuantumLoop()
{
    if (!playing || !quantumLoop.active()) return nullptr;
    audio_block_t* block = allocate();
    if (!block) return nullptr;
    const auto& instrument = mtProject.instrument[currentInstrIdx];
    const uint8_t decay = instrument.quantumDecay();
    const uint8_t variation = instrument.quantumVariation();
    if (decay != quantumDecaySetting)
    {
        quantumLoop.setDecay(decay * 0.5f, AUDIO_SAMPLE_RATE_EXACT);
        quantumDecaySetting = decay;
    }
    if (variation != quantumVariationSetting)
    {
        quantumLoop.setVariation(variation);
        quantumVariationSetting = variation;
    }
    for (auto& sample : block->data)
    {
        if (constrainsInSamples.pitchSmoothing &&
            pitchSmoothingControlCounter < constrainsInSamples.pitchSmoothing)
        {
            pitchControl = std::clamp(pitchControl + pitchSmoothingControl,
                                      notes[MIN_NOTE], notes[MAX_NOTE - 1]);
            ++pitchSmoothingControlCounter;
        }
        sample = quantumLoop.next(pitchControl, enableInterpolation);
    }
    iPitchCounter = quantumLoop.position() - pointsInSamples.start;
    if (quantumLoop.finished())
    {
        playing = 0;
        quantumLoop.stop();
    }
    return block; // The existing amplitude envelope owns transmission and release.
}
