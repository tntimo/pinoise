# Plan

Each milestone is specified in [requirements.md](requirements.md).

## Current status

A hardware test in `pinoise.cpp`, to check the audio chain:

- Brown noise at a fixed low volume, sent to the Pico-Audio board over I2S (PIO, GP26 to GP28, 48 kHz).
- The BOOTSEL button toggles playback. Playback starts on power-up.
- The hardware watchdog is on, fed unconditionally. Test only: it must check that audio is alive in the real firmware.
- USB stdio is on, so `picotool load -f` reflashes without holding BOOTSEL.

Not done: volume control, saved volume, gray noise, display, input controls.

| Milestone | Scope |
| --- | --- |
| 1 | Noise generation, volume saved and restored, watchdog |
| 2 | QOA audio samples (rain, thunder) mixed with the noise |
| 3 | Display and input controls |

## Documents

- [requirements.md](requirements.md): what the device must do, milestones, decisions, open questions.
- [hardware.md](hardware.md): parts, pins and breadboard wiring.
