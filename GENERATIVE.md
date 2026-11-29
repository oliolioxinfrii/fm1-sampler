# Generative deck

[← FM-1 Sampler](README.md) · [Field recorder](docs/field-recording.md)

The Generative deck is a sample-based, field-driven phrase generator. Eight independent configurations and PCM voices feed the corresponding sampler track channels, including envelope, LFO, track inserts, sidechain mixer and shared delay/reverb returns. It is distinct from the Tape deck's recorded audio loops.

## Workflow

Hold REC from a deck to switch decks; hold HOME to enter the selected hub. Hold HOME from the original hub to open the field recorder; hold REC in a hub to return to the deck. Long GLO changes theme. Deck switching preserves the separate sample/generator configurations; leaving Generative stops its generators, while Tape transport is suspended in Generative and resumes on return. Recording/saving may block navigation.

SELECT chooses the generator to edit, not the only one that can play. ALGORITHM browses its source; PRESETS chooses scale; OCT −/+ adjusts octave. The phone harmonic register exposes harmonic settings. PLAY starts/stops the selected generator; other tracks can keep playing. The phone field visualization depicts the generated phrase and route; it is not an audio waveform. One finger relocates the field, two fingers vary span and rotate the route.

## Dedicated deck controls

| Button | Action |
|---|---|
| HOME | FIELD |
| SAVE | MELODY |
| ARP | TIME |
| SEQ | EVOLVE |
| FX | Cycle motif / phrase |
| SEL | Pin phrase ends |
| ENV | Clear pins |
| LFO | Cycle apply behavior |
| EDIT | Cycle displayed field |
| GLO | Cycle root |
| REC | Start/stop stereo master resampling |

| Page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| FIELD | Angle (0–360°) | Span | Detail (1–12) | Seed (1–999) |
| MELODY | Pitch depth | Evolution | Octaves (1–5) | Persistence |
| TIME | Pace (40–180 BPM) | Start variation | Gate | End variation |
| EVOLVE | Wander | Rate | Feedback | Depth (1–4) |

The field is a parameterized spatial function from which phrase events are derived; moving or changing the field changes the resulting musical material. Use seed for reproducible starting geometry, pins to constrain selected phrase ends, and evolution/wander to vary subsequent passes. Most parameter updates take effect according to the selected apply behavior and phrase boundary; choosing a different source stops that generator.

## Original editor hub

In the hub the normal FX, envelope, LFO, mixer and tape insert pages process the selected generator's track. SAMPLE subpages expose the same FIELD, MELODY, TIME and EVOLVE controls as the deck. GLOBAL provides harmonic parameters; RESAMPLE controls master recording. LENGTH is not a generator loop-length editor. The hub shows the actual source waveform and voices, with an independent zoom/pan view and phrase lane. FULL/FIT and zoom are inspection tools.

## Resampling and persistence

Short REC records the final stereo master including active generators and effects, up to 180 seconds, and autosaves a USER WAV. Recording and generator playback are independent. When returning to Tape, the most recent take can be loaded on the selected track; the sampler applies its normal load-level handling. The field recorder can also open material for restoration and sample preparation. Projects save generator configurations and source WAVs, not active voices or transient effect tails.

## FM-1 display

The native surface v2 renders a reduced field map from phone-supplied values, rather than a stream of tile-drawing commands. The phone retains the larger map and authoritative parameters. Native graphical pages, acceleration, reconnect and firmware installation are documented in [Surface v2](docs/surface-v2.md). The legacy renderer remains available for older firmware; its tile-based graphics are not the current native path.
