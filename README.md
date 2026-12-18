# DYNAMIX 323 for OP-1 Field

[Download DYNAMIX-323.pack](https://github.com/Vestax222/OP-1FIELD-DYNAMIX-DRUMSYNTH/raw/refs/heads/main/DYNAMIX-323.pack) · Open-Field 0.51, OP-1 Field 1.7.3 profile · experimental drum engine

SHA-256 `85b119539d083dbfb555c9a4260b5199f55f2a45de22dcf40b8838f2ca1d312b`

## Updating

Back up your current pack and drum sounds off-device first. Keep base.pack and other unrelated packs. Replace the old DYNAMIX file in packs/ with DYNAMIX-323.pack using the Open-Field pack manager or MTP, then reboot. If the old filename differs, remove the old DYNAMIX file after backing it up. For the same internal name (here dynamixb2), the higher version wins even if it later fails validation. The loader does not erase the old file. A different internal name may cause a collision. For recovery hold HELP while powering on and remove the new pack via MTP (OpenMTP on Mac), then restore the backup. Saved sounds may play differently.

## Playing

Choose Drum → Shift+T1 → DYNAMIX. Press T1 to return to the instrument. Shift+blue press selects the previous group and Shift+yellow press selects the next. **Changing groups clears the active slot's edits and locks. Save first.** The 26 groups contain 24 sounds each and cover all 600 bank A and B sounds. The last two groups in each bank overlap by 12 keys.

White and red presses change pages. Blue resets the selected key, or all keys with Edit All on. The unshifted yellow press, octave arrows and Shift+slots now pass through to the firmware. The current group is at top left. The Shift indicator is on the right. Chromatic kit mode and user-curated layouts are outside this version.

## Optional stock USER browser

The library is identical to 322. If already installed, keep it and skip this step.

[Download DYNAMIX-323-USER-presets.zip](https://github.com/Vestax222/OP-1FIELD-DYNAMIX-DRUMSYNTH/raw/refs/heads/main/DYNAMIX-323-USER-presets.zip)

The pack alone includes the groups. For Shift+slot browsing the stock firmware also needs user presets. This archive is for the raw filesystem layout tested in the emulator. It is not a pack-manager import or a normal audio sample import. Only use it if your developer disk view exposes these exact locations. Back up your presets first. Copy just the files, keeping both folder paths intact, without replacing folders or overwriting existing names.

- 26 JSON files in `user/drum_presets/user/`
- 26 silent RAW placeholders in `user/audio/preset_drum/user/`

Never put the JSON files directly in `user/drum_presets/`. If you cannot see those paths, skip the archive. Use Shift+blue or Shift+yellow presses and save individual sounds with the firmware instead. Restart after transfer. In drum mode use Shift+slot → USER and scroll to DYNAMIX. The custom engine row under Shift+T1 has no child list in this SDK. To undo the library install remove only the files added from the archive.

|Page|Blue|Yellow|White|Red|
|---|---|---|---|---|
|Tone|Pitch / Pan|Wave / Spectra|Freq / Dyn Filter|Decay / Mode|
|Noise|Tone Bend / Time|Noise Decay / Mode|Noise Freq / Dyn Filter|Noise Resonance / Filter Type|
|Click|Click Level / Type|Key Level / Mono Group|Key Attack / Release|Retrig / Rate|
|Mix|Noise Level / Tone Level|EQ Gain / Freq|Dist / Type|Key Vel Lock / Edit All Keys|

Second function uses Shift. Lock is off or 1–127. Release scales the duration of both bodies, independent of note-off. Negative dynamic filter can open a low-pass over time, creating a swell. Bend RISE starts below target and FALL above it. OFF replaces negative zero. Wave order is sine, triangle, saw, square, HP square, pulse, Drum 1–7, T-Bridge 1–2, FM 1–4, Harmonic 1–7, Perc 1–4, Cymbal 1–3, Ring 1–2. Harmonic 7 is a DYNAMIX extension.

Retrigger starts at a quarter note. Eighth triplets take two thirds of the straight interval, so eight hits finish earlier. Swing alternates long and short at 2:1. The engine targets six active voices per drum slot. Short outgoing fades may overlap.

## Verification

[Catalog thumbnail](dynamix.png) • The existing audit and pad comparison in this repository describe version 321. The source on main is still version 321. This download is the 323 beta.

323 changes shared tone and noise response, the velocity curve and synthesized click transients. The bank settings are unchanged. In a calibration comparison covering 558 pads and five velocities per pad, median spectral error over the first 300 ms fell from 26.77% to 26.02%. Mean spectral error per pad improved on 295 pads, stayed unchanged on 10 and increased on 253. No matched score was available for the other 42. The 77 cymbal-wave patches remain a weak point. Their median spectral error fell from 52.33% to 51.87% while envelope error rose from 29.38% to 29.97%. These measurements describe the calibration recordings and do not estimate perceived similarity.

323 uses a separate interpolated sine for clean sub tones and interpolation at low pitch on reduced-resolution tables. A longer downward sweep on low drumheads restores some of the impact of a kick. Peak compression and less drive reserve headroom for strong hits. For a clean sub start with SINE, zero Dist, zero noise, zero click, neutral EQ and no bend. Distortion and ring modulation are intentional when enabled.

This is an experimental build. Keep mixer headroom, especially for overlapping bass sounds. Physical OP-1 Field timing and interaction with every installed pack are unverified.

