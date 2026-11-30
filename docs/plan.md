# Plan

Each milestone is specified in [requirements.md](requirements.md).

## Current status

Milestone 2 is built and heard on the device (levels still being tuned by ear):

- Brown noise, a rain loop and random thunder are mixed and sent to the Pico-Audio board over I2S (PIO, pins in [hardware.md](hardware.md#pins-and-breadboard-wiring)). The output rate is the samples' rate, 22.05 kHz, so nothing is resampled.
- The samples are QOA files embedded in flash and decoded one frame at a time. Their rate, pre-emphasis and level come from the `.info` files (CMake reads them), see [requirements.md](requirements.md#milestone-2-audio-samples).
- Sample prep normalizes in float to -3 dBFS before encoding. The sources (both samples and the noise) are leveled by ISO 532-1 perceived loudness, not peak. Rationale and sources: [sample-quality.md](sample-quality.md).
- Not tried yet: pre-emphasis (`PREEMPHASIS=0.5 sounds/qoa/make-qoa.sh`, off by default) and QOA at a higher rate (`RATE=32000`). Judge them by ear on the device.
- DMA plays a ring buffer, so decoding and the BOOTSEL read do not interrupt the audio.
- Volume is a set of levels plus mute, evenly spaced in dB. The level is a constant in the code. Range tuned against the [volume reference](hardware.md#volume-reference).
- The BOOTSEL button cycles test modes: the full mix, the samples alone (noise off, to compare their levels), then silence. Playback starts on power-up, in the full mix.
- Everything tuned by ear is in `tuning.h`.
- Code is split by job: `pinoise.cpp` (main and mixer), `sample.h` (QOA playback), `noise.cpp`, `gain.h`, `bootsel.cpp`, `sounds.cpp` (embedded files), `qoa_impl.c` (QOA decoder, built as C). Sound preparation is in `sounds/`: `qoa/make-qoa.sh` and `processing/` (see [sounds/README.md](../sounds/README.md)).
- The hardware watchdog is on, fed unconditionally. Test only: it must check that audio is alive in the real firmware.
- USB stdio is on, so `picotool load -f` reflashes without holding BOOTSEL.

Milestone 1 is done. The volume is a constant, so the [volume requirement](requirements.md#requirements) is met. Not done: gray noise, run-time volume, display, input controls.

| Milestone | Scope |
| --- | --- |
| 1 (done) | Brown noise, on/off button, constant volume, watchdog |
| 2 (to test on the device) | QOA audio samples (rain, thunder) mixed with the noise |
| 3 | Display and input controls |

## Sounds

[sounds/](../sounds/README.md) holds the originals and the script that converts them to QOA. The script works: each original becomes a QOA file with the same name, a loop is cut to 60 s (535 KB). The firmware uses the files named in `CMakeLists.txt`. The first rain (`483114`) sounded like pure noise through QOA; the second (`553390`) sounds much better on the device and is the one in the firmware.

## Later

- Equalizer: the brown noise is not adjustable. Add an EQ-like setting to shape its spectrum, as myNoise does.

## Documents

- [requirements.md](requirements.md): what the device must do, milestones, decisions, open questions.
- [hardware.md](hardware.md): parts, pins and breadboard wiring.
