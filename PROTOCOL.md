# FM1-DAW protocol v1 (USB MIDI, legacy reference)

The current native SAMPLER firmware uses [Surface v2](docs/surface-v2.md). The following describes the older drawing protocol and its original firmware behavior; it is not a specification of the current surface. The Android app retains legacy compatibility, with later sampler-specific changes to key and SEL handling.

[← Main README](README.md)

## FM-1 -> phone (plain MIDI)
| Event | Message |
|---|---|
| Note keys (27) | ch1 Note On/Off, the FINAL note: the firmware applies scale, root, octave and chord mode (see below) |
| Panel buttons | ch2 Note On/Off, note = button index (0 OCT-, 1 OCT+, 2 FX, 3 SCL, 4 ENV, 5 LFO, 6 EDIT, 7 GLO, 8 HOME, 9 SAVE, 10 ARP, 11 SEQ, 12 PLAY, 13 REC). OCT-/OCT+ and SCL are NOT forwarded: the firmware handles them |
| Encoders 0..6 | ch1 CC 16+i, relative: 64 + delta (-63..+63). Not forwarded while SCL is held |
| Knob (10-bit) | ch1 CC 7 (MSB = adc>>3) then CC 39 ((adc&7)<<4) |
| Battery | ch1 CC 24, adc>>3, every 2 s |
Velocity is fixed (100; chords 85). Failed sends (queue full) are retried; state only advances on success.

## Scales (firmware)
Tables CHROM MIX MAJ MIN HMIN PHRYG MIN+ plus OFF (plain chromatic keyboard from F3). Key index k (0..26 from the left) -> degree k of the
scale: note = 60 + root + 12*octave + 12*(k / n) + step[k % n]. KEY mode sends one note, CHORD mode the triad k, k+2, k+4.
Default MIN, root C, octave 0, KEY. Hold SCL: the firmware shows its own scale screen (K1 scale, K2 root, K3 octave, K4 mode) and ignores phone
drawing until SCL is released, then sends EV_REDRAW. OCT -/+ shift the octave (-3..+3).

## FM-1 -> phone SysEx `F0 7D 'D' 'A' 'W' 01 <ev> ... F7`
| ev | payload |
|---|---|
| 40 PONG | id(2) millis(5) rx_frames(5) rx_bytes(5) rx_dropped(5) |
| 41 SCALE | scale root octave+3 mode (also repeated every 2 s) |
| 42 REDRAW | (none) the phone must repaint the whole screen |
| 43 RECONNECT | (none) reset held surface keys and repaint the whole screen |

## Phone -> FM-1 SysEx `F0 7D 'D' 'A' 'W' 01 <cmd> <payload> F7`
All values 7-bit. n14 = 2 bytes (hi,lo). color = 3 bytes, RGB565 split 2/7/7 bits. Frames <= 300 B, queue depth 4.
| cmd | payload |
|---|---|
| 01 LED | 6 bytes, 7 bits each, little-endian bitmask of 41 LEDs (0..13 buttons, 14..40 keys) |
| 02 CLEAR | color |
| 03 RECT | x n14, y n14, w n14, h n14, color |
| 04 TEXT | x n14, y n14, scale (1..4), fg color, bg color, ASCII text (opaque cell widths 6/10/14/24 for scales 1/2/3/4; height 8*scale) |
| 05 PING | id n14 -> PONG |
| 06 SCALE | scale root octave+3 mode |
| 08 PALETTE | 16 x color: the palette of BLIT |
| 09 BLIT | x n14, y n14, w n14, h n14 (w*h <= 768), tokens: colour(4)<<3 \| (run-1); run field 7 = next byte adds 8.. |
| 0A BATCH | repeated { length n14, cmd, payload }: many small commands in one frame (the FM-1 queue counts frames, not bytes) |
| 7E NOP | ignored, counted (throughput test) |

## Link recovery
The phone sends PING every 500 ms. The controller gates panel input until a valid PING and subsequent CLEAR arrive. USB loss gates input immediately when the SDK reports it; three seconds without the heartbeat or a restored display triggers the local reconnect screen. Encoder detents and buttons held across reconnect are discarded; master knob changes made offline are ignored until the knob is moved again. The phone retains its live session; its RECONNECT handler releases held notes and requests a full repaint. No audio is generated locally.

## Audio
Phone -> FM-1 USB audio (44.1 kHz, stereo) is mixed to the jack by stock app/audio_output.c. The stock engine stays silent (no notes reach it).
