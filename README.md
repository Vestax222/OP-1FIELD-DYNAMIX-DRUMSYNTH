# DYNAMIX 320 for OP-1 Field

[Download dynamix.pack](../../raw/refs/heads/main/dynamix.pack) · Open-Field 0.51, OP-1 Field 1.7.3 profile · experimental drum engine

SHA-256 `29aac20efc307f46d237171397fb7ee4df9c4c824653cbe7711ddc65de195b18`

## Updating

Back up your current pack and drum sounds off-device first. Keep base.pack and other unrelated packs. Replace the old DYNAMIX file in packs/ with dynamix.pack using the Open-Field pack manager or MTP, then reboot. If the old filename differs, remove the old DYNAMIX file after backing it up. For the same internal name (here dynamixb2), the higher version wins even if it later fails validation. The loader does not erase the old file. A different internal name may cause a collision. For recovery hold HELP while powering on and remove the new pack via MTP (OpenMTP on Mac), then restore the backup. Saved sounds may play differently.

## Playing

Drum → Shift+T1 → DYNAMIX. With its T1 page open, press the yellow encoder or Shift+one of slots 1–8. This opens the engine's own list. The system engine selector has no custom preset submenu. Scroll with an encoder or the arrows. Press yellow or red to load, blue or white to cancel. Shift+blue/yellow jumps directly to the previous/next group. **Changing groups clears current edits and velocity locks for that slot. Save first.**

There are 26 groups of 24 keys across banks A and B. The last group in each bank covers 47–50 and overlaps 45–48. The active group appears at top right. Outside the list the arrows transpose up to three octaves either way without editing pitch. Octave is temporary per slot. White/red presses change pages. Blue resets the selected key, or all 24 with Edit All Keys on.

|Page|Blue|Yellow|White|Red|
|---|---|---|---|---|
|Tone|Pitch / Pan|Wave / Spectra|Freq / Dyn Filter|Decay / Mode|
|Noise|Tone Bend / Time|Noise Decay / Mode|Noise Freq / Dyn Filter|Noise Resonance / Filter Type|
|Click|Click Level / Type|Key Level / Mono Group|Key Attack / Release|Retrig / Rate|
|Mix|Noise Level / Tone Level|EQ Gain / Freq|Dist / Type|Key Vel Lock / Edit All Keys|

Second function uses Shift. Lock is off or 1–127. Release scales the duration of both bodies, independent of note-off. Negative dynamic filter can open a low-pass over time, creating a swell. Bend RISE starts below target and FALL above it. OFF replaces negative zero. Wave order is sine, triangle, saw, square, HP square, pulse, Drum 1–7, T-Bridge 1–2, FM 1–4, Harmonic 1–7, Perc 1–4, Cymbal 1–3, Ring 1–2. Harmonic 7 is a DYNAMIX extension.

Retrigger starts at a quarter note. Eighth triplets take two thirds of the straight interval, so eight hits finish earlier. Swing alternates long and short at 2:1. The engine targets six active voices per drum slot. Short outgoing fades may overlap.

## Sound and verification

320 removes hidden key-specific corrections. Pitch no longer drives the independent noise and click paths. The click transient starts 32 samples later to clear the onset fade. Click gain, key attack, velocity curves and output gain were revised. Median rendered RMS increased 3.33 dB against 319. Leave mixer headroom. Simultaneous loud hits can exceed unity before mixing.

Host tests repeated three times cover control changes, matching settings across keys, isolated layers, timing, reset, locks and storage. Each pass exercised 37,050 encoder changes and 3,744 strikes plus storage tests. Thirty velocity sweeps across 600 pads included 30 → 31 (median +0.36 dB, maximum +0.63 dB). This does not certify every possible combination. Blackfin onset probes covered 600 pads at velocities 1, 64 and 127. The declared 33,000 cycles per voice is a budget. Physical performance and compatibility with other pack collections remain unverified.

Across 70 calibration passes the paired comparison set covered 558 pads × five velocities (2,790 Nord hits, first 300 ms). Median spectral-band / envelope errors fell from 32.70% / 28.03% for the initial shared model to 28.82% / 25.31%. Version 319 with per-pad corrections scored 26.00% / 10.41%. Only 932 of 2,790 hits improved spectrally over 319. These are signal metrics, not perceptual similarity percentages. The remaining 42 pads lack matched references in this evaluation. No recording or firmware is included.

## Building on Linux

Use an Open-Field SDK checkout with its Blackfin toolchain installed and the 1.7.3 profile. Run `bash test.sh /path/to/open-field` for the g++ host checks and `bash build.sh /path/to/open-field` to rebuild and validate the pack. The build stages compiler options in temporary storage. The compressed include contains model data. The host checks skip target ABI assertions. The native build retains them. The comparison dataset and emulator setup are external to this repository.

Three emulator boots of the distributed pack loaded all 66 packs and produced DYNAMIX drum audio. Recorded stereo peaks were 0.233, 0.523 and 0.532. These sequences do not establish worst-case headroom or confirm physical device timing.
