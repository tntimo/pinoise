# Requirements

## Requirements

These apply to every milestone.

| Area | Requirement |
| --- | --- |
| Purpose | Standalone bedside noise generator for tinnitus, replacing the phone running myNoise. |
| Sound | Brown (favourite) and gray noise, with slow automatic variation like myNoise's Animate. |
| Volume | **MANDATORY, top priority:** at power-on the volume MUST be the last level set, including after unplugging. A knob position or a setting stored in software are both acceptable. One control for both channels. |
| Input | With the screen: joystick up/down for volume, buttons for on/off and switching noise. Without it: mono potentiometer (reading method not yet tested) and a push button. |
| Display | Waveshare Pico-LCD-1.3. Optional for the device to work. |
| Output | Works with the two included loudspeakers only, on the audio board's speaker header. No headphones, so the case needs no headphone jack opening. |
| Power | USB, with the Pico at the bottom of the device. No batteries, no remote. |
| Language | C++. |
| Watchdog | **MANDATORY:** the firmware MUST run with the hardware watchdog enabled, so a hang reboots the device. |
| Enclosure | Off-the-shelf box first (no own 3D printer). If nothing suitable exists, a part printed by a friend or ordered ready-printed. Inputs and controls must stay accessible. No electrical junction boxes. Must take the loudspeakers into account. **v0:** the original cardboard box, loudspeakers inside, only the USB cable passing in; open the box to operate the controls. |
| Buying | One complete order, shipped from within the EU (not the UK). Assume Amazon Prime, and compare totals with other shops including shipping. |

### Volume persistence

Applies when the volume can be changed at run time and is stored in software:

- Save about 2 s after the last change. A power cut within that window loses the change.
- Append each value to the next free slot and erase only when the sector is full. At boot, read the last valid entry.
- Alternate between two sectors, so a power cut during an erase leaves a valid copy.
- The watchdog timeout must exceed the longest blocking operation, including a sector erase (about 400 ms worst case).

## Milestone 1: noise

Noise generation with the BOOTSEL button as on/off. The volume is a constant, so the volume requirement is met.

## Milestone 2: audio samples

Mix QOA-encoded samples (`qoa.h`, C++) from flash with the generated noise. Figures are unbenchmarked estimates.

- Flash: the Pico 2 has 4 MB. All audio samples together take at most 3 MB (about 5.5 min at 22.05 kHz mono). The rest is for the firmware, the volume sectors and headroom. The 3 MB is a ceiling, not a target: shorter files are better because they leave room for more sounds.
- Rain loop with a 1–2 s crossfade at the seam, at most 60 s long (a longer recording is cut).
- Thunder once in a while: soft, distant rumbles at random intervals.
- Sample preparation: `sounds/qoa/make-qoa.sh` does all the processing in float and rounds to 16 bits once, with dither. It resamples with soxr and then lifts the true peak to -3 dBFS. The sources are quiet, so the gain is applied before encoding, not in the firmware, where it would raise the codec noise as much as the signal. Normalizing barely changes the QOA signal-to-noise ratio (measured +0.7 dB for the rain): it gives headroom and a known level.
- Playback rate: the output rate is the rate of the samples (22.05 kHz), so there is no resampling or interpolation at playback.
- Optional pre-emphasis: QOA's noise is flat while rain falls toward the highs, so the highs have the worst signal-to-noise ratio (measured about 8–11 dB above 5 kHz). `PREEMPHASIS=a` in the script encodes `x[n] - a·x[n-1]` and the firmware undoes it, which also lowers the noise in the highs. Off by default, until it has been judged by ear.
- Level matching: every source has a base gain `match_db` that makes them equally loud to the ear, before the volume control. The samples have it in `sounds/qoa/<loops|stingers>/<name>.info`, the generated brown noise in `sounds/noise.info` (the firmware's own noise code, run on the host). The mixer MUST use it. It is measured by `sounds/processing/loudness.py` with the ISO 532-1 (Zwicker) loudness model. Peak does not do this: after normalizing every peak is the same, and sources differ in crest factor (rain has about 22 dB). LUFS does not either: K-weighting was made for speech and music and under-reads bass, which is most of brown noise. ISO 532-1 models the equal-loudness contours and the masking between bands. A loop is steady, so its loudness is the median over its 3 s windows. A stinger such as thunder is loud briefly, so its loudness is that of its loudest 3 s window. The common loudness is that of the quietest source at its own level, so no gain is above 0 dB (the build checks it). The model needs the playback level: the script assumes one (`FULL_SCALE_DB_SPL`, not measured) and low frequencies lose loudness faster than the highs as the volume drops, so the match is exact only near that level. Tune the final balance by ear at the working volume, and check it at the lowest: each source has a manual level on the same dB scale as the volume (top level is gain 1), set on the device, through the real speakers. The base gain never depends on the number of sources: a soft limiter on the sum handles peaks that add up.
- The volume control applies to the mixed output.

### Audio buffering

Buffered audio covers the pause in flash access while the volume is written. Flash timings are typical values, not checked against the datasheet.

- Page program takes under 1 ms (worst about 3 ms); a 4 KB sector erase about 45 ms (worst about 400 ms).
- Keep about 50 ms of audio buffered, enlarged to about 500 ms just before an erase.
- During `flash_safe_execute`, DMA must play from SRAM without relying on an interrupt handler.

## Milestone 3: display and input

Use the display and its input controls.

## Decisions

### Codec: QOA

QOA fits more audio than ADPCM and sounds cleaner, while staying simple and light. Lengths are the most audio that fits in the 3 MB audio ceiling (of 4 MB flash), mono. All figures are unbenchmarked estimates.

| Codec | Max audio in 3 MB | Share of one core | Trade-off |
| --- | --- | --- | --- |
| IMA ADPCM, 22.05 kHz | 4.5 min | about 1% | Trivial, some added noise |
| **QOA, 22.05 kHz (picked)** | 5.5 min | a few % | Single small file, cleaner than ADPCM |
| MP3, 64 kbps | 6.5 min | 15–30% | Harder to loop without a gap |
| Opus, 48 kbps | 8 min | 20–50% | Most work to integrate, more RAM |

**Storage: flash, no microSD.** A few minutes of audio fit in flash with no extra hardware. A microSD module over SPI (for example on GP4–GP7) could hold hours of audio, but needs extra wiring and room in the case.

## Still to confirm

- [ ] Choice of enclosure after v0, including room and sound openings for the loudspeakers
- [ ] Loudspeaker screw hole diameter and the rest of the 3D shape
- [ ] Whether the three boards fit stacked: the audio connectors sit on the side where the screen plugs in
- [ ] Audio pins against the physical board's labels
