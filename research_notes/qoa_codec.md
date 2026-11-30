# QOA codec internals, quantization noise, and quality on noise-like signals

Labels used: **[DOC]** = stated in a cited source. **[CALC]** = my arithmetic from DOC values. **[SIM]** = my own bit-exact Python re-implementation of the qoa.h encoder (script: `C:\Users\tntim\AppData\Local\Temp\claude\1b5418834a7671cc\dfd1244e-f6bd-4cb0-a4fd-28db1a362179\scratchpad\qoasim.py`; 40000-sample synthetic signals, mono, one seed). **[RECALL]** = from my memory, not fetched, verify before relying on it. No source measured QOA SNR; all SNR numbers below are [SIM] or [CALC].

## 1. Exact algorithm (slice, scale factors, residual bits, LMS, bitrate)

### Takeaway
QOA is fixed-rate ADPCM-style: 20 samples per 64-bit slice = 4-bit scale-factor index + twenty 3-bit residual codes, a 4-tap sign-sign LMS predictor, and a 16-entry scale-factor table that grows as (s+1)^2.75. The 3 bits give only 8 reconstruction levels per slice, which caps SNR on unpredictable signals at about 15 dB [SIM].

### Cited Findings
- Slice = 20 samples of 16-bit PCM in 64 bits; "3.2 bits of storage space" per sample; 5x smaller than 16-bit PCM. Frame = 8-byte header + 16-byte LMS state per channel + 256 slices per channel. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Constants: `QOA_SLICE_LEN 20`, `QOA_SLICES_PER_FRAME 256` (5120 samples/frame), `QOA_LMS_LEN 4`. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Slice packing: 4-bit scalefactor index (decoder: `(slice >> 60) & 0xf`) followed by twenty 3-bit residual codes (`slice = (slice << 3) | quantized`). — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Scale-factor table (16 entries): 1, 7, 21, 45, 84, 138, 211, 304, 421, 562, 731, 928, 1157, 1419, 1715, 2048; defined as `round(pow(s+1, 2.75))`. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Dequantization: `dequant_tab[s][q] = round_ties_away_from_zero(scalefactor_tab[s] * dqt[q])` with `dqt = {0.75, -0.75, 2.5, -2.5, 4.5, -4.5, 7, -7}`. So 8 levels per slice: +-0.75, +-2.5, +-4.5, +-7 times the scale factor. Smallest set (s=0): +-1, 3, 5, 7. Largest (s=15): +-1536, 5120, 9216, 14336. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Encoder quantization: `scaled = qoa_div(residual, sf)` (reciprocal table, round away from zero), `clamp(-8, 8)`, mapped by `qoa_quant_tab[17]` to a 3-bit index, then reconstructed through the dequant table. Residuals beyond 8 x sf are clamped (overload). — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- LMS: prediction = `(sum of weights[i]*history[i]) >> 13` over 4 taps; update: `delta = residual >> 4` (residual = the dequantized residual), `weights[i] += history[i] < 0 ? -delta : delta` (sign of history only, hence "sign-sign"), then history shifts and takes the new reconstructed sample. Prediction uses previously **decoded** samples. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- LMS init: weights {0, 0, -(1<<13), (1<<14)} (= {0,0,-1,2} in Q13), history 0. — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Encoder scale-factor choice: per slice, all 16 scale factors are tried (starting from the previous slice's); rank = sum of squared reconstruction error + `weights_penalty^2`, where the penalty is `max(0, (sum w_i^2 >> 18) - 0x8ff)`; lowest rank wins. No noise shaping in the reference encoder (the page below says it is possible). — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- Constant bitrate: 277-278 kbit/s for 44.1 kHz stereo; "exactly 3.2 bits" per sample; 32 kHz stereo ~201 kbit/s. — [phoboslab 2023/02](https://phoboslab.org/log/2023/02/qoa-time-domain-audio-compression), [phoboslab 2023/04](https://phoboslab.org/log/2023/04/qoa-specification)
- Lossiness comes from quantizing the residual to one of eight hard-coded values; encoder-side noise shaping (choosing residual codes smarter than rounding) could improve quality. — [Hydrogenaudio wiki](https://wiki.hydrogenaudio.org/index.php?title=QOA)
- Author on possible improvements: noise shaping, precomputing best LMS weights per block. — [phoboslab 2023/02](https://phoboslab.org/log/2023/02/qoa-time-domain-audio-compression)
- The spec PDF (draft 03, qoaformat.org) was fetched but is compressed binary; the WebFetch tool could not extract text. The details above come from qoa.h, the reference implementation. — [spec](https://qoaformat.org/qoa-specification-draft-03.pdf)

### Inferences
- [CALC] 64 bits / 20 samples = 3.2 bits/sample. Of this, 3.0 bits are residual and 0.2 bit is scale-factor side information (4/20). Header and LMS state per frame add a little (24 bytes per 5120 samples per channel = 0.0375 bit/sample), matching the quoted "278 kbit/s" (44100 x 2 x 3.2 = 282 kbit/s raw; the blog's figure is slightly lower than this arithmetic, source ambiguous).
- [CALC] Adjacent scale-factor ratios: sf[1]/sf[0] = 7, sf[2]/sf[1] = 3, ..., sf[15]/sf[14] = 1.19. Step size resolution is coarse at the bottom (up to 7x jumps) and fine at the top (about 1.5 dB per index).
- [CALC] Quantizer noise floor at s=0: levels +-1, 3, 5, 7 give a spacing of 2 LSB, so high-resolution noise is about Delta^2/12 = 0.33 LSB^2 (-4.8 dB re 1 LSB^2; Delta^2/12 per [Wikipedia: Quantization](https://en.wikipedia.org/wiki/Quantization_(signal_processing))). [SIM] floor on a clean sine at low level was about -3 dB re 1 LSB^2, consistent. Absolute floor is about -93 dBFS, essentially the 16-bit floor.
- [CALC] Maximum representable residual is 7 x 2048 = 14336 (clamp at 8 x sf, then mapped to index 7x). The residual range, not the 16-bit range, is what limits the loudest noise (see section 2).

### Gaps
- Spec PDF text not read directly; qoa.h is the primary substitute (the spec is described as a single page, derived from it).

## 2. Does SNR depend on input level? (relative vs absolute noise)

### Takeaway
Across the useful range the noise is relative to the signal: SNR stays roughly constant (about 15 dB for white noise, about 20 dB for pink noise, about 33 dB for brown noise) because the scale factor tracks the residual level. Noise is absolute only at the bottom (step floor at about -90 dBFS) and the top (residual overload above about -14 dBFS rms for Gaussian white noise). A peak around -15 dBFS is in the good range; a normalized noise-like signal can overload.

### Cited Findings
- Scale factor chosen per 20-sample slice by minimizing squared error over all 16 candidates — [qoa.h](https://raw.githubusercontent.com/phoboslab/qoa/master/qoa.h)
- The author says QOA "can introduce a bit of noise that is audible if you wear headphones and turn up the volume", and describes it as white noise — [phoboslab 2023/02](https://phoboslab.org/log/2023/02/qoa-time-domain-audio-compression)
- Model caveat: the uniform-noise model fails "for low-level signals in high-resolution ADCs, and simple waveforms" — [Wikipedia: Quantization](https://en.wikipedia.org/wiki/Quantization_(signal_processing))

### Inferences
[SIM] results (single-channel, Gaussian-shaped signals scaled to the stated RMS, integer rounded; "noise" = decoded minus original). SNR in dB, noise in dBFS RMS.

| RMS level (dBFS) | white SNR | white noise | pink SNR | pink noise | brown SNR | brown noise | 1 kHz sine SNR |
|---|---|---|---|---|---|---|---|
| -15 | 14.9 | -29.9 | 20.3 | -35.3 | 34.0 | -49.0 | 70.4 |
| -25 | 15.5 | -40.5 | 20.2 | -45.2 | 33.3 | -58.3 | 65.9 |
| -35 | 15.1 | -50.1 | 19.7 | -54.7 | 32.1 | -67.1 | 57.9 |
| -45 | 14.4 | -59.4 | 18.6 | -63.6 | 30.9 | -75.9 | 48.3 |
| -55 | 13.4 | -68.4 | 16.8 | -71.8 | 25.0 | -80.0 | 38.3 |
| -65 | 11.9 | -76.9 | 14.0 | -79.0 | 26.4 | -91.4 | 28.5 |

- Constant-SNR regime: for white noise from -15 to -35 dBFS the SNR is 15 +- 0.5 dB; noise drops 1 dB per dB of signal. Noise is relative to signal here.
- Low-level degradation: SNR falls (white: 14.4 at -45, 11.9 at -65) because the smallest scale factors (1, 7, 21) are too coarse a ladder; at -65 dBFS the chosen scale factor sits at 0-2. The sine's SNR falls 1 dB/dB below -25 dBFS because the noise floor stops at about -93 dBFS (absolute, 16-bit-like floor).
- Top-end overload, derivation [CALC + RECALL]: the dequant levels are sf x {0.75, 2.5, 4.5, 7}. The optimal 8-level Gaussian quantizer (Lloyd-Max, Max 1960) has levels about {0.245, 0.756, 1.344, 2.152} x sigma [RECALL, not fetched]. Matching the innermost level: sigma = 0.75 x sf / 0.245 = 3.06 x sf. At sf = 2048 this gives sigma about 6270 = -14.4 dBFS RMS. Louder Gaussian noise cannot be matched, and the clamp at 8 x sf distorts it. The [SIM] at -6 dBFS RMS gave only 5.5 dB SNR (that test also overshoots int16 because of Gaussian peaks, so it is a stress test, not a fair number). At -15 dBFS RMS the scale factors already sit at 13.9 on average (max 15), i.e. at the ceiling.
- For the user's rain sample "peaking around -15 dBFS": a rain/noise signal has crest factor about 12 dB or more (Gaussian peaks at 4 sigma = 12 dB) [CALC], so RMS is about -27 dBFS, matching the [SIM] -25/-35 rows: SNR about 15 dB (white-like) to 20 dB (pink-like), noise about -40 to -55 dBFS.
- Normalizing the peak to 0 dBFS would put RMS about -12 dBFS, above the -14.4 dBFS overload point, so normalizing is the worse choice for QOA on noise-like material [CALC from SIM + table]. Verify with the actual sample if it matters.
- Dependence on level in practice: do not boost the sample; there is no benefit above about -35 dBFS RMS (SNR flat), and a cost above about -14 dBFS RMS. Boosting the playback gain afterwards raises the added noise equally.

### Gaps
- No published measurement of QOA SNR vs level exists in the sources I found. [SIM] used synthetic signals, a single seed and one-channel encoding; real rain recordings were not tested.
- Lloyd-Max level values are from memory (unfetched).

## 3. Prediction gain: noise-like vs tonal signals

### Takeaway
A 4-tap LMS predictor gains almost nothing on white noise (the innovation is the signal), a moderate amount on pink, and a lot on brown or tonal signals. Quantization noise is roughly proportional to the residual power, so SNR is the sum of prediction gain and the quantizer SNR (about 15 dB).

### Cited Findings
- ADPCM = DPCM plus an adaptive scale factor before quantizing the difference; benefit is lower bit rate for a given SNR — [Wikipedia: ADPCM](https://en.wikipedia.org/wiki/Adaptive_differential_pulse-code_modulation)
- Prediction residual is "the remaining signal after the subtraction of the filtered modeled signal" — [Wikipedia: LPC](https://en.wikipedia.org/wiki/Linear_predictive_coding) (this page does not discuss prediction gain or white noise).
- Gaussian rate-distortion function R(D) = 1/2 log2(sigma^2/D) — [Wikipedia: Rate-distortion theory](https://en.wikipedia.org/wiki/Rate%E2%80%93distortion_theory)

### Inferences
- [CALC] Inverting the Gaussian R(D): D = sigma^2 x 2^(-2R). Each bit divides distortion by 4 = 6.02 dB. At R = 3 bits: 18.06 dB. If all 3.2 bits were spent: 19.3 dB. This is the information-theoretic ceiling for a memoryless Gaussian source; it needs vector quantization and entropy coding.
- A fixed 3-bit scalar quantizer on a Gaussian source is about 3.4 dB below the 18.06 dB ceiling: Lloyd-Max 8-level Gaussian SNR about 14.6 dB [RECALL]. [SIM] white noise gave 14.9-15.5 dB, within 1 dB of this, so the sign-sign LMS and scale-factor search add essentially no gain on white noise. Prediction gain on white input is about 0 dB (my reading of the white result vs 14.6).
- Observed prediction gain, SNR above the white case [SIM]: pink about +5 dB (20.2 vs 15.5), brown about +18 dB (33-34 vs 15.5), sine about +55 dB (70 vs 15.5, limited by the 16-bit floor). The 4-tap predictor, backward adaptive with no side info, tracks low-order spectral tilt only.
- Quantization noise is white-ish (flat spectrum) whatever the input spectrum, because it is the residual quantization error with no noise shaping [inference; consistent with the author's "white noise" description]. For colored signals (pink, brown) it can exceed the signal at high frequencies.
- Reason noise-like signals are the worst case: a Gaussian noise sample is independent of the past, so prediction cannot lower the residual power, and the residual stays at the signal power; with 8 levels only about 15 dB SNR is possible. Tonal and low-pass signals have residual power far below signal power, so the same 3-bit quantizer is spent on a much smaller number [CALC/inference; standard predictive-coding theory, no single source fetched].

### Gaps
- No source explicitly states prediction gain for rain; the numbers are from synthetic noise, not real rain. Real rain has impulsive droplet transients and a spectral tilt, so it may sit between white and pink.
- Theory pages fetched (Wikipedia) did not state prediction gain; textbook citation (Jayant and Noll, Digital Coding of Waveforms) not fetched.

## 4. Published benchmarks and community reports; comparison with IMA ADPCM and others

### Takeaway
The author published no objective quality numbers, only subjective statements, and the community reports are anecdotal: QOA beats IMA ADPCM, loses to MP3/Vorbis mainly through its noise, and is not transparent on some material.

### Cited Findings
- Author's listening claim: "no detectable difference" to his "(admittedly aging) ears"; the chart is explicitly subjective; QOA "sounds worse than FLAC" and "doesn't compress as much as MP3"; some sounds get noise "audible if you wear headphones and turn up the volume" — [phoboslab 2023/02](https://phoboslab.org/log/2023/02/qoa-time-domain-audio-compression)
- Benchmark post (2h43 stereo Blade Runner 2049 track) measures speed and size only (QOA decode 2.996 s, 333 MB; MS-ADPCM decode 3.690 s, 417 MB); no SNR or other quality metric; author: "take these results here with a huge grain of salt" — [phoboslab 2023/04](https://phoboslab.org/log/2023/04/qoa-specification)
- qoaformat.org claims "better quality and compression than ADPCM" without numbers — [qoaformat.org](https://qoaformat.org/)
- Hydrogenaudio wiki: "not intended to compete with current lossy encoders in terms of near-transparency at low bitrates"; no measured quality data (no SNR, PEAQ/ODG, listening tests) — [Hydrogenaudio wiki](https://wiki.hydrogenaudio.org/index.php?title=QOA)
- Godot proposal 9133: QOA "somewhat loses to MP3 and Vorbis", mainly due to noise "also somewhat present in ADPCM-XQ"; "much better than IMA-ADPCM"; standard IMA-ADPCM "loses drastically on quality"; ADPCM-XQ still has "noticeable artifacts" — [godot-proposals #9133](https://github.com/godotengine/godot-proposals/issues/9133)
- Hydrogenaudio forum: user Klymins reports QOA "awful" on one school-bell/"Melodi 6" sample and not transparent in an ABX; another poster claims PSNR "between 40 and 50 and above dB" and calls QOA "practically a sort of ADPCM" — [Hydrogenaudio thread](https://hydrogenaudio.org/index.php/topic,123838.75.html). Anecdotal; the 40-50 dB PSNR is an unsourced claim and conflicts with my [SIM] 15-34 dB for noise-like signals (though it may hold for tonal or music material, where [SIM] shows 58-70 dB for a sine).
- ffmpeg decodes QOA from version 7.0 — [Hydrogenaudio wiki](https://wiki.hydrogenaudio.org/index.php?title=QOA)

### Inferences
- [CALC] IMA ADPCM is 4 bits/sample (telephony ADPCM 8-bit -> 4-bit per [Wikipedia: ADPCM](https://en.wikipedia.org/wiki/Adaptive_differential_pulse-code_modulation)); 4 bits is 16 levels, roughly 6 dB more than 3 bits (about 20.2 dB Lloyd-Max for 4-bit Gaussian [RECALL]) vs 14.6 dB. So IMA spends 25 percent more bits per sample but has a higher noise-limited SNR on noise; QOA's advantage over IMA reported by users likely comes from its higher-order LMS (4 taps vs a 1-tap-equivalent in IMA) and finer scale-factor adaptation on music, not from the quantizer. This is inference; I found no head-to-head SNR measurement.
- 8-bit alternatives: [CALC] 8-bit linear PCM gives about 6.02 x 8 = 48 dB for a full-scale signal but only 48 - (full scale - rms) for a lower-level one; unlike QOA, noise is absolute (flat -48 dBFS), so at RMS -27 dBFS it gives about 21 dB SNR, comparable to QOA pink (20 dB) and better than QOA white (15 dB) at 8 bits instead of 3.2. Hence QOA is 2.5x smaller for similar noise-like quality; 4-bit PCM would give just 24 dB below peak.

### Gaps
- No objective cross-codec benchmark (SNR, PEAQ, ABX) was found, either from the author or from independent work. The "Quality comparison for 150 different audio samples" page linked from qoaformat.org was not fetched.

## 5. Audibility: added hiss on broadband noise and masking

### Takeaway
At 3 bits per sample QOA adds noise about 15 dB below a white-like signal (about 20 dB for pink). The author calls it audible white noise on headphones at high volume. When the signal is itself broadband noise, the added error is spectrally similar to the signal and is largely indistinguishable from it, but no source quantifies the threshold.

### Cited Findings
- Author: noise is white, audible with headphones at volume, "way less jarring" than transform-codec pre-echo and metallic artifacts — [phoboslab 2023/02](https://phoboslab.org/log/2023/02/qoa-time-domain-audio-compression)
- Godot proposal rates the noise as the main reason QOA loses to MP3/Vorbis — [godot-proposals #9133](https://github.com/godotengine/godot-proposals/issues/9133)
- A forum poster argues perceptual codecs hide low-PSNR errors through "frequency cut and masking" while QOA is a data-difference codec (opinion) — [Hydrogenaudio thread](https://hydrogenaudio.org/index.php/topic,123838.75.html)

### Inferences
- [CALC from SIM] For a rain-like sample at -15 dBFS peak (about -27 dBFS RMS): added noise about -42 dBFS RMS (white-like signal, 15 dB SNR) to about -47 dBFS (pink-like, 20 dB SNR). In amplitude terms the error is 10^(-15/20) = 18 percent (white) or 10 percent (pink) of the signal RMS. That is a signal-correlated 3 percent / 1 percent of signal power.
- Masking: broadband noise masks added noise of similar spectrum when it is below the signal by a margin; for a 15-20 dB margin it should be mostly masked and perceived as a small texture/grain change rather than a separate hiss. This is an inference from general psychoacoustics, not from a QOA-specific test; I found no source with a threshold. For colored noise (pink/brown, such as rain with HF roll-off or brown noise) the white quantization noise can rise above the signal at high frequencies and become audible as a hiss on top, so the user's pink/brown content is more exposed than its higher broadband SNR suggests. Listening test with the actual sample is needed.
- Raising the sample to 0 dBFS does not improve the SNR but increases risk of overload (section 2); raising the gain after decoding raises the hiss equally.

### Gaps
- No audibility threshold (noise-in-noise detection, JND) for QOA or for 3-bit residual noise was found. A controlled listening test with the actual rain samples (A/B/X vs the PCM original) is the only reliable way to settle it.
