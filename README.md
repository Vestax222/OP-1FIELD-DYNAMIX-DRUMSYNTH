# DYNAMIX 321 for OP-1 Field

[Download DYNAMIX-321.pack](https://github.com/Vestax222/OP-1FIELD-DYNAMIX-DRUMSYNTH/raw/refs/heads/main/DYNAMIX-321.pack) · Open-Field 0.51, OP-1 Field 1.7.3 profile · experimental drum engine

SHA-256 `037cfca9e778567e0d4e39c59483b25bf8a68341ec817402e3710bfe4a10d9a5`

## Updating

Back up your current pack and drum sounds off-device first. Keep base.pack and other unrelated packs. Replace the old DYNAMIX file in packs/ with DYNAMIX-321.pack using the Open-Field pack manager or MTP, then reboot. If the old filename differs, remove the old DYNAMIX file after backing it up. For the same internal name (here dynamixb2), the higher version wins even if it later fails validation. The loader does not erase the old file. A different internal name may cause a collision. For recovery hold HELP while powering on and remove the new pack via MTP (OpenMTP on Mac), then restore the backup. Saved sounds may play differently.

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

[Control audit](AUDIT.md) · [Per-pad Nord comparison](pads.csv)

The pack shrank from 1,612,996 to 979,868 bytes. The old 35 × 5 × 2 × 2048 table of 16-bit samples alone used 1,433,600 bytes. The new tables use 512, 1024 or 2048 phase positions according to waveform complexity, preserving all five spectra anchors and both time states. All three cymbal tables keep 2048 positions. The reduction is lossy. The compact-only median spectral error was 28.825% versus 28.821% in 320. Shared strike calculations now adjust tone and noise balance, pitch sweep and decay response by model and visible parameters.

Across 2,790 paired Nord strikes (558 pads, five velocities, first 300 ms rendered on the host) median spectral-band error fell to 27.84%, mean to 32.95% from 33.76%, and the 90th percentile to 68.85% from 70.48%. Median envelope error moved from 25.31% to 25.25%. These are signal metrics, not perceptual percentages. Each CSV row averages the five velocities. Negative change means lower spectral error. 323 pads improved, 16 tied and 219 regressed at recorded precision. 42 pads have no matched data here. Largest regression by pad was B43 pad 4 (+7.35 points). This is an experimental tradeoff.

The Blackfin probes covered 1,800 onsets and 231 rapid retrigger boundaries with zero endpoints. The latter does not rule out audible clicks elsewhere. The 33,000 cycles per voice figure is a declared budget. Physical performance, loud chords and interaction with other pack collections still need validation.

## Building on Linux

Use an Open-Field SDK checkout with its Blackfin toolchain installed and the 1.7.3 profile. Run `bash test.sh /path/to/open-field` for the g++ host checks and `bash build.sh /path/to/open-field` to rebuild and validate the pack. The build stages compiler options in temporary storage. The compressed include contains model data. The host checks skip target ABI assertions. The native build retains them. The comparison dataset and emulator setup are external to this repository.

