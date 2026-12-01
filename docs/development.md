# FM-1 Sampler development

[Main README](../README.md) · [Field recorder](field-recording.md) · [Surface v2 firmware and development history](surface-v2.md) · [Legacy protocol](../PROTOCOL.md)

Current Android baseline: **0.45 (version code 98)** on `main`, promoted from [feature/felucca-surface](https://github.com/oliolioxinfrii/fm1-sampler/tree/feature/felucca-surface). Native SAMPLER is built on [fm1-base](https://github.com/charlesvestal/fm1-base) and [felucca-bsp](https://github.com/hugelton/felucca-bsp).

## Architecture and displays

| Component | Responsibility |
|---|---|
| Android | Native sampler DSP and audio engine, generative sequencers, project and sample storage, field recorder (local WebView / Web Audio), authoritative control state |
| FM-1 | Physical performance and editing controls, native page graphics, local parameter prediction, USB MIDI and audio input/output |
| USB | Bidirectional control and state via MIDI; audio streamed between phone and instrument |

The native surface no longer receives a stream of drawing commands for every knob or pictograph. It receives semantic page state, normalized values, formatted labels and analysis data, then draws locally. Pending edits can move bars immediately; numerical labels use confirmed phone-formatted values. Discrete choices and continuous endpoints saturate instead of wrapping. Eligible continuous controls accelerate during rapid encoder movement.

Phone and instrument share light/dark themes. The landscape phone UI expands horizontally to use available display space; the physical camera cutout is accommodated locally where applicable. The hardware's compact plots use the same semantic colors but adapt the information density to its display: wider granular and reverb diagrams, a keyboard that moves along an octave rail, and an arpeggiator illustration with all lowest reference pitches blue and highest reference pitches violet for the selected octave range. That illustration is not a live held-note transcription.

The older screenshots in [shots/](../shots/) are archival v0.37 images, not representations of the current UI.

## Integration notes

HOME/GLO holds are approximately 600 ms; REC hold approximately 700 ms. Tape sample import uses Android decoding and the sampler's WAV import path (distinct from the field recorder's decoder). SAVE PROJECT stores both decks' source WAVs, eight track configurations, generator configurations, mixer/FX and loop settings, and float loop PCM. The current project format is local and sample-rate/byte-order dependent; it is not promised to be portable between arbitrary devices.

## Firmware installation and compatibility

There are two distinct firmware families:

| | Native SAMPLER / surface v2 | Legacy sampler workbench |
|---|---|---|
| Source | [surface-firmware/](../surface-firmware/) | [firmware/](../firmware/) |
| Platform | fm1-base / Felucca | Original M-VAVE-derived firmware |
| Display | Local semantic renderer | Phone-issued drawing commands |
| Package/install | `sampler.fwsc`, Slipway or fm1-base installer | [Legacy workbench](../firmware/FM1-Sampler-Workbench.html) |
| APK | 0.41 or compatible later build | Older APKs; current APK retains legacy fallback |

Current development targets native SAMPLER. The USB product is **SAMPLER FM-1**; its provisional identity prefix is `FM-1_941`. It advertises USB audio input and output and companion communication; BLE and Wi-Fi are disabled. It is not a standalone sampler. The phone must be connected to produce sound and edit project state.

Use the [repository releases](../../../releases) for published artifacts where available. For current development builds use the source/build steps below rather than assuming a release attachment is current. Keep a verified stock/recovery firmware and an independently verified known-good package. A data backup is not necessarily a bootable firmware image.

