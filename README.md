# FM-1 Sampler

An eight-track sampler, audio looper, generative instrument and field-recording workstation for Android, using the M-VAVE FM-1 as a USB-connected hardware control surface and audio interface. The phone performs the DSP and stores samples and projects; the FM-1 provides musical keys, seven encoders, dedicated function buttons and a 240 × 240 display.

**Current development:** Android 0.44-experimental.14 (version code 96), on [feature/felucca-surface](https://github.com/oliolioxinfrii/fm1-sampler/tree/feature/felucca-surface). The native SAMPLER firmware is built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp). The main branch remains the 0.40 baseline. This is an experimental integration, not a qualified public release.

## Guide

- [Tape sampler and looper](#tape-sampler-and-looper)
- [Generative deck](GENERATIVE.md) — field-based phrase generation, eight independent generators, controls and resampling.
- **[Field recorder](docs/field-recording.md)** — recording, spectral examination, FFT sizes and bins, window functions, restoration, residue monitoring, sample preparation and export.
- [Firmware installation and compatibility](#firmware-installation-and-compatibility)
- [Surface v2 technical reference](docs/surface-v2.md) · [Legacy protocol](PROTOCOL.md)
- [Build and test](#build-and-test)

## Architecture and displays

| Component | Responsibility |
|---|---|
| Android | Native sampler DSP and audio engine, generative sequencers, project and sample storage, field recorder (local WebView / Web Audio), authoritative control state |
| FM-1 | Physical performance and editing controls, native page graphics, local parameter prediction, USB MIDI and audio input/output |
| USB | Bidirectional control and state via MIDI; audio streamed between phone and instrument |

The native surface no longer receives a stream of drawing commands for every knob or pictograph. It receives semantic page state, normalized values, formatted labels and analysis data, then draws locally. Pending edits can move bars immediately; numerical labels use confirmed phone-formatted values. Discrete choices and continuous endpoints saturate instead of wrapping. Eligible continuous controls accelerate during rapid encoder movement.

Phone and instrument share light/dark themes. The landscape phone UI expands horizontally to use available display space; the physical camera cutout is accommodated locally where applicable. The hardware's compact plots use the same semantic colors but adapt the information density to its display: wider granular and reverb diagrams, a keyboard that moves along an octave rail, and an arpeggiator illustration with all lowest reference pitches blue and highest reference pitches violet for the selected octave range. That illustration is not a live held-note transcription.

The older screenshots in [shots/](shots/) are archival v0.37 images, not representations of the current UI.

## Getting started

1. Build or obtain the current 0.44 experimental APK and compatible SAMPLER surface v2 firmware package (see below). Do not assume an older release APK supports the native surface.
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

HOME/GLO holds are approximately 600 ms; REC hold approximately 700 ms. In the field recorder, short REC is permitted before loading a source; ordinary edits are locked until a file or nonempty recording is available. Musical keys do not play field material. See the individual guides for contextual behavior.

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

The library includes bundled samples and USER material imported from disk, captured through the microphone, resampled from Generative or exported by the field recorder. Tape sample import uses Android decoding and the sampler's WAV import path (distinct from the field recorder's decoder). On loading, the sampler applies its own level normalization; this is separate from the field recorder's optional peak normalization. The tuning-fork control estimates a root pitch for supported melodic playback.

The phone's FOLDER opens the file manager; LOAD imports audio; MIC captures a sample; PROJECT provides project actions; EDIT opens the original editor. Grain controls remain under SAMPLE rather than occupying the folder shortcut.

SAVE PROJECT stores both decks' source WAVs, eight track configurations, generator configurations, mixer/FX and loop settings, and float loop PCM. Load restores a stopped session. Voices in flight, effect tails, active recording and an unsaved field workspace are not serialized. The file manager opens, renames and deletes USER WAVs and projects, with deletion confirmation and active-source protection. It does not modify bundled sounds. The current project format is local and sample-rate/byte-order dependent; it is not promised to be portable between arbitrary devices. Back up important audio separately.

## Field recorder

See the [field recording guide](docs/field-recording.md) for recording, spectral analysis, restoration and export.

### Denoise / noise selection

In the DENOISE window's NOISE SELECT mode, K1 (NOISE IN) and K2 (NOISE OUT) adjust the candidate noise interval. Both encoders accelerate during rapid rotation; the adjustment stride scales with the visible time span.

- Drag the main spectrogram to pan; pinch with two fingers to zoom around their midpoint. Horizontal, vertical and diagonal pinches are supported.
- Tap or drag the full-recording overview strip below the spectrogram to scrub the viewport without changing zoom. It is a single-finger scrub control. If a gesture starts on the spectrogram, a second contact landing on the strip can join the pinch without initiating a competing scrub.
- Touch navigation does not change the noise interval or the main editor's IN/OUT markers.
- When an encoder actually changes a noise boundary outside the visible range, the viewport expands toward that boundary, whether it was already offscreen or just crossed the edge. The opposite viewport edge remains fixed: an OUT marker to the right expands the right edge; a marker to the left expands the left edge. The rule applies to either encoder according to the marker's actual position.
- Expansion includes a margin of 10% of the previous visible time span where the recording permits. Edits within the viewport, unchanged boundary values and manual navigation do not trigger automatic reframing.

These gesture and viewport changes are APK-only; an already compatible SAMPLER surface v2 installation does not need another firmware flash.

## Firmware installation and compatibility

There are two distinct firmware families:

| | Native SAMPLER / surface v2 | Legacy sampler workbench |
|---|---|---|
| Source | [surface-firmware/](surface-firmware/) | [firmware/](firmware/) |
| Platform | fm1-base / Felucca | Original M-VAVE-derived firmware |
| Display | Local semantic renderer | Phone-issued drawing commands |
| Package/install | `sampler.fwsc`, Slipway or fm1-base installer | [Legacy workbench](firmware/FM1-Sampler-Workbench.html) |
| APK | 0.41 or compatible later build | Older APKs; current APK retains legacy fallback |

Current development targets native SAMPLER. The USB product is **SAMPLER FM-1**; its provisional identity prefix is `FM-1_941`. It advertises USB audio input and output and companion communication; BLE and Wi-Fi are disabled. It is not a standalone sampler. The phone must be connected to produce sound and edit project state.

Use the [repository releases](../../releases) for published artifacts where available. For experimental builds use the source/build steps below rather than assuming a release attachment is current. Keep a verified stock/recovery firmware and an independently verified known-good package. A data backup is not necessarily a bootable firmware image.

**First installation / switching firmware families:** see [Surface v2 installation and recovery notes](docs/surface-v2.md#installer-discovery). Verify device identity before writing. If the original firmware does not respond to the standard updater, restore verified stock using the legacy workbench before moving to SAMPLER. Do not write raw flash dumps as `.fwsc` packages. Do not assume USB detection alone establishes OTA compatibility.

For a device already running a compatible firmware, use Slipway's local-file installation or the pinned platform's local USB MIDI installer on a computer. Disconnect other MIDI applications first. The experimental prefix is not allocated for public distribution; coordinate with the platform maintainers before catalogue submission. APK-only changes (such as the field recorder's new startup screen) need not be flashed.

## Build and test

### Android APK (Linux / WSL)

Prerequisites: JDK 17, Gradle 8.9, Android SDK platform 34, CMake 3.22.1, NDK 28.2.13676358, and Node.js for the field regression harness. Configure SDK paths for your machine; these are example paths for an existing WSL toolchain.

```sh
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64
export ANDROID_HOME="$HOME/android-sdk"
export ANDROID_SDK_ROOT="$ANDROID_HOME"
export PATH="$JAVA_HOME/bin:$HOME/gradle/gradle-8.9/bin:$ANDROID_HOME/cmdline-tools/latest/bin:$PATH"

node tools/test_field_performance.js
(cd android && gradle :app:assembleDebug)
```

The APK is `android/app/build/outputs/apk/debug/app-debug.apk`. Debug application ID: `com.ferluht.fm1sampler.experimental`. Install with `adb install -r` on Linux, or Windows ADB from WSL:

```sh
export PATH="/mnt/c/Android/platform-tools:$PATH"
adb.exe devices -l
adb.exe install -r "$(wslpath -w "$PWD/android/app/build/outputs/apk/debug/app-debug.apk")"
```

When the FM-1 occupies the phone USB port, use wireless ADB, connecting to the address/port shown by Android Wireless debugging. Do not hard-code a previous pairing port.

### Native surface firmware

Run from the repository root. The wrapper pins fm1-base to a specific revision, including its submodules; use its documented dependencies and a clean checkout. First-time toolchain setup and device installation are detailed in [surface-v2.md](docs/surface-v2.md).

```sh
bash tools/build_surface.sh --host
python3 tools/test_surface_firmware.py
bash tools/build_surface.sh
cp surface-firmware/build/sampler.fwsc \
   "surface-firmware/build/sampler-0.41-$(git rev-parse --short HEAD).fwsc"
```

The device package is `surface-firmware/build/sampler.fwsc`. The firmware identity and missing catalogue metadata warnings are intentional for development. On WSL without direct USB access, export the package to Windows and install via the platform updater rather than expecting Linux USB MIDI to be available.

### Engine regressions and diagnostics

```sh
cd engine
make -j"$(nproc)" "$PWD/build/test_app" "$PWD/build/test_study_layout" \
    "$PWD/build/test_surface_v2" "$PWD/build/test_field_controls"
./build/test_app
./build/test_study_layout
./build/test_surface_v2
./build/test_field_controls
```

Use the host simulator for firmware layout/communication regressions. Host tests do not establish real USB, audio or display behavior. For Android diagnostics: `adb logcat -s fm1sampler:I FM1Field:D` (or `adb.exe` on WSL). The [field guide](docs/field-recording.md#performance-and-diagnostics) describes timing reports.

## Development structure

| Path | Contents |
|---|---|
| `engine/dsp/` | Native sampler algorithms, envelope, filter, grain/echo processing, stretch, tape, reverb, delay and arp |
| `engine/session/` | Audio routing, track mixing, looper, library and worker operations |
| `engine/app/` | Control dispatch, generator configuration, project persistence, surface protocol |
| `engine/ui/` | Phone deck/editor drawing, layouts, pictographs and gestures |
| `android/` | Android application, USB MIDI/audio, native bridge, local field recorder asset |
| `surface-firmware/` | Current native FM-1 surface |
| `shared/surface_v2.h` | Shared semantic protocol definitions |
| `firmware/` | Legacy M-VAVE-derived firmware and workbench |

## Status and limitations

The 0.41 surface family has been built, installed and tested with a physical FM-1 and Android phone during development, including USB control/audio, native graphics and subsequent field-recorder performance trials. These are individual integration tests, not exhaustive release qualification. The 0.44 experimental app includes noise-selection acceleration, corrected touch-gesture handling and anchored offscreen-marker reveal. The corresponding JavaScript regression assertions have passed in a JavaScript runtime; the local Node/Gradle build and physical Pixel 10a validation of the latest revision have not been independently verified. The field workspace is in-memory; save material before replacing it or closing the app. The field restoration worker is asynchronous, but expensive spectrogram generation, final preparation and WAV construction can still affect responsiveness. USB audio/microphone routing varies with Android configuration.

The current target is Android. Historical [iOS work](https://github.com/ferluht/fm1-sampler/pull/4) is not a claim of current iOS compatibility. Legacy branches and documentation remain useful for historical context, not as installation instructions for the current experimental APK.
