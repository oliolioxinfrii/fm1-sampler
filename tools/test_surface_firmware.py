#!/usr/bin/env python3
"""Run semantic surface tests against the fm1-base host executable."""
import pathlib
import subprocess
import tempfile

ROOT = pathlib.Path(__file__).resolve().parents[1]
HOST = ROOT / "surface-firmware/build/host/sampler_host"

def u14(n):
    return [n >> 7 & 127, n & 127]

def fixed(s, n):
    return list(s.encode("ascii")[:n].ljust(n, b"\0"))

def context(mode, page):
    return (mode * 8 * 20 + page) * 6

def message(cmd, payload=()):
    return " ".join(f"{x:02X}" for x in [240, 125, 68, 65, 87, 1, cmd, *payload, 247])

def state(mode=0, page=2, ack=0, value=8192, gen=0, kind=0, light=1, flags=5, step=164, label="ATTACK", formatted="0.5 s"):
    payload = [1, *u14(context(mode, page)), *u14(ack), light,
               mode, 0, page, 0, 0, *u14(1), *u14(0), *u14(gen), kind,
               0, 127, 25]
    payload += fixed("COURTYARD", 20) + fixed("ATTACK", 20) + fixed("TEST", 36)
    for _ in range(4):
        payload += [flags, *u14(value), *u14(step)] + fixed(label, 14) + fixed(formatted, 14)
    assert len(payload) == 229
    return "sysex " + message(32, payload)

def chunk(offset):
    data = [3] * 756 + u14(0) + u14(16383)
    p = [*u14(context(3, 0)), *u14(1), 2, *u14(len(data)), *u14(offset),
         *data[offset:offset+180]]
    return "sysex " + message(33, p)

lines = [
    "wait 100",
    "sysex " + message(5, [0, 1]),
    "expect_sysex " + message(68, [2]),
    state(), "wait 30", "expect surface_ready 1", "expect surface_knob0 8192",
    "press OCT-", "wait 100", "expect octave_taps 0", "expect octave_holds 0",
    "release OCT-", "wait 30", "expect octave_taps 1", "expect_sysex " + message(71, [0, 0]),
    "press OCT+", "wait 500", "expect octave_holds 0", "wait 150", "expect octave_holds 1",
    "expect_sysex " + message(71, [1, 1]), "wait 100", "release OCT+", "wait 30",
    "expect octave_holds 1", "expect octave_taps 1",
    "sysex " + message(5, [0, 2]),
    "turn K1 1", "wait 30", "expect surface_knob0 8356", "expect surface_pending 1", "expect surface_value_confirmed 1",
    "expect_sysex " + message(69, [*u14(context(0, 2)), 0, 1, 0, 64, 0]),
    state(ack=1, value=8356), "wait 30", "expect surface_pending 0",
    state(page=17, ack=1, value=16383, flags=3, step=3277, label="WINDOW", formatted="GAUSS"),
    "wait 130", "turn K1 1", "wait 30", "expect surface_knob0 16383", "expect surface_pending 0",
    "turn K1 -1", "wait 30", "expect surface_knob0 13106", "expect surface_pending 1",
    state(page=17, ack=2, value=13106, flags=3, step=3277, label="WINDOW", formatted="SWELL"),
    "wait 30", "expect surface_pending 0",
    state(page=17, ack=2, value=0, flags=3, step=3277, label="WINDOW", formatted="AUTO"),
    "turn K1 -1", "wait 30", "expect surface_knob0 0", "expect surface_pending 0",
    state(mode=3, page=0, ack=2, gen=1, kind=2),
    chunk(720), chunk(360), chunk(0), chunk(180),
    "expect surface_data_len 0", chunk(540), "wait 30", "expect surface_data_len 760",
    state(mode=3, page=0, ack=2, gen=1, kind=2, light=0),
    "wait 30", "expect surface_data_len 760",
    # Verify direct pixel byte order and wide reverb coverage in both themes.
    state(page=14, ack=2, value=0), "wait 30", "expect surface_plot_color 1", "expect surface_plot_wide 1",
    state(page=14, ack=2, value=0, light=0), "wait 30", "expect surface_plot_color 1", "expect surface_plot_wide 1",
    state(page=7, ack=2, value=0, flags=3), "wait 30", "expect surface_key_left 1",
    state(page=7, ack=2, value=16383, flags=3), "wait 30", "expect surface_key_right 1",
    state(page=4, ack=2, value=8192, flags=3), "wait 30", "expect surface_arp_patterns 1",
    state(page=19, ack=2, gen=2, kind=5, label="LEVEL", formatted="80%"),
    "sysex " + message(33, [*u14(context(0,19)), *u14(2), 5, *u14(42), *u14(0), *([70,60,64,0,100]*8), 100, 0]),
    "wait 30", "expect surface_page 19", "expect surface_data_len 42", "expect surface_mixer_palette 1",
    state(page=19, ack=2, gen=2, kind=5, light=0, label="LEVEL", formatted="80%"),
    "wait 30", "expect surface_data_len 42", "expect surface_mixer_palette 1",
    state(page=19, ack=2, gen=2, kind=5, light=1, label="LEVEL", formatted="80%"),
    "wait 30", "expect surface_mixer_palette 1",
    "usb unplug", "wait 100", "expect surface_ready 0",
    "usb plug", "wait 100", "sysex " + message(5, [0, 2]),
    "expect_sysex " + message(68, [2]), state(), "wait 30", "expect surface_ready 1",
]

if __name__ == "__main__":
    if not HOST.is_file():
        raise SystemExit("Build the host first: bash tools/build_surface.sh --host")
    with tempfile.TemporaryDirectory() as directory:
        path = pathlib.Path(directory) / "surface.txt"
        path.write_text("\n".join(lines) + "\n")
        subprocess.run([str(HOST), str(path), directory], check=True)
