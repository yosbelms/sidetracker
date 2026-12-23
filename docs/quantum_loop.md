# Quantum Loop

**Sample Playback → Play Mode → Quantum Loop**, immediately after Pingpong Loop.
Plays the original attack, then sustains the sound just before the Freeze point.
Use it to extend a short instrument note, hold a vocal texture, or sustain a
recorded reverb tail. This playback mode keeps the source audio unchanged.

| Control | Use |
| --- | --- |
| **Preview (F1)** | Hold to audition; pads, MIDI and pattern notes also work. |
| **Start (F2)** | Set where playback begins. |
| **Decay (F3)** | Infinite, or 0.5–60 seconds in half-second steps. The fade begins at Freeze, independently of pitch and attack length. Default: Infinite. |
| **Variation (F4)** | 0–100%. At 0% the same window repeats; higher values choose fragments from a wider region before Freeze. Default: 50%. |
| **Freeze (F5)** | Set the endpoint where playback enters sustain. |
| **Zoom (F6)** | Zoom the waveform for precise point editing. |

Select a control and use the wheel or arrows. Delete resets Decay to Infinite
or Variation to 50%. Those two controls affect sounding notes; Start and Freeze
apply to the next note. The instrument amplitude envelope still controls the note.
Settings save with the instrument and project.

For a first try, choose a short sustained instrument sample, select Quantum Loop,
and hold Preview. Move Freeze into an audible part of the sample and retrigger.
Try Variation at 0%, 50% and 100%, then choose a timed Decay for a fading tail.

Samples must fit in RAM. Selecting Quantum Loop loads a streamed sample into RAM;
if memory is insufficient, the previous mode stays selected. Existing Granular,
Slice and Beat Slice modes remain available and their saved settings are preserved.

## Implementation and validation

The separate time-domain processor uses four overlapping Hann-windowed reads,
position variation, a short transition and DC suppression. Grain length stays
fixed near 46 ms at original pitch, shortened for small selections. Variation
changes take effect when each read head restarts. Stereo channels share timing
through deterministic seeds and keep independent state. Playback adds no audio
buffers, heap allocations, transforms or sample-length loops.

Mode ID 8 is independent of display order. The instrument structure stays 372 bytes;
settings occupy tagged, previously unused name bytes 0–2, preserving the stream
preference in byte 3. Untagged or invalid data uses Infinite / 50% defaults.
This is an original implementation, not a verified reproduction of Koala's DSP.
Hardware listening and CPU profiling are still required.
