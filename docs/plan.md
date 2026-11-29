# Plan

Each milestone is specified in [requirements.md](requirements.md).

## Current status

A hardware test in `pinoise.cpp`, to check the audio chain:

- Brown noise sent to the Pico-Audio board over I2S (PIO, GP26 to GP28, 48 kHz).
- Volume is 64 audible levels plus mute, evenly spaced in dB. The level is a constant in the code. Range tuned against the [volume reference](hardware.md#volume-reference).
- The BOOTSEL button toggles playback. Playback starts on power-up.
- The hardware watchdog is on, fed unconditionally. Test only: it must check that audio is alive in the real firmware.
- USB stdio is on, so `picotool load -f` reflashes without holding BOOTSEL.

Milestone 1 is done. The volume is a constant, so the [volume requirement](requirements.md#requirements) is met. Not done: gray noise, run-time volume, display, input controls.

| Milestone | Scope |
| --- | --- |
| 1 (done) | Brown noise, on/off button, constant volume, watchdog |
| 2 | QOA audio samples (rain, thunder) mixed with the noise |
| 3 | Display and input controls |

## Sounds

[sounds/](../sounds/README.md) holds the originals and the script that converts them to QOA. The script works: the rain recording becomes a 66 s looping QOA file of 580 KB.

## Later

- Equalizer: the brown noise is not adjustable. Add an EQ-like setting to shape its spectrum, as myNoise does.

## Documents

- [requirements.md](requirements.md): what the device must do, milestones, decisions, open questions.
- [hardware.md](hardware.md): parts, pins and breadboard wiring.
