#!/usr/bin/env python3
"""Exercise Quantum Loop through real Sample Playback controls and audio."""
import argparse
import math
from pathlib import Path
import shutil
import struct
import tempfile
import wave

from desktop_perf_fx_check import run

ROOT = Path(__file__).resolve().parent.parent


def check(binary, output):
    with tempfile.TemporaryDirectory(prefix="st-quantum-") as directory:
        card = Path(directory)
        (card / "System").mkdir()
        shutil.copy(ROOT / "sd-card/System/version.txt", card / "System/version.txt")
        pcm = b"".join(struct.pack("<h", int(12000 * math.sin(i * 2 * math.pi * 220 / 44100)))
                       for i in range(8820))
        with wave.open(str(card / "short.wav"), "wb") as sample:
            sample.setparams((1, 2, 44100, 0, "NONE", "not compressed"))
            sample.writeframes(pcm)
        audit = card / "quantum.tsv"
        run(binary, card, f"""audit-frames {audit}
import 0 /short.wav
button S. Playback
button 6
button 7
button 7
button 7
button 7
press 0
wait 500
reset-audio-peak
wait 300
assert-audio-peak 100
button 3
encoder 13
button Up
button Down
button Delete
encoder 13
button 2
encoder 1
wait 750
reset-audio-peak
wait 200
assert-audio-peak 0 4
release 0
press 0
wait 300
reset-audio-peak
wait 50
assert-audio-peak 10
release 0
button 2
button Delete
button 3
button Delete
snapshot {card / 'quantum.bmp'}
button 6
button 7
wait 300
snapshot {card / 'slice.bmp'}
button 6
button 7
button 7
wait 5000
""")
        frames = [[(int(x), int(y), text) for line in frame.splitlines() if "\t" in line
                   for x, y, text in [line.split("\t", 2)]]
                  for frame in audit.read_text().split("frame\n")[1:]]
        quantum = [frame for frame in frames if (450, 451, "Freeze") in frame or
                   any(x == 450 and y >= 424 and text == "Freeze" for x, y, text in frame)]
        assert quantum, "Quantum Loop toolbar never appeared"
        for title in ("Preview", "Start", "Decay", "Variation", "Freeze", "Zoom"):
            assert any(any(text == title and y >= 424 for x, y, text in frame)
                       for frame in quantum), title
        text = {text for frame in quantum for x, y, text in frame}
        assert {"Infinite", "0.5 s", "50%", "63%", "64%"} <= text, text
        assert any(any(text == "Adjust" and y >= 424 for _, y, text in frame)
                   for frame in frames), "Slice controls were not restored"
        output.mkdir(parents=True, exist_ok=True)
        shutil.copy(card / "quantum.bmp", output / "quantum-loop.bmp")
        shutil.copy(audit, output / "quantum-loop.tsv")
        print("Quantum Loop playback, live controls, decay, retrigger and Slice navigation passed")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("binary", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / "build/desktop")
    args = parser.parse_args()
    check(args.binary.resolve(), args.output.resolve())
