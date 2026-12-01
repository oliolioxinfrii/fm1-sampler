# FM-1 Sampler

An eight-track sampler, audio looper, generative instrument and field-recording workstation for Android, using the M-VAVE FM-1 as a USB-connected hardware control surface and audio interface. The phone performs the DSP and stores samples and projects; the FM-1 provides musical keys, seven encoders, dedicated function buttons and a 240 × 240 display.

**Current version:** Android 0.45. See [development documentation](docs/development.md) for build instructions, implementation notes and validation status.

## Guide

- [Tape sampler and looper](#tape-sampler-and-looper)
- [Generative deck](GENERATIVE.md) — field-based phrase generation, eight independent generators, controls and resampling.
- **[Field recorder](docs/field-recording.md)** — recording, spectral examination, FFT sizes and bins, window functions, restoration, residue monitoring, sample preparation and export.
- [Firmware installation and compatibility](#firmware-installation-and-compatibility)
- [Build and development](docs/development.md) · [Firmware technical reference](docs/surface-v2.md)

## Phone and hardware

The Android phone runs the instruments, processes audio and stores samples and projects. The FM-1 provides physical performance and editing controls, a parameter display and USB audio input/output. Both devices share light and dark themes. The phone interface is designed for landscape use.

The screenshots in [shots/](shots/) show an older version (0.37).

## Getting started

1. Build or obtain the current 0.45 APK and compatible SAMPLER surface v2 firmware package (see below). Do not assume an older release APK supports the native surface.
2. Install the firmware using a compatible updater, then install the APK. If already running SAMPLER surface v2, most application-only updates do not require another flash.
3. Connect the phone as USB host to the FM-1 with a data-capable cable. Grant the Android USB/MIDI permission when requested. Grant microphone permission when using recording.
4. Open the application, verify audio routing and confirm that the hardware display follows the phone. If it does not, check the USB link and version pairing before reinstalling.
5. Browse a sample, play the keys, and open a parameter page with the dedicated function buttons.

## Navigation and common controls

The Tape and Generative decks are separate instruments with a shared set of track-processing controls. The original editor and field recorder are hubs. Deck and hub selection are separate.

| Control | Short action | Hold |
|---|---|---|
| HOME | Context-dependent sample or field page | From a deck, enter selected hub; from a hub, switch hubs |
| REC | Tape record/overdub; Generative master capture; Field microphone capture | From a hub, return to selected deck; from a deck, switch decks |
| GLO | Key/scale or contextual processor | Toggle shared light/dark theme |
| PLAY | Context-dependent playback | — |
| SELECT | Track selection; Field selects monitoring signal | — |
| PRESETS | Sample browsing in Tape; scale in Generative; FFT size in Field | — |
| ALGORITHM | Sampler algorithm; source browsing in Generative; FFT window in Field | — |
| K1–K4 | Parameters shown on the current page | — |
| OCT −/+ | Octave selection in the musical decks | — |

In the field recorder, short REC is permitted before loading a source; ordinary edits are locked until a file or nonempty recording is available. Musical keys do not play field material. See the individual guides for contextual behavior.

## Tape sampler and looper

### Sample playback

Select one of eight tracks, browse the library with PRESETS, and choose an algorithm with ALGORITHM.

| Algorithm | Behavior |
|---|---|
| MELODIC | Pitched sample playback |
| ONE-SHOT | Trigger a sample without requiring a held note |
| LOOPED | Repeated crossfaded sample region |
| KIT/SLICE | Transient-based slicing, with equal divisions as fallback |
| GRANULAR | Echo Field engine: CLOUD, DUST, TAPE, BLOOM, PULSE and DRIFT |
| PAULSTRETCH | Spectral time expansion with randomized phase and overlap-add |

HOME opens SAMPLE; on GRANULAR, subsequent HOME presses cycle ECHO, GRAIN and MOTION. The first two SAMPLE knobs are START and END. K3/K4 depend on the algorithm:

| Algorithm | K3 | K4 |
|---|---|---|
| MELODIC / ONE-SHOT / LOOPED | SPEED | PITCH |
| KIT/SLICE | THRESHOLD | PITCH |
| GRANULAR | MODE | POSITION |
| PAULSTRETCH | STRETCH | WIDTH |

Melodic speed and pitch use offline time stretching/pitch shifting; the app updates the prepared sample after edits settle. KIT plays slices directly from the keys. Paulstretch factors and stereo width are independent of the loop transport. In the granular engine, the playback window constrains the source; position, texture and movement shape how material is sampled.

### Current parameter pages

Repeated FX, SEQ and SEL presses cycle their respective subpages. The phone also exposes page navigation and four corresponding controls.

| Button / page | K1 | K2 | K3 | K4 |
|---|---|---|---|---|
| HOME / ECHO (granular) | Texture | Scatter | Drift | Evolve |
| HOME / GRAIN (granular) | Size | Density | Window | Freeze |
| HOME / MOTION (granular) | Scan | Reverse | Pitch random | Latch |
| FX / FILTER | Filter type | Cutoff | Resonance | Drive |
| FX / DELAY | Time | Feedback | Echo send | Pingpong |
| FX / REVERB | Room send | Size | Damp | Shimmer |
| ENV | Attack | Decay | Sustain | Release |
| LFO | Rate | Depth | Target | Shape |
| ARP | Rate | Pattern | Octaves | Length |
| SEQ / TAPE | Wow | Flutter | Age | Hiss |
| SEQ / INSERT MIX | Width | Level | Tape mix | Filter mix |
| EDIT / MIXER | Volume | Sidechain source | Threshold | Ratio |
| GLO / KEY | Scale | Root | Octave | Key/chord mode |
| SAVE / LOOP | Mic sample | Loop source | — | Mic threshold |
| SEL / LENGTH | Length ×2 or ÷2 | Duplicate | Halve | Bars/BPM readout |
| SEL / TEMPO | Bars | BPM | Stretch/tape | — |

The filter and tape insert are track-local; delay and reverb return characteristics are shared, with per-track send levels. Insert mix controls stereo width, output level and wet/dry balance for each insert. The mixer permits one track to duck another; the arpeggiator supports UP, DOWN, UPDN, CONV and RAND across one to four octaves, with tempo divisions and gate length. Grain envelope windows (AUTO, HANN, TUKEY, PERC, SWELL, GAUSS) are **not** the field recorder's FFT analysis windows.

### Loop recording

- REC arms the first take; the first key or qualifying sound begins recording. End the take to establish loop length. Subsequent takes overdub the selected track.
- PLAY during recording ends the take; otherwise it toggles transport. The phone has separate transport and clear controls.
- Tracks share loop duration and transport. Recorded clips contain audio, not MIDI note sequences.
- Choose SOUND to record the instrument signal or MIC to record the microphone. Microphone sampling and loop capture are different operations.
- LENGTH doubles/halves loop content. TEMPO controls bars, BPM and the stretch/tape tempo mode. Use the phone timeline to inspect or scrub the recording.
- The file manager and project menu handle saving, clearing and managing material. The SAVE hardware page is not a project-save button.

### Samples, files and projects

The library includes bundled samples and USER material imported from disk, captured through the microphone, resampled from Generative or exported by the field recorder. On loading, the sampler applies its own level normalization; this is separate from the field recorder's optional peak normalization. The tuning-fork control estimates a root pitch for supported melodic playback.

The phone's FOLDER opens the file manager; LOAD imports audio; MIC captures a sample; PROJECT provides project actions; EDIT opens the original editor. Grain controls are under SAMPLE.

SAVE PROJECT stores both decks' samples, track and generator settings, mixer/FX settings and recorded loops. Load restores a stopped session. Voices in flight, effect tails, active recording and an unsaved field workspace are not serialized. The file manager opens, renames and deletes USER WAVs and projects. Use FILES from the Generative deck or original hub, or FOLDER from Tape. Generative also has a direct SAVE PROJECT button. In the PROJECTS tab, SAVE PROJECT offers Save to the current project or Save As a new project. Select an existing project and choose OVERWRITE to replace it after confirmation. New project names must be unique; existing duplicate names remain available. Deletion requires confirmation and protects active sources. It does not modify bundled sounds. Projects are stored locally; compatibility across different devices is not guaranteed. Back up important audio separately.

## Field recorder

See the [field recording guide](docs/field-recording.md) for recording, spectral analysis, restoration and export.

### Denoise / noise selection

Open DENOISE with LFO. Use K1 (NOISE IN) and K2 (NOISE OUT) to select a noise-only interval; turn slowly for fine adjustment or quickly for larger changes. Zoom in for more precise adjustment.

- Drag the spectrogram to pan and pinch with two fingers to zoom.
- Tap or drag the overview strip below the spectrogram to scrub through the recording without changing zoom.
- Touch navigation does not change the noise selection or the main editor's IN/OUT markers.

Use AUTO to propose a noise interval, then inspect it before pressing LEARN. After learning, K1 controls reduction and K2 controls sensitivity. See the [denoise guide](docs/field-recording.md#denoise--lfo) for more detail.

## Firmware installation and compatibility

The current app is designed for the native SAMPLER surface v2 firmware. Older sampler workbench firmware is supported through a legacy fallback; do not assume older APKs are compatible with the native surface.

Use the [repository releases](../../releases) for published packages, or [build from source](docs/development.md#build-and-test) for the current version. The FM-1 appears as **SAMPLER FM-1** when connected over USB. The phone must remain connected to produce sound and edit projects; this is not a standalone sampler.

Before first installation or switching firmware families, follow the [installation and recovery instructions](docs/surface-v2.md#installer-discovery). Keep a verified recovery firmware package. Do not write raw flash dumps as firmware packages. For an already compatible device, use Slipway or the platform's supported local-file installer. Application-only updates generally do not require flashing again.

## Build and development

See [development documentation](docs/development.md) for Android and firmware builds, WSL installation, regression tests, diagnostics and implementation history.

## Status and limitations

Version 0.45 is the current main-branch development baseline, not a qualified public release. The field workspace is not saved with projects; export material before replacing it or closing the app. Long recordings, detailed spectrograms and audio export can take time. USB audio and microphone routing depend on Android configuration. See [development status](docs/development.md#validation-status) for the latest testing information.

The current target is Android. Historical [iOS work](https://github.com/ferluht/fm1-sampler/pull/4) is not a claim of current iOS compatibility. Legacy branches and documentation remain useful for historical context, not as installation instructions for the current APK.

### Global spectral mixer (experimental branch)
Hold GLO to open or close the mixer from either performance deck. Hold either octave button to switch themes; tap for octave changes. SELECT selects a channel, ALGORITHM changes master level, PRESETS selects live/mute/solo, and K1–K4 adjust level, pan, delay send and room send. The phone shows overlapping left/right spectra; the FM-1 shows channel meters. The existing effects pages control the same sends. Requires the matching experimental surface firmware.
