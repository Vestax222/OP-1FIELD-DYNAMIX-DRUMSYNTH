# DYNAMIX 324 for OP-1 Field

[Download 324 with the DYNAMIX browser library](https://github.com/Vestax222/OP-1FIELD-DYNAMIX-DRUMSYNTH/raw/refs/heads/main/DYNAMIX-324.zip)

Pack SHA-256 `de840a3e35cf03c41dd34c037f2c245479bf39253b8420f3b07874c47576ee8a`

DYNAMIX 324 • OP-1 Field • Open-Field 0.51 • 1.7.3 profile • beta

Back up your sounds, slots and previous pack off the device first.
Remove the previous DYNAMIX pack using the Open-Field manager. The ID
changed from dynamixb2 to dynamix. Do not leave both installed.
Install DYNAMIX-324.pack through the manager. Leave base.pack in place.

Drum > Shift+T1 > DYNAMIX selects the engine. With T1 active, Shift+press
yellow advances through the 26 built-in groups. Shift+press blue goes back.
Save first. Group changes clear edits and velocity locks on that slot.

For Drum > Shift+slot > DYNAMIX, copy BOTH dynamix subfolders from the
included library to the matching paths on the device. This requires a
filesystem view that exposes these exact paths. The ordinary packs folder
cannot substitute for them.

user/drum_presets/dynamix/         26 JSON files
user/audio/preset_drum/dynamix/    26 silent RAW files for the stock browser

Copy only the two dynamix subfolders. Never replace user, audio or
drum_presets. Never place JSON loose in drum_presets. If either target
already exists, stop and back it up before merging. If the parent paths
are hidden, skip this step and use the built-in group controls.
Eject and restart. Choose Drum, Shift+slot, DYNAMIX, then A01-04, etc.
The stock Shift+T1 engine selector has no child list for custom drums.
The sound is synthesized live. The silent files are browser placeholders.

For recovery hold HELP during power-up, remove the new pack via MTP,
remove only the preset files you added, and restore your backup.


## Controls

|Page|Blue|Yellow|White|Red|
|---|---|---|---|---|
|Tone|Pitch / Pan|Wave / Spectra|Freq / Dyn Filter|Decay / Mode|
|Noise|Tone Bend / Time|Noise Decay / Mode|Noise Freq / Dyn Filter|Noise Resonance / Filter Type|
|Click|Click Level / Type|Key Level / Mono Group|Key Attack / Release|Retrig / Rate|
|Mix|Noise Level / Tone Level|EQ Gain / Freq|Dist / Type|Key Vel Lock / Edit All Keys|

Second function uses Shift. Lock is off or 1–127. Release scales the duration of both bodies, independent of note-off. Negative dynamic filter can open a low-pass over time, creating a swell. Bend RISE starts below target and FALL above it. OFF replaces negative zero. Wave order is sine, triangle, saw, square, HP square, pulse, Drum 1–7, T-Bridge 1–2, FM 1–4, Harmonic 1–7, Perc 1–4, Cymbal 1–3, Ring 1–2. Harmonic 7 is a DYNAMIX extension.

Retrigger starts at a quarter note. Eighth triplets take two thirds of the straight interval, so eight hits finish earlier. Swing alternates long and short at 2:1. The engine targets six active voices per drum slot. Short outgoing fades may overlap.

## 324 beta

This version adjusts low drumhead harmonics, cymbal excitation, output headroom and noise seeds. A02 pad 1 has Noise Decay 14. No preset name is painted on the engine panel. The catalog artwork requires a catalog listing. Importing the pack locally may show a generic icon.

Across 2,790 paired strikes from 558 pads the mean spectral error changed from 31.92% to 31.86%, while the median changed from 26.02% to 26.04%. C-wave median error decreased from 51.87% to 50.08%. These are calibration measurements on the first 300 ms. The synth still differs substantially from the Nord. Hardware timing, other pack combinations and the physical installation are unverified. Keep mixer headroom for overlapping voices.

The older source and audit on this branch refer to 321.

## Playing with velocity

Turn Edit All Keys off to change one key. Key Vel Lock must be off to hear incoming velocity. On Noise, Shift+yellow selects the decay mode. After the named modes, 1–50 increases how much softer strikes shorten the decay. Noise Decay sets the duration at maximum velocity. Shift+white controls the velocity-dependent filter sweep. With a low-pass filter, positive values open the attack on stronger hits. Negative values can produce a swell. The filter must be enabled.

Tone Bend and its shifted Time control affect the start of the pitch envelope. FALL starts above the target and RISE below it. A harder hit increases that initial deviation. OFF removes the bend. There is no independent sustained velocity-to-pitch control.

The pitch scale uses MIDI note numbers. 36 through 47 are C2 C#2 D2 D#2 E2 F2 F#2 G2 G#2 A2 A#2 B2. Add 12 for each octave. A half step on the displayed number, such as 36.5, is 50 cents. Middle C is 60. Modal and metallic sounds may have a different strongest audible frequency.

## 324 checks

In the firmware emulator the stock Shift+slot list displays DYNAMIX after copying the two folders. The engine is selected under Drum with Shift+T1.

![Drum slot 3 browser](browser324.png)

![Engine panel](panel324.png)

The 600 keys at all 127 velocities produced 76,200 non-silent single hits without reaching the digital rails in the first 300 ms. Maximum absolute correlation between the eight tested white-noise voice positions was 0.0161 or less. Named decay modes currently change the decay rate. They do not model each hardware envelope shape independently.

![Slots 1 through 8 and Shift+T1 in the emulator](slots324.png)
