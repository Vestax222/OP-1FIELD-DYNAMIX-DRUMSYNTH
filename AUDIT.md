# DYNAMIX 321 verification

The request used numbers 1–24 and 26–29. There was no separate item 25. Tests below cover the reported issues within the available host and emulator setup. None is a physical hardware sign-off.

| Item | Result and limits |
|---|---|
|1|Pitch changes the tone increment. The pitch test checks unchanged noise and click state after strikes. The layers still meet in the shared key gain, attack, EQ and distortion, so the combined signal can sound different.|
|2|26 groups in the engine picker. No system preset submenu.|
|3|Red Mix controls lock, Shift controls Edit All. Tested by input events.|
|4|35 waves in requested order. Position-to-storage round trips pass. Harmonic 7 is an extension.|
|5|RISE and FALL describe pitch direction. The numeric range remains.|
|6|Negative noise dynamics can start darker and open over time on a low-pass. A swell is expected.|
|7|Boosted click path retained. Audibility depends on masking and key attack. No calibrated hardware loudness test.|
|8|Blue press with Edit All resets all 24 keys and locks in the test.|
|9|321 uses shared velocity response curves. Tested 30 velocities across 600 pads. Physical key velocity distribution unknown.|
|10|Click gain and smoothing respond to velocity. Exact Nord click match remains open.|
|11|Median change from velocity 30 to 31 was +0.34 dB, maximum +0.58 dB over 300 ms. This measures RMS, not every tail.|
|12|Six tracked voices per drum slot, with brief outgoing fades. Stress probes from one to six voices are instruction measurements, not physical DSP cycle counts.|
|13|600 factory key configurations. Reference coverage and matching remain incomplete.|
|14|Quarter note precedes eighth. Timing test checks the interval.|
|15|Swing alternates 2:1, and triplet eighths use two thirds of a straight eighth. Equal hit counts therefore differ in duration.|
|16|Attack ramps the whole key. The test checks gain state on onset.|
|17|Center pan gain from 320 retained. Loud simultaneous hits can exceed unity before the device mixer. Comparison against other hardware engines remains open.|
|18|Shift+slots 1–8 opens the picker while DYNAMIX owns the active drum page. All eight input codes exercised. No global shortcut from an unrelated slot.|
|19|Source, native pack and results versioned on GitHub.|
|20|Click level/type on blue and key level/mono group on yellow.|
|21|White attack/release. Release scales both layer decay times. It is not a note-off envelope.|
|22|44 calibration candidates plus baseline and final evaluations. Separate 30 × 600 velocity renders. See pads.csv for all gains, regressions and missing pairs.|
|23|Encoder round trips and monotonic base decay and release checked. This does not prove all combinations sound perceptually monotonic.|
|24|Group label drawn at upper right above Shift.|
|26|Lock and Edit All draw value bars. Off has an empty fill.|
|27|Arrow test checks a doubling of the increment and return. Octave is temporary and independent of stored pitch.|
|28|The fine and numeric bend ranges each display OFF at zero. No negative-zero label.|
|29|New test recreates the displayed controls on a different key via encoder input. The first 208 stereo blocks match exactly at velocities 1, 30, 31, 64, 100 and 127 across all 26 groups, three runs. No pad-indexed sound corrections.|

## Emulator evidence

Three clean compilations produced byte-identical packs. Three firmware boots ran DYNAMIX. The recorded stereo peaks were 0.300, 0.500 and 0.512. No sample reached 0.999 in these sequences. The third sequence sent 23 rapid note-ons at varying velocities. This does not rule out audible artefacts or overloading with other combinations.

![Emulator kit list, slot shortcut, Noise, Click and Mix pages](screens.png)
