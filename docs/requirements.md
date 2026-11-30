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

### Volume persistence

Applies when the volume can be changed at run time and is stored in software:

- Do not write to flash on every step: turning the volume through several levels would cause many writes. Save once, about 2 s after the last change (a starting value, not measured).
- If the power is cut within those 2 s, the last change is lost and the device starts at the previously saved volume.
- Append each value to the next free slot and erase only when the sector is full. At boot, read the last valid entry.
- Alternate between two sectors, so a power cut during an erase leaves a valid copy.
- The watchdog timeout must exceed the longest blocking operation, including a sector erase (about 400 ms worst case).

## Milestone 1: noise

Noise generation with the BOOTSEL button as on/off. The volume is a constant, so the volume requirement is met.

## Milestone 2: audio samples

Mix QOA-encoded samples from flash with the generated noise.

- Flash: the samples are embedded in the firmware image, which must fit in the 4 MB flash together with the volume sectors. Now the code is about 32 KB.
- Rain loop: crossfaded at the seam, at most 60 s long (a longer recording is cut).
- Thunder: soft, distant rumbles at random intervals.
- Sample preparation: `sounds/qoa/make-qoa.sh`, steps in [sounds/README.md](../sounds/README.md). The gain is applied before encoding, not in the firmware.
- Playback rate: the rate of the samples, 22.05 kHz. Nothing is resampled at playback.
- Pre-emphasis: optional, off by default (`PREEMPHASIS` in the script, undone by the firmware).
- Level matching: every source has a base gain `match_db`, applied before the volume control, so the sources sound equally loud. The samples have it in their `.info` file, the generated brown noise in `sounds/noise.info`. The mixer MUST use it. It is computed by `sounds/processing/loudness.py` (ISO 532-1). No base gain is above 0 dB, and the build checks it. Each source also has a manual level in `tuning.h`. A soft limiter on the sum handles peaks that add up. Background: [theory.md](theory.md).
- The volume control applies to the mixed output.

### Audio buffering

Buffered audio covers the pause in flash access while the volume is written. Timings are from the W25Q32RV datasheet (AC characteristics), for the 133 MHz STR / 84 MHz DTR version, typical and maximum.

- Page program (tPP): 0.25 ms typical, 2 ms maximum. 4 KB sector erase (tSE): 30 ms typical, 240 ms maximum.
- Keep about 50 ms of audio buffered, enlarged to about 500 ms just before an erase.
- During `flash_safe_execute`, DMA must play from SRAM without relying on an interrupt handler.

## Milestone 3: display and input

Use the display and its input controls.

## Decisions

### Codec: QOA

QOA fits more audio than ADPCM and sounds cleaner, while staying simple and light. Flash per minute is for mono audio. The share of one core is an unbenchmarked estimate.

| Codec | Flash per minute | Share of one core | Trade-off |
| --- | --- | --- | --- |
| IMA ADPCM, 22.05 kHz | 662 kB | about 1% | Trivial, some added noise |
| **QOA, 22.05 kHz (picked)** | 535 kB | a few % | Single small file, cleaner than ADPCM |
| MP3, 64 kbps | 480 kB | 15–30% | Harder to loop without a gap |
| Opus, 48 kbps | 360 kB | 20–50% | Most work to integrate, more RAM |

**Storage: flash, no microSD.** A few minutes of audio fit in flash with no extra hardware. A microSD module over SPI (for example on GP4–GP7) could hold hours of audio, but needs extra wiring and room in the case.
