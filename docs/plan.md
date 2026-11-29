# Plan

Each milestone is specified in [requirements.md](requirements.md).

## Current status

A hardware test in `pinoise.cpp`, to check the audio chain:

- Brown noise sent to the Pico-Audio board over I2S (PIO, GP26 to GP28, 48 kHz).
- Volume is 64 audible levels plus mute, evenly spaced in dB. The level is a constant in the code. Range tuned against the [volume reference](hardware.md#volume-reference).
- The BOOTSEL button toggles playback. Playback starts on power-up.
- The hardware watchdog is on, fed unconditionally. Test only: it must check that audio is alive in the real firmware.
- USB stdio is on, so `picotool load -f` reflashes without holding BOOTSEL.

Not done: changing the volume at run time, saved volume, gray noise, display, input controls.

| Milestone | Scope |
| --- | --- |
| 1 | Noise generation, volume saved and restored, watchdog |
| 2 | QOA audio samples (rain, thunder) mixed with the noise |
| 3 | Display and input controls |

## Documents

- [requirements.md](requirements.md): what the device must do, milestones, decisions, open questions.
- [hardware.md](hardware.md): parts, pins and breadboard wiring.
