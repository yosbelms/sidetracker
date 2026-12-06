#!/usr/bin/env python3
"""Exercise the Tracker+ desktop Instrument picker, synths and patch storage."""

from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile

from port_analog_synth_presets import fixed_float, integer, message


def select_part(part):
    return f"""button Pattern
press Instrument
wait 250
button pad {part}
release Instrument
button I. Params
"""


def run(binary, card, name, commands):
    script = card / f"{name}.txt"
    frames = card / f"{name}.tsv"
    script.write_text(f"audit-frames {frames}\n{commands}")
    subprocess.run(
        [str(binary), "--sd", str(card), "--script", str(script), "--scale", "1",
         "--screenshot", str(card / f"{name}.bmp")],
        check=True, timeout=60,
    )
    return {line.split("\t", 2)[2] for line in frames.read_text().splitlines()
            if line.count("\t") >= 2}


def check_badge(path, label, x, y, width, height, striped=False):
    data = path.read_bytes()
    offset = struct.unpack_from("<I", data, 10)[0]
    bmp_width, bmp_height = struct.unpack_from("<ii", data, 18)
    pixel_size = struct.unpack_from("<H", data, 28)[0] // 8
    stride = (bmp_width * pixel_size + 3) & ~3
    gray = b"\x31" * 3
    black = b"\x00" * 3

    def pixels(row):
        bitmap_row = bmp_height - 1 - row if bmp_height > 0 else row
        start = offset + bitmap_row * stride + x * pixel_size
        return [data[i:i + 3] for i in range(start, start + width * pixel_size, pixel_size)]

    rows = [pixels(row) for row in range(y, y + height)]
    if sum(min(pixel) >= 128 for row in rows for pixel in row) < 100:
        raise AssertionError(f"Missing {label} bitmap in {path.name}")
    if striped:
        if rows[0][0] == gray or rows[0][width // 2] != gray:
            raise AssertionError(f"Missing rounded logo-gray background on {label}")
        stripe_rows = [height // 2 + depth * (height // 2) // 10 for depth in (0, 2, 5, 9)]
        for row in stripe_rows:
            if sum(a == black and b == gray for a, b in zip(rows[row], rows[row - 1])) < width // 4:
                raise AssertionError(f"Missing thin logo stripe on {label} at row {row}")


def check_bundled_patches(binary, card):
    patches = binary.parent.parent / "SD" / "System/Synths/Patches"
    for part, (model, count) in enumerate((("MINI", 200), ("OBER", 100))):
        folder = patches / model
        if not folder.is_dir():
            continue
        names = {patch.stem for patch in folder.glob("*.patch")}
        if len(names) != count:
            raise AssertionError(f"Expected {count} {model} patches, found {len(names)}")
        if uppercase := sorted(name for name in names if name.isupper()):
            raise AssertionError(f"All-uppercase {model} patch names: {uppercase}")
        shutil.copytree(folder, card / "System/Synths/Patches" / model)
        commands = (select_part(part) + "button 6\nwait 250\nbutton Down\n"
                    + "button Down\nwait 25\n" * (count - 1)
                    + """reset-audio-peak
press 2
wait 200
assert-audio-peak 1
release 2
button 7
""")
        frames = run(binary, card, f"{model}-collection", commands)
        shown = {label.removesuffix(".patch") for label in frames}
        if missing := names - shown:
            raise AssertionError(f"Missing {model} patches in browser: {sorted(missing)}")


def check_j106(binary, card):
    patch_name = "Wide Strings"
    bundled_patch = binary.parent.parent / "SD" / "System/Synths/Patches" / "J106" / f"{patch_name}.patch"
    if not bundled_patch.is_file():
        raise AssertionError(f"Missing bundled J106 patch: {bundled_patch}")

    folder = card / "System/Synths/Patches" / "J106"
    folder.mkdir(parents=True)
    shutil.copyfile(bundled_patch, folder / bundled_patch.name)
    # The left four pads in each Patch Editor row select sections.
    chord = """reset-audio-peak
press pad 16
press pad 19
press pad 23
wait 450
assert-audio-peak 100
release pad 16
release pad 19
release pad 23
"""
    frames = run(binary, card, "j106-playback", select_part(0) + """button Left
encoder -99
encoder 1
button 1
encoder 3
button 6
button Down
button 0
button 7
""" + chord + """button 0
wait 12000
""")
    expected = {"J106", f"Edit Patch: {patch_name}", "Patch saved"}
    if missing := expected - frames:
        raise AssertionError(f"J106 did not load and save its bundled patch: {missing}")

    frames = run(binary, card, "j106-reopen", select_part(0) + "button 7\n" + chord)
    if f"Edit Patch: {patch_name}" not in frames:
        raise AssertionError("J106 and its patch did not survive reopening the project")


def check_workspace_type_collision(binary, card):
    # DIRT uses Wave ID 10, while OBER uses Tracker ID 10. Give the compiled
    # CHIP engine the same foreign-ID collision to exercise the real loader.
    engines = card / "System/Synths"
    engines.mkdir(parents=True)
    header = struct.pack("<I4H8s24s16s", 0x4E595350, 1, 0, 10, 8,
                         b"CHIP", b"CHIP", b"CHIP")
    (engines / "CHIP.psyn").write_bytes(header)
    run(binary, card, "ober-save", select_part(1) + "button 7\nbutton 0\nwait 12000\n")
    workspace = card / "Workspace/1.patch"
    if not workspace.read_bytes().startswith(integer(1, 10)):
        raise AssertionError("Expected OBER's Tracker ID in the saved workspace patch")
    frames = run(binary, card, "ober-reopen", select_part(1))
    if "Synth 2 (OBER)" not in frames:
        raise AssertionError("A foreign Wave ID replaced OBER while reopening its workspace patch")


def check(binary, card):
    patches = card / "System/Synths/Patches" / "MINI"
    patches.mkdir(parents=True)
    patch_name = "1 Desktop Pulse"
    saved_patch = patches / f"{patch_name}.patch"
    fixture = integer(1, 9) + message(6, fixed_float(1, 2.0))
    saved_patch.write_bytes(fixture)
    for part, synth in enumerate(("MINI", "OBER", "CHIP")):
        frames = run(binary, card, synth, select_part(part) + """reset-audio-peak
press pad 12
wait 200
assert-audio-peak 100
release pad 12
""")
        expected = {f"Synth {part + 1} ({synth})", "Synth Parameters 1/2"}
        if part == 0:
            expected.update(("Synth 2 (OBER)", "Synth 3 (CHIP)"))
            for label, y in (("CHIP", 44), ("MINI", 144), ("OBER", 194)):
                check_badge(card / "MINI.bmp", label, 11, y, 80, 28, striped=label != "CHIP")
        if missing := expected - frames:
            raise AssertionError(f"Missing Instrument picker or synth editor labels: {missing}")

    frames = run(binary, card, "load-and-save", select_part(0) + """button 6
button Down
reset-audio-peak
press 2
wait 200
assert-audio-peak 100
release 2
button 7
button 7
button 0
wait 200
""")
    if not {f"Edit Patch: {patch_name}", "Patch saved"} <= frames:
        raise AssertionError("The native patch was not loaded and saved through the patch editor")

    saved = saved_patch.read_bytes()
    if not saved.startswith(fixture) or len(saved) <= len(fixture):
        raise AssertionError("The saved patch lost its imported waveform")
    (card / "Workspace" / "0.patch").unlink()

    frames = run(binary, card, "reload", select_part(0) + """button 6
button Down
button 7
button 7
reset-audio-peak
press pad 16
wait 200
assert-audio-peak 100
release pad 16
""")
    if f"Edit Patch: {patch_name}" not in frames:
        raise AssertionError("The saved native patch did not reload")
    check_badge(card / "reload.bmp", "MINI patch header", 62, 49, 108, 40, striped=True)

    bundled_card = card / "bundled"
    bundled_card.mkdir()
    check_bundled_patches(binary, bundled_card)
    check_j106(binary, card / "j106")
    check_workspace_type_collision(binary, card / "type-collision")


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="sidetracker-desktop-plus-") as directory:
        check(Path(sys.argv[1]).resolve(), Path(directory))
    print("Tracker+ desktop Instrument picker, synth badges, audio, and patch round trip passed.")