**First installation / switching firmware families:** see [Surface v2 installation and recovery notes](surface-v2.md#installer-discovery). Verify device identity before writing. If the original firmware does not respond to the standard updater, restore verified stock using the legacy workbench before moving to SAMPLER. Do not write raw flash dumps as `.fwsc` packages. Do not assume USB detection alone establishes OTA compatibility.

For a device already running a compatible firmware, use Slipway's local-file installation or the pinned platform's local USB MIDI installer on a computer. Disconnect other MIDI applications first. The experimental prefix is not allocated for public distribution; coordinate with the platform maintainers before catalogue submission. APK-only changes need not be flashed.

## Field recorder development log

Earlier surface integration history is in [surface-v2.md](surface-v2.md). The field guide describes the DSP and user workflow; implementation-specific navigation changes are recorded here.

### 0.42-experimental.12 — separate noise selection and navigation

Commit [`f54a15b`](https://github.com/oliolioxinfrii/fm1-sampler/commit/f54a15bf1d622911bb9ed1d75c2d4c88974ada19). The initial noise interval is seeded near the main inspection cursor. Maintain an independent noise viewport and selection; pan/pinch/overview navigation never edits markers or invalidates the noise job. Coalesce graph drawing through requestAnimationFrame. Noise boundary stride is the greater of one sample and 1/120 of the visible span, normalized to source duration. Advertise at least one unit in the 14-bit surface v2 stride to avoid disabling SV_ACCEL at close zoom levels. K1 and K2 accelerate in NOISE SELECT.

### 0.43-experimental.13 — multitouch and overview isolation

Commit [`10a7fc4`](https://github.com/oliolioxinfrii/fm1-sampler/commit/10a7fc4c92ba339310c17ac652fa59be260acf30). Correct the mismatched CSS selector (`.popup` versus the actual `#popup`) so WebView does not intercept the graph's native touch gestures. The first contact owns the interaction: the strip is single-finger scrub only, while a second contact on the strip can join a gesture started on the graph without issuing a competing scrub. Use full two-dimensional contact distance and a fixed gesture-start anchor/span, with unclamped captured contact coordinates; reset gesture state on pointer release, cancellation and lost capture. No spectrogram renderer change.

### 0.44-experimental.14 — anchored offscreen boundary reveal

Commit [`e2f8eee`](https://github.com/oliolioxinfrii/fm1-sampler/commit/e2f8eee7fdc9c34b57626555df3288ad7a50d52c). The old follow logic only handled boundaries previously inside the viewport and translated a fixed-width window. Now any actual boundary edit outside the viewport expands toward the marker, keeping the opposite edge fixed. The marker's actual side determines the expansion, regardless of whether K1 or K2 is used. Add a margin equal to 10% of the prior viewport span, clamped to source duration. In-view edits, no-op edits, and manual pan, pinch or overview scrub leave the automatic framing inactive. DSP, encoder acceleration and overview scrubbing are unchanged.

Regression coverage in `tools/test_field_performance.js` includes touch selector, two-dimensional pinch, capture and cancellation, overview ownership, selection/job isolation, acceleration stride, previously offscreen markers moving in either direction, both viewport edges, recording endpoints and minimum noise interval. All three revisions are APK-only.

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

Run from the repository root. The wrapper pins fm1-base to a specific revision, including its submodules; use its documented dependencies and a clean checkout. First-time toolchain setup and device installation are detailed in [surface-v2.md](surface-v2.md).

```sh
bash tools/build_surface.sh --host
python3 tools/test_surface_firmware.py
bash tools/build_surface.sh
cp surface-firmware/build/sampler.fwsc \
   "surface-firmware/build/sampler-$(git rev-parse --short HEAD).fwsc"
```

The device package is `surface-firmware/build/sampler.fwsc`. The firmware identity and missing catalogue metadata warnings are intentional for development. On WSL without direct USB access, export the package to Windows and install via the platform updater rather than expecting Linux USB MIDI to be available.

### Engine regressions and diagnostics

```sh
cd engine
make -j"$(nproc)" "$PWD/build/test_app" "$PWD/build/test_study_layout" \
    "$PWD/build/test_surface_v2" "$PWD/build/test_field_controls" \
    "$PWD/build/test_project_save"
./build/test_app
./build/test_study_layout
./build/test_surface_v2
./build/test_field_controls
./build/test_project_save
```

Use the host simulator for firmware layout/communication regressions. Host tests do not establish real USB, audio or display behavior. For Android diagnostics: `adb logcat -s fm1sampler:I FM1Field:D` (or `adb.exe` on WSL). The [field guide](field-recording.md#performance-and-diagnostics) describes timing reports.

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

## 0.45-experimental.15 — project save and file navigation

Track the active project by directory identity after successful load or asynchronous save; do not infer identity from its display name. Save replaces the active directory, Save As requires a new name, and explicit OVERWRITE targets a selected saved project. Existing duplicate names are preserved and disambiguated in the list by creation time; successful Save As rebases unchanged project-private source references to the new snapshot. The writer stages the manifest, loop snapshot and embedded sources before exchanging the complete directories with Linux/Android renameat2 RENAME_EXCHANGE; if exchange is unsupported or staging fails, retain the previous snapshot and report failure. The project format remains version 1. Add FILES to both the original hub and Generative deck, plus direct SAVE PROJECT on Generative; remove the redundant OPEN THE EDITOR row from Tape's project menu, retaining the editor shortcut. APK only. Run `make "$PWD/build/test_project_save" "$PWD/build/test_study_layout"` from engine, then both executables, plus the existing regression suite. The host tests passed on the developer's WSL checkout at a92a47c; see validation status below.

## 0.45 — main-branch promotion (2026-12-01)

Promote the native SAMPLER surface v2 integration, field recorder restoration/navigation refinements and project management changes from the 0.45-experimental.15 development baseline to main. Remove only the debug version-name suffix and increment Android version code from 97 to 98; retain the existing debug application ID `com.ferluht.fm1sampler.experimental`, project format, firmware protocol and firmware identity. No DSP or firmware code change in the promotion commit. This is a source baseline, not publication of a signed APK or a new firmware package.

## Validation status

The native surface family has been built, installed and tested with a physical FM-1 and Android phone during development, including USB control/audio, native graphics and field-recorder performance trials. On the developer's WSL checkout at a92a47c (0.45-experimental.15), the full field JavaScript regression harness, test_project_save and test_study_layout passed. The developer subsequently accepted the current behavior for promotion. The supplied build log confirms the host tests, but does not document a complete Android build/install or exhaustive hardware/overwrite qualification. The version-only promotion itself has not been rebuilt or independently device-tested. Spectrogram generation, final preparation and WAV construction can still affect responsiveness. For testing on the Pixel 10a, use the same recording, FFT settings and viewport conditions when comparing changes.

The current target is Android. Historical iOS work is not a claim of current compatibility.


## 0.46-experimental.1 — spectral mixer (experimental)

Branch feature/spectral-mixer, based on 0.45. Revision XIV / Mixer III is the layout reference. Hold GLO toggles a mixer overlay without changing the underlying performance deck/page. Field recording retains its independent audio ownership; exit it first. Hold either octave button for theme; surface firmware forwards both edges, and the phone applies octave only on short release. SELECT track, ALGORITHM master, PRESETS channel state (live/mute/solo), K1–K4 existing level/pan/delay/room send. Channel gates ramp over 5 ms after sidechain, before dry mix and sends; prior wet tails decay. Sidechain detectors remain pre-fader. Project manifest v2 appends eight channel states; v1 remains readable. Master gain uses existing loop snapshot. The app captures contiguous post-fader stereo and measured wet/master samples only while mixer is open; 8192 Hann FFT at 10 Hz on UI thread, 256 logarithmic bins, fixed -80 dBFS floor, 280 ms power smoothing. Native renderer uses column coverage and a 256-entry virtual backing color table (88% maximum opacity, density limit 3), rather than browser mask rasterization. Firmware page 19 uses semantic meter payload kind 5 (40 track bytes + master and overload); install matching surface firmware. No external USB audio added. Native Android/firmware build and physical performance tests pending.

Follow-up: mixer selection is independent of the prior page/track; selecting a channel cannot stop an overdub or auto-load a Generative source. Restore prior track on exit. Meter frames are throttled to 10 Hz and excluded from the waveform blob cache. Phone persistence cycles 0/140/280/560/900 ms; master trace has a direct toggle. Test target: engine/build/test_mixer, plus test_app, test_generative, test_field_controls, test_surface_v2, test_study_layout, test_project_save and tools/test_surface_firmware.py. Source-level changes only; full host/device validation not yet performed.
