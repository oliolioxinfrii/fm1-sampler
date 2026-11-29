# Field recorder

[← FM-1 Sampler](../README.md) · [Surface firmware](surface-v2.md)

The field recorder is an independent, non-destructive examination and sample-preparation environment. It is intended for listening to and inspecting environmental recordings, removing unwanted material, and preparing selected sounds for the Tape or Generative deck. The phone displays the detailed spectrogram and runs the signal processing; the FM-1 handles transport, navigation and parameter editing. This guide describes Android 0.41-experimental.11.

## Contents

- [Opening and recording](#opening-and-recording)
- [Controls and inspection](#controls-and-inspection)
- [Spectrograms, FFT sizes and frequency bins](#spectrograms-fft-sizes-and-frequency-bins)
- [Analysis window functions](#analysis-window-functions)
- [Restoration](#restoration)
- [Preparation and export](#preparation-and-export)
- [Example workflows](#example-workflows)
- [Performance and diagnostics](#performance-and-diagnostics)
- [References](#references)

## Opening and recording

Hold HOME from the deck to enter its selected hub. Hold HOME in the original editor to switch to the field recorder; hold HOME in the field recorder to switch back. Hold REC in a hub to return to the selected deck. PROJECT > FIELD RECORDING is another entry point where available.

When no recording is loaded, the phone presents a centered **LOAD FILE** dialog. There is no synthetic demonstration sound. Choose an audio file that Android Web Audio can decode, or press REC on the FM-1 to start microphone capture; press REC again to end it. A successful decode or nonempty capture dismisses the dialog. Cancelling, a failed decode or an empty capture does not unlock the other editing controls. Before a source exists, short REC and the existing long HOME/REC/GLO actions remain available. Other hardware editing, transport and background touchscreen controls are locked.

Microphone capture requests unprocessed mono PCM (echo cancellation, automatic gain and noise suppression off), capped at five minutes. The actual microphone and sample rate depend on Android's selected audio route. Imported recordings retain their decoded channel count and sample rate within the workspace; the Android decoder may resample. Field audio uses Web Audio while the native Oboe streams are paused. Verify which input/output Android uses, especially with USB audio attached. The original audio file is not overwritten.

A loaded source remains in memory for the lifetime of the field WebView. It is not a persisted project. Importing another recording resets the examination, noise profile and processing settings.

## Controls and inspection

### Physical controls

| Control | Action |
|---|---|
| SELECT | Cycle SOURCE, RESIDUE and OUTPUT monitoring |
| PRESETS | FFT length: 256, 512, 1024, 2048, 4096, 8192 |
| ALGORITHM | Analysis window: RECT, HANN, HAMMING, BLACKMAN, B-HARRIS |
| K1, no window | IN (selection start) |
| K2, no window | OUT (selection end) |
| K3, no window | POS (audition start position) |
| K4, no window | PITCH (final preparation, −24 to +24 semitones) |
| K1–K4, processor open | Parameters of that processor |
| FX | DC offset toggle |
| SEL | Declick |
| ENV | Dehum |
| LFO | Denoise |
| EDIT | Filter |
| GLO | Expand |
| HOME | Compress |
| SAVE | Gain |
| ARP | Fade |
| SEQ | Normalize |
| PLAY | Start/stop audition |
| REC | Start/stop microphone capture |
| Hold GLO | Shared light/dark theme |
| Hold HOME / REC | Hub/deck navigation |

Processor buttons open/close the corresponding window where a window exists, except the direct DC toggle. Opening a processor is distinct from enabling it; adjust a parameter to activate the processor, or use the register toggle / ACTIVE–BYPASSED control. Reverse is available in the phone register. A slow encoder rotation provides fine increments; fast rotation accelerates continuous sample controls, filter cutoffs, compressor controls, fades, denoise noise-selection boundaries and denoise sensitivity, not discrete window/slope/frequency choices. The FM-1 display shows the selected processor's schematic or a reduced source spectrogram and authoritative parameter readouts.

### The three lanes

| Lane | Meaning |
|---|---|
| SOURCE | Original decoded signal, before restoration |
| RESIDUE | Signal removed by the restoration chain or the selected stage |
| OUTPUT | Retained/restored signal, before preparation |

If $x[n]$ is the source and $y[n]$ is the retained signal, the chain residue is

$$r[n]=x[n]-y[n],\qquad x[n]=y[n]+r[n].$$

This identity is applied independently to each channel (up to numerical precision). Residue is not inherently noise: it contains *everything* the selected processing removed or changed, including phase differences caused by filters. Listen to it as a check against overprocessing. CHAIN Δ monitors the entire chain; PROCESS Δ selects the difference between the input and output of the focused restoration stage. Bypassed stages have no individual residue. RES ×4 boosts residue visualization and monitoring by a factor of four (approximately +12.04 dB); it does not change the exported signal.

### Time navigation

IN (blue) and OUT (green) bound the interval to audition or export. POS (violet) chooses where ordinary audition starts within that interval. The separate dashed inspection cursor is placed by tapping a lane; it is used for scrub and seeds the first noise-selection interval independently of IN/OUT.

- Tap to place the inspection cursor. Drag to pan; pinch to zoom. The bottom waveform overview shows the whole source and visible interval, and can reposition that view.
- FULL returns to the complete recording; FIT frames IN–OUT. Neither changes the actual selection.
- SCRUB auditions short snippets around the inspection cursor as it moves.
- Select a lane to monitor it. PLAY begins at POS (or IN if POS is at the end); LOOP repeats IN–OUT. FINAL instead auditions the transformed selection from its beginning.
- The native screen is a reduced visualization, not a substitute for the phone's detailed time/frequency examination.

## Spectrograms, FFT sizes and frequency bins

A waveform plots amplitude against time. A spectrogram shows the evolution of frequency content: horizontal position is time, vertical position is frequency (logarithmic in this application), and color represents spectral intensity. The source, residue and output share the same display settings so differences can be examined directly.

### From samples to frequency bins

A discrete Fourier transform (DFT) expresses a finite block of $N$ audio samples as complex frequency coefficients. For a windowed block beginning near time $m$, the convention used here is

$$X_m[k]=\sum_{n=0}^{N-1}x[m+n]w[n]e^{-2\pi i kn/N}.$$

Here $w[n]$ is the analysis window and $k$ the bin index. An FFT is an efficient algorithm for evaluating that DFT, not a different transform. Repeating the calculation on overlapping blocks is a short-time Fourier transform (STFT). The spectrogram visualizes its intensity as a function of time and frequency. See [1–3].

For sample rate $f_s$,

$$f_k=k\frac{f_s}{N},\qquad \Delta f=\frac{f_s}{N},\qquad T=\frac{N}{f_s}.$$

The bin spacing is $\Delta f$ in hertz; the duration of a block is $T$ in seconds. Real-valued audio has conjugate-symmetric DFT coefficients, so only bins $0$ through $N/2$ (inclusive) are required for the nonnegative-frequency spectrum. The last bin is the Nyquist frequency $f_s/2$. Bin zero is DC.

The actual selectable sizes are below. At other sample rates, scale durations inversely with $f_s$ and bin spacing proportionally to $f_s$.

| FFT $N$ | Nonnegative bins | Block at 48 kHz | Spacing at 48 kHz | Spacing at 24 kHz |
|---:|---:|---:|---:|---:|
| 256 | 129 | 5.33 ms | 187.50 Hz | 93.75 Hz |
| 512 | 257 | 10.67 ms | 93.75 Hz | 46.875 Hz |
| 1024 | 513 | 21.33 ms | 46.875 Hz | 23.4375 Hz |
| 2048 (default) | 1025 | 42.67 ms | 23.4375 Hz | 11.71875 Hz |
| 4096 | 2049 | 85.33 ms | 11.71875 Hz | 5.859375 Hz |
| 8192 | 4097 | 170.67 ms | 5.859375 Hz | 2.9296875 Hz |

**Bin spacing is not the same as frequency resolution.** A tone between bins generally distributes energy over several bins. The window's main-lobe width, sidelobes, signal duration, relative amplitudes and noise determine whether nearby tones can actually be distinguished. Doubling FFT size halves bin spacing but also doubles the block duration, so sudden events become less localized in time.

For a 48 kHz recording with FFT 4096, 60 Hz lies between bins 5 (58.59 Hz) and 6 (70.31 Hz). At FFT 8192, the bin spacing is approximately 5.86 Hz; 50 Hz and 60 Hz are still less than two bins apart. A broad window can merge them. Do not identify a hum source from a single pixel or assume the nearest bin is the exact tone frequency.

### How the application renders bins

The phone uses centered analysis blocks with nominal hop $H=N/8$ (87.5% overlap between neighboring nominal blocks). At full extent or when zoomed out, it adaptively increases the sampled time stride by powers of two to avoid computing many frames for the same display column. Each horizontal column represents a sampled/quantized time center; it is not a guarantee that every transient in a long interval was analyzed.

Vertical display rows span logarithmically spaced frequency bands, normally from about 40 Hz to Nyquist. Where several FFT bins fall in a row's band, the renderer takes their maximum intensity. If the band contains no bin center, it interpolates between neighboring bin powers at the band's geometric midpoint. This is visual bin aggregation, not summing energy across the band or creating additional FFT resolution. The DC bin is not normally shown as its own row. The FM-1 uses an even smaller 36 × 21 intensity map with quantized colors and markers.

For a channel $c$, the display applies coherent-gain normalization to the magnitude:

$$A_c[k]=\frac{q_k |X_c[k]|}{\sum_n w[n]},\qquad
q_k=\begin{cases}1&k=0\text{ or }N/2\\2&\text{otherwise.}\end{cases}$$

Channel powers are averaged, not the waveforms mixed before taking the FFT. Thus stereo channels with opposite polarity do not cancel in the displayed intensity. The displayed level is

$$L[k]=10\log_{10}\left(\max\left(10^{-12},\frac{1}{C}\sum_{c=1}^{C} A_c[k]^2\right)\right).$$

Color is clipped to a common −90 to 0 dBFS scale (with an optional residue display boost). A bin-centered full-scale sinusoid in each channel is approximately 0 dBFS under this convention. This is a normalized spectral magnitude display expressed in decibels; it is not calibrated sound pressure level, total band energy or a power spectral density in dB/Hz. Changing the window or FFT size can change displayed broadband noise levels even when the audio is unchanged.

### Choosing a size

| Listening task | Suggested starting FFT at 48 kHz | What to look for |
|---|---:|---|
| Clicks, handling noise, short transients | 256–1024 | Narrow vertical features; accurate event timing |
| Bird calls, speech, general environmental material | 1024–2048 | Balance between changing pitch and timing |
| Sustained tonal sounds or hum | 4096–8192 | Finer spacing for horizontal bands and harmonics |

These are starting points, not processing presets. Zoom in to inspect a short event, and compare sizes when interpretation is ambiguous. Larger FFTs increase computational work and may cause longer redraws.

## Analysis window functions

The FFT treats the selected finite segment as one period of a periodic signal. If the signal does not join smoothly at the segment's ends, its spectrum spreads into bins that would otherwise have little energy. This is **spectral leakage**, not necessarily real noise. Tapering the sample block reduces this effect, at the cost of broadening the central spectral peak. See [4–6].

Let $\theta=2\pi n/(N-1)$ for $0\le n<N$. The application uses symmetric windows with the following weights. The approximate peak sidelobe levels and main-lobe widths below describe ideal large-$N$ windows, not measurements of a recording. Main-lobe width is between the first zeros in units of FFT bins.

| Window | Weight $w[n]$ | Main lobe | Peak sidelobe |
|---|---|---:|---:|
| RECT | $1$ | 2 bins | −13 dB |
| HANN | $0.5-0.5\cos\theta$ | 4 bins | −31 dB |
| HAMMING | $0.54-0.46\cos\theta$ | 4 bins | −43 dB |
| BLACKMAN | $0.42-0.5\cos\theta+0.08\cos(2\theta)$ | 6 bins | −58 dB |
| B-HARRIS | $0.35875-0.48829\cos\theta+0.14128\cos(2\theta)-0.01168\cos(3\theta)$ | 8 bins | −92 dB |

| Window | When to use it |
|---|---|
| Rectangular | No taper. Useful for precisely periodic/bin-centered signals, or comparing narrow nearby peaks of similar strength. Leakage can dominate weak neighboring details for ordinary recordings. |
| Hann (default) | A general-purpose balance of leakage suppression and resolution. Good first choice for most field recordings. |
| Hamming | Reduces the strongest nearby sidelobe relative to Hann, while retaining similar central width. More distant sidelobes decay more slowly than Hann. |
| Blackman | Stronger sidelobe suppression; useful when weaker frequency features are near stronger tones, provided their separation exceeds the broadened peak. |
| Four-term Blackman–Harris | Very strong sidelobe suppression for examining low-level features around loud stationary sounds; greatest broadening among the five options. |

The window is an analysis weighting, not an EQ curve. The frequency spectrum of the window itself influences the apparent line shape. For example, at 48 kHz and FFT 2048, a Hann window's approximate four-bin main lobe spans about 94 Hz between its first zeros. Blackman–Harris at the same size spans about 188 Hz. These widths are not a universal two-tone resolution criterion, but explain why choosing a stronger taper may make closely spaced peaks harder to separate.

Try the same stationary tone or bird call with RECT, HANN and B-HARRIS without changing the FFT size or zoom. A halo that changes substantially with the window is likely influenced by leakage. If weak nearby structure is obscured by a strong peak, increase FFT size before concluding it is absent.

**Important:** PRESETS and ALGORITHM change only the observation/display FFT and its window. They do not change the sound, the noise profile, the filter slopes, or the internal denoiser's fixed transform. The grain windows in the Tape sampler are also unrelated.

## Restoration

Restoration attempts to separate unwanted material from the source. Stages are applied in the following order, regardless of the order in which you open their windows:

\[
\text{DC offset}\rightarrow\text{Declick}\rightarrow\text{Dehum}\rightarrow
\text{Denoise}\rightarrow\text{Filter}\rightarrow\text{Expand}.
\]

Inactive stages are skipped. Each enabled stage has its own difference signal. Use the register to bypass stages, inspect the focused process residue, and compare the retained signal against the original.

### DC offset — FX

Removes each channel's arithmetic mean,

$$y[n]=x[n]-\frac{1}{M}\sum_{j=0}^{M-1}x[j],$$

where $M$ is the recording length in frames. This recenters an offset waveform. It is not a general low-frequency noise removal operation.

### Declick — SEL

Automatic isolated-impulse repair. The implementation tests local sample differences and replaces qualifying isolated outliers with the average of the immediate neighbors. It has no adjustable threshold in the current interface. Useful for isolated clicks; not intended to repair sustained clipping, large impacts or every audible pop. Monitor PROCESS Δ for removal of desirable attacks.

### Dehum — ENV

| K1 | AUTO, 50 Hz, 60 Hz |
|---|---|

AUTO compares estimated 50 Hz and 60 Hz harmonic content near the beginning of the signal presented to the stage; it may select neither when the detected hum is weak. Manual modes target the specified fundamental. A cascade of narrow IIR notch filters suppresses the fundamental and up to six harmonics total below the processing frequency limit. Use a larger display FFT to inspect horizontal harmonic bands. For music or tonal recordings, compare the residue: a notch cannot know whether a matching frequency belongs to hum or to the desired sound.

### Denoise — LFO

Noise-profile-based spectral attenuation is useful for relatively stationary background sounds such as fan noise or a constant hiss. It is not a source-separation model and does not identify semantic sound categories.

1. Open DENOISE. The selection view shows a source spectrogram, the violet-outlined candidate, surrounding context and a full-recording navigation strip. It is independent of the main IN/OUT markers.
2. K1 NOISE IN and K2 NOISE OUT adjust the candidate boundaries, with fine slow rotation and accelerated fast rotation. Step size scales with the visible time span (zoom in for precision, zoom out for coarse movement). Drag the spectrogram to pan, pinch to zoom, or tap/drag the full-recording strip to reposition the viewport. Touching either graph never changes the candidate or the main IN/OUT markers. The first finger determines gesture ownership: the overview strip is single-finger scrub only, while a gesture started on the spectrogram can use a second finger on the strip without jumping the viewport. Pinch uses the full two-dimensional distance between contacts. The initial interval is near the main inspection cursor; editing a boundary outside the viewport expands the view toward that boundary, keeping the opposite viewport edge fixed and adding a small margin where the recording permits. This also applies if the boundary was already offscreen before the edit. In-view edits and manual navigation do not automatically reframe the selection.
3. AUTO searches the whole original recording, including later sections, for the longest detected non-silent, spectrally stationary interval. It averages up to eight fixed 1024-sample spectra per analysis cell (at most 1600 cells), compares 12 logarithmically grouped frequency-band powers and overall level against a running reference, and breaks the run on sufficiently large changes. This is a heuristic, not semantic noise recognition: a sustained wanted tone may also be selected. Inspect the highlighted interval and adjust it before learning.
4. LEARN computes the noise profile from that exact interval on the restoration worker, enables denoising and switches to the learned spectrum line graph. K1/K2 now adjust reduction and sensitivity.
5. From the learned graph, LEARN returns to selection without applying changes; AUTO returns to selection and proposes another candidate. LEARN again commits the new interval. The previous profile stays active until a replacement is learned; export metadata records the actual learned bounds, not a pending selection.

| Mode | K1 | K2 |
|---|---|---|
| Noise selection | Noise IN | Noise OUT |
| Learned spectrum | Reduction, 0–36 dB | Sensitivity, 0–100% |

K3/K4 are unassigned. Compare SOURCE, OUTPUT and PROCESS Δ, and replay processed audio after edits complete.

The algorithm uses its own fixed 1024-sample FFT, 256-sample hop and sine analysis/synthesis weighting $w[n]=\sin(\pi(n+0.5)/1024)$, independent of display settings. The learned profile is the mean squared magnitude per bin and per channel over complete frames in the selected interval of the **original source**. At least 1024 samples are required; several representative frames are preferable.

If $P[k]$ is the measured frame power and $\widehat{P}_N[k]$ the learned noise power, the unsmoothed gain is

$$g[k]=\max\left(10^{-R/20},\sqrt{\max\left(0,1-\frac{\beta\widehat{P}_N[k]}{\max(P[k],10^{-12})}\right)}\right),\qquad \beta=0.45+2.5S/100.$$

$R$ is REDUCTION in dB and $S$ is SENSITIVITY in percent. The implementation smooths neighboring bin gains and successive frames, applies them to the complex spectrum, and reconstructs the signal by weighted overlap-add with normalization. The original phases are retained within each frame. This is a spectral-subtraction-style estimate, not a guarantee of removing precisely $R$ dB of audible noise. Excessive settings may create watery or musical-noise artifacts, or suppress wanted harmonics.

### Filter — EDIT

| Knob | Range | Slow detent |
|---|---|---|
| K1 High-pass | 20–2000 Hz | 5 Hz |
| K2 Low-pass | 500–24000 Hz | 50 Hz |
| K3 HP slope | 6, 12, 24, 48 dB/oct | Discrete |
| K4 LP slope | 6, 12, 24, 48 dB/oct | Discrete |

A high-pass reduces low-frequency material; a low-pass reduces high-frequency material. The slopes describe the approximate asymptotic attenuation per octave in the stopband, not a sharp cutoff or exact attenuation at the cutoff itself. A 24 dB/oct slope becomes about 24 dB more attenuated per octave sufficiently far into the stopband.

The implementation uses a first-order filter for 6 dB/oct and cascaded biquads for higher slopes. HIGH-PASS at 20 Hz is bypassed; LOW-PASS at or above $0.48 f_s$ is bypassed. Thus the nominal 24 kHz slider limit is not always the effective bandwidth. The filter graph is a response schematic. Because the filters are causal, residue can include phase-shifted wanted signal near the transition band. Start with gentle slopes, then increase as necessary. Accelerated cutoff edits retain exact frequency labels.

### Expand — GLO

A downward expander attenuates quiet material more strongly than loud material. THRESHOLD determines the level below which attenuation starts; ATTENUATION caps that reduction.

| K1 | K2 |
|---|---|
| Threshold −75 to −10 dB | Attenuation 0–48 dB |

The detector uses linked channels and smoothed attack/release behavior. For detector level $L$ and threshold $T$, the target gain in decibels is $\max(-A,\min(0,L-T))$, where $A$ is attenuation. This is not a hard noise gate. It can reduce background between calls or impacts but cannot remove background while a louder desired event is present. Excessive settings can make tails disappear or produce pumping.

## Preparation and export

Preparation is applied to the selected interval of the retained audio, separately from restoration. Use FINAL to see and hear the transformed selection. The ordinary OUTPUT lane remains the full restored source and does not include the preparation chain.

| Stage (actual order) | Control | Function |
|---|---|---|
| Compress | HOME: threshold −60–0 dB, ratio 1–16:1, attack 1–100 ms, release 20–600 ms | Soft-knee dynamic-range compression (linked-channel envelope). Release slow step 5 ms; acceleration available. |
| Pitch | K4 with no window, ±24 st | Resampling changes pitch and duration together |
| Reverse | Phone register | Reverse the selected audio in time |
| Gain | SAVE: −24 to +24 dB | Uniform level multiplier |
| Fade | ARP: fade in/out 0–2000 ms each | Linear fades, limited individually to half the transformed selection |
| Normalize | SEQ | Peak normalization to −1 dBFS |

Above the compressor's soft-knee region, a detector input level $L$ is mapped to $T+(L-T)/r$ dB, where $T$ is threshold and $r$ the ratio. Attack and release affect how quickly the detector responds; they are not amounts of gain reduction. Compression reduces dynamic range, while gain and normalization scale the entire signal.

A pitch shift of $s$ semitones resamples with rate $2^{s/12}$. For example, +12 semitones doubles frequency and halves duration; −12 halves frequency and doubles duration. It is not an independent time-preserving pitch-shift algorithm. Gain $G$ dB corresponds to amplitude multiplication by $10^{G/20}$. Positive gain or transient boosts may exceed full scale; inspect FINAL and use appropriate gain/normalization before saving. WAV export quantizes/clamps to the 16-bit PCM range.

### Saving

- **SAVE OUTPUT:** exact restored audio between IN and OUT, followed by preparation in the order above.
- **SAVE RESIDUE:** selected interval of the chain or focused stage difference, without preparation or RES ×4 monitoring boost.

Both write WAV files into the native USER sample library, with an additional custom FM-1 RIFF metadata chunk describing source name, sample coordinates, enabled parameters, processing order and any learned noise profile. The original source audio is not embedded. This metadata describes an edit; it is not a self-contained reloadable field project. The Tape sampler may normalize levels again when loading an exported sample.

Exports wait for the current exact restoration. Saving a long selection may take time, including final transforms, WAV encoding and native storage writes. The save dialog reports progress. Confirm the new material in the file manager before leaving the field workspace.

## Example workflows

### Isolating a short bird call

Load the recording, start with Hann / FFT 2048, and zoom in around the call. Inspect and listen to SOURCE. Place IN/OUT around the desired event with a little space for fades. If needed, remove rumble with a modest high-pass; learn a noise profile from an adjacent noise-only interval. Compare stage and chain residue for lost portions of the call. Apply short fades, audition FINAL, and SAVE OUTPUT.

### Removing steady electrical hum

Use 4096 or 8192 with Hann or Blackman to inspect low-frequency harmonic bands. Choose AUTO or a manual 50/60 Hz setting and compare the residue. The denoiser is not a substitute for selecting the correct hum fundamental. If the recording contains useful low tones, prefer targeted dehum over an indiscriminate high-pass.

### Designing a texture from unwanted material

After examining the restoration stages, monitor RESIDUE instead of OUTPUT. A signal normally discarded as noise may make interesting granular material. RES ×4 helps hear quiet residual detail; SAVE RESIDUE preserves the original residue level. Load the result into a Tape granular or Generative track and adjust it there.

## Performance and diagnostics

The full restoration chain is evaluated on a Web Worker, separate from WebView input and rendering. While edits are pending, the previous exact signal may remain visible. For a sufficiently narrow viewport (at most eight seconds and 30% of the recording), the worker may calculate an approximate local preview first, using up to two seconds of context on each side. It is labelled PREVIEW. Once a complete exact result is available it replaces the local preview. When an unchanged denoise prefix is cached, redundant local processing is skipped. The cache reuses immutable upstream results with a 96 MiB stage-output budget; this is **not** the app's total memory limit.

Rapid edits are coalesced and stale results are rejected. Already-playing audio is a snapshot; replay to audition new restoration settings. Source audition does not require restoration. Processed playback and export wait for the exact current restoration; short scrub snippets may use the last completed retained/residue signal. Spectrogram reconstruction, final transforms and WAV construction still run synchronously and can cause short UI pauses. Longer or multichannel recordings and larger observation FFTs cost more time and memory.

For developers, from the repository root:

```sh
node tools/test_field_performance.js
adb logcat -s FM1Field:D fm1sampler:I
adb shell dumpsys meminfo com.ferluht.fm1sampler.experimental
```

On Windows via WSL use adb.exe. FIELD_RENDER reports full-render duration, stage reuse, cache size and whether the result was accepted. FIELD_PERF aggregates operation counts and average/maximum times in milliseconds, including draw, spectrogram, waveform, preview_render, restore_total, individual stages, final_render, input_batch and surface_feedback. Worker times are not UI thread stalls; compare draw/input timings separately. For regression testing use the same recording, viewport, FFT size, window and enabled stages before and after a change.

The field asset is bundled locally at [field-recording.html](../android/app/src/main/assets/field-recording.html). Analysis settings are defined in analysisWeights/specFrame/specBackground; restoration in applyRestorationStage and restorationWorkerMain; preparation in finalSignal. No remote web content or AI audio generation is required.

## References

The following cover the underlying signal-processing concepts; the control mappings, formulas specific to the implementation, bin rendering, and processing ranges above are derived from the application source.

1. Wolfram MathWorld, [Discrete Fourier Transform](https://mathworld.wolfram.com/DiscreteFourierTransform.html) and [Fast Fourier Transform](https://mathworld.wolfram.com/FastFourierTransform.html).
2. Wikipedia, [Short-time Fourier transform](https://en.wikipedia.org/wiki/Short-time_Fourier_transform).
3. Wikipedia, [Spectrogram](https://en.wikipedia.org/wiki/Spectrogram).
4. Wolfram MathWorld, [Apodization Function](https://mathworld.wolfram.com/ApodizationFunction.html), [Hanning Function](https://mathworld.wolfram.com/HanningFunction.html), [Hamming Function](https://mathworld.wolfram.com/HammingFunction.html), [Blackman Function](https://mathworld.wolfram.com/BlackmanFunction.html).
5. Wikipedia, [Window function](https://en.wikipedia.org/wiki/Window_function) and [Spectral leakage](https://en.wikipedia.org/wiki/Spectral_leakage).
6. SciPy, [Window functions](https://docs.scipy.org/doc/scipy/reference/signal.windows.html), including the [four-term Blackman–Harris window](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.windows.blackmanharris.html).

[Return to main README](../README.md)
