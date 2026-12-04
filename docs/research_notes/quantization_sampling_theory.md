# Quantization, dither, sampling and resampling theory for a quiet rain recording (22.05 kHz, 16-bit, mono, 2x firmware upsample to 44.1 kHz)

Conventions: dBFS = relative to a full-scale peak of 1.0 (a full-scale sine is -3.01 dBFS RMS). 16-bit step Δ = 2/65536 = 3.052e-5. "Inference" = my own arithmetic or reasoning from cited facts; the derivations are shown. All numbers in the "Numerical example" blocks were computed by me (Python/hand), not quoted from a source.

## 1. Quantization theory: noise floor, effective bits, level before quantization, dither

### Takeaway
A 16-bit uniform quantizer adds roughly white noise of power Δ²/12, i.e. -101.1 dBFS RMS. That floor is fixed in absolute terms, so every dB of level you give up before quantization is a dB of SNR lost. Rain peaking at -15.6 dBFS (RMS about -38) has about 63 dB SNR against that floor, versus about 79 dB if peak-normalized first. Because rain is already a noise-like signal hundreds of LSB in size, the quantization error is already decorrelated from it, so dither is not needed for rain itself (inference, matches the literature's condition for the model).

### Cited Findings
- Rounding error power for step Δ is approximately Δ²/12 ("quantization noise power"). — [Wikipedia, Quantization (signal processing)](https://en.wikipedia.org/wiki/Quantization_(signal_processing))
- SQNR for a full-scale sine is approximately 1.761 + 6.02·Q dB; the 1.761 offset comes from the signal being a full-scale sine rather than a triangle or sawtooth; the model assumes uniformly distributed noise. — [Wikipedia, Quantization](https://en.wikipedia.org/wiki/Quantization_(signal_processing))
- The additive-noise model holds for high-amplitude, wide-spectrum signals. At low amplitudes the error becomes dependent on the input (distortion); for periodic/simple/low-level signals it is not uniformly distributed and can correlate with the signal. Remedy: dither. — [Wikipedia, Quantization](https://en.wikipedia.org/wiki/Quantization_(signal_processing))
- Primary source for dither theory: Lipshitz, Wannamaker, Vanderkooy, "Quantization and Dither: A Theoretical Survey", J. AES 40(5), 355-375, May 1992. It starts from the classical model (error as additive signal-independent noise) and moves to statistical models of dithered quantization, using first- and second-order statistics, and assesses various dither signals. — [AES E-Library 5575](https://www.aes.org/e-lib/browse.cfm?elib=5575); full text scan at [Rochester course copy](https://hajim.rochester.edu/ece/sites/zduan/teaching/ece472/reading/Lipshitz_1992.pdf) (image-only PDF, I could not extract text; see Gaps)
- RPDF = uniform distribution; TPDF = sum of two independent RPDF sources; for further processing TPDF dither should have an amplitude of two quantization steps; TPDF minimizes noise modulation (audible level changes of the residual noise behind quiet passages). — [Wikipedia, Dither](https://en.wikipedia.org/wiki/Dither)
- Secondary attribution: TPDF is the lowest-power dither that removes noise modulation and quantization distortion (credited to the Lipshitz et al. work). — as relayed by [web search summary of Wikipedia Dither](https://en.wikipedia.org/wiki/Dither); I did not verify against the 1992 paper text.
- Dither should be added before any quantization or re-quantization; for final bit-depth reduction it is typically one of the last steps. — [Wikipedia, Dither](https://en.wikipedia.org/wiki/Dither)
- With sufficient bit depth, analog preamp noise is itself enough to dither a recording. — [Wikipedia, Dither](https://en.wikipedia.org/wiki/Dither)
- Noise shaping filters the quantization error spectrum to move energy to where hearing is less sensitive; cited sources: Vanderkooy & Lipshitz, "Dither in Digital Audio", JAES 1987; Lipshitz, Vanderkooy, Wannamaker, "Minimally Audible Noise Shaping", JAES 1991. — [Wikipedia, Dither](https://en.wikipedia.org/wiki/Dither)
- Xiph (Monty Montgomery): proper dither renders quantization noise independent of the input; 16-bit's 96 dB figure is the broadband definition and with shaped dither effective range reaches about 120 dB; "a 16-bit noise floor is already below what we can hear"; quietest perceptible sound about -8 dB SPL; 20 dB SPL is quoted for an empty studio; quantization noise can become noticeable when multiplied through many processing steps. — [Xiph, 24/192 Music Downloads](https://people.xiph.org/~xiphmont/demo/neil-young.html)
- SoX: dither default is TPDF; `-r` selects RPDF; `-s` noise shaping only for certain sample rates; the dither effect should not be followed by any effect that changes the audio. — [SoX manual (linux.die.net mirror)](https://linux.die.net/man/1/sox)
- FFmpeg swresample `dither_method` default is 0 (none); choices: rectangular, triangular, triangular_hp, lipshitz, shibata, low_shibata, high_shibata, f_weighted, modified_e_weighted, improved_e_weighted. — [FFmpeg Resampler docs](https://ffmpeg.org/ffmpeg-resampler.html)

### Numerical example (this case; inference/derivation)
1. Noise power. Δ = 3.052e-5, Δ²/12 = 7.76e-11, RMS = 8.81e-6 = **-101.1 dBFS** (white, spread 0 to fs/2).
2. Sine SQNR derivation. Peak A = 2^(N-1)Δ, power A²/2 = 2^(2N)Δ²/8. Divide by Δ²/12: 1.5·2^(2N) = 6.02N + 1.76 dB. N=16: 98.09 dB (= 101.1 minus 3.01).
3. Rain, peak -15.6 dBFS. Peak = 10^(-15.6/20) = 0.166 = about 5440 codes of 32768. Unused headroom = 15.6/6.02 = 2.59 bits, so the peaks use about 13.4 bits.
4. Rain, RMS -38 dBFS. σ = 0.01259 FS = about 412 LSB. SNR for a noise-like signal = 12σ²/Δ² = 20log10(412) + 10.8 = 52.3 + 10.8 = **63.1 dB** (= 101.1 - 38.0). Crest factor peak/RMS = 38 - 15.6 = 22.4 dB.
5. Effective bits by the sine convention: (63.1 - 1.76)/6.02 = **10.2 bits** (equivalently a sine at -35 dBFS peak loses 5.8 bits).
6. If peak-normalized to 0 dBFS in floating point and then quantized: RMS becomes -22.4 dBFS, SNR 78.7 dB, 13.1 effective bits. Gain of +15.6 dB gives exactly +15.6 dB SNR (2.59 bits). Normalizing to say -1 dBFS peak gives 14.6 dB.
7. TPDF dither adds two independent uniform sources of Δ²/12 each: total 3·Δ²/12 = Δ²/4, **-96.3 dBFS** (+4.77 dB). RPDF (1 LSB wide) gives 2·Δ²/12 = -98.1 dBFS (+3.01 dB) but leaves noise-power modulation (per Lipshitz et al., via secondary description above).
8. Audibility after playback gain. Gain G applied to the decoded 16-bit data scales signal and floor equally, so SNR stays 63.1 dB; what changes is the absolute SPL of the floor. Example (assumed, not measured): rain at 60 dB SPL RMS means a floor at about -3 dB SPL broadband, spread over about 24 critical bands, i.e. far below the Xiph "quietest perceptible" figure and masked by rain itself. The floor becomes a concern only in (a) silence/fade-outs/gaps in the file, (b) very high analog gain with a quiet file, or (c) when the program material is much quieter than assumed. Quantization noise at a constant -63 dB relative to rain has a spectrum close to white while rain is likely tilted, so the high-frequency part of the floor sits relatively closer to the rain's own HF level (inference; rain's spectrum was not measured).

### Is dither pointless for rain? (inference)
- The additive-noise model's validity condition (high amplitude, wide spectrum) is met: σ is about 412 LSB and the spectrum is broadband, so error is already effectively uncorrelated with the signal. Dither would add +4.77 dB noise (TPDF) with no distortion to remove.
- Exceptions where dither still matters: fade-in/out, digital silence or very quiet gaps (a few LSB), because the error then correlates with the signal; also repeated requantization chains. For a looped rain bed, the loop is not at risk from this.
- Noise shaping is a real option only if the floor itself is audible: it moves energy toward high frequencies at the cost of larger total power. For a roughly-63 dB-SNR rain it is not warranted (inference).

### Gaps
- Could not extract text from the Lipshitz 1992 PDF (scanned images). Δ²/4 TPDF power, "first and second moments independent of signal for TPDF" and the RPDF noise modulation statements are therefore from secondary sources and standard theory, not quoted from the paper.
- No source found for the spectral tilt of rain, so SNR in the top octave cannot be quantified.
- QOA codec noise level (QOA's own SNR, fixed bit rate, scale-factor behaviour) not researched here; if the codec noise is signal-proportional, pre-gain matters little for codec noise and only for the 16-bit decode rounding (inference, unverified).

## 2. Order of operations: gain, resample, encode; float vs 16-bit intermediates; firmware gain

### Takeaway
Do all level changes and resampling in floating point (or at least >16-bit) and quantize once, at the end, to the final representation the decoder will see. Gain applied after decoding in 16-bit multiplies the already-quantized values, so no resolution is recovered. Applying it before encoding (in float) is the only place that actually gains SNR.

### Cited Findings
- Each requantization adds an independent Δ²/12 error; dither belongs before each quantization and, for final reduction to 16 bit, near the last step. — [Wikipedia, Dither](https://en.wikipedia.org/wiki/Dither)
- Xiph: the 16-bit floor may be undetectable but becomes noticeable when multiplied through many processing steps. — [Xiph](https://people.xiph.org/~xiphmont/demo/neil-young.html)
- soxr default `precision` 20 bits, which "with suitable dithering, is appropriate for a destination bit-depth of 16"; 28 bits = SoX "Very High Quality". — [FFmpeg Resampler docs](https://ffmpeg.org/ffmpeg-resampler.html)
- SoX recommends the output level via `norm -3` as max in most cases ("In most cases, norm -3 should be the maximum level used at the output file"); gain: positive amplifies, "beware of Clipping". — [SoX manual mirror](https://linux.die.net/man/1/sox)
- FFmpeg lists swr as the default resampler and soxr as an optional engine; the filter options are engine-specific (swr: filter_size, phase_shift, linear_interp, exact_rational, filter_type, kaiser_beta; soxr: precision, cheby). — [FFmpeg Resampler docs](https://ffmpeg.org/ffmpeg-resampler.html)

### Inferences (derived)
- Why gain before quantization wins: noise power is fixed in absolute terms at -101.1 dBFS, signal scales. Normalize in float, resample in float, convert once to the final integer format (or the codec input) with a proper last-stage dither decision.
- Gain after decode, integer multiply by 6 (+15.6 dB): output codes spaced by 6Δ, noise grows by the same 15.6 dB, SNR remains 63.1 dB. Identical to what you would have gotten playing the quiet file at a high analog volume. Only the output word length (for example a 24-bit I2S path) could hide the effect, and only if the multiplication is done at higher precision and the earlier rounding is not already baked in (it is: the decoder's 16-bit output already contains the error). Non-integer firmware gain adds a second rounding error (Δ²/12 at the output step), which sums as power.
- Pre-encode gain also helps a lossy codec only to the degree its noise is absolute rather than relative; not verified for QOA (see Gaps in section 1).
- 16-bit intermediate files between "resample" and "gain" lose more: the sequence 16-bit quantize at -15.6 dBFS then gain +15.6 dB leaves 63.1 dB SNR; float intermediate gives 78.7 dB. Intermediate 16-bit files should be avoided.
- Conversion defaults: FFmpeg's `dither_method` default 0 means no dither on float to s16 conversion unless requested; whether dither is wanted for rain: see section 1 (not needed at 412 LSB RMS).

### Gaps
- FFmpeg docs fetched here do not state the internal sample format of swr (float vs s16) or whether `-af volume`/`loudnorm` operate in float; not verified.
- No source found describing the specific firmware or I2S word length in this project.

## 3. Sampling, resampling, anti-aliasing/imaging, bandwidth at 22.05 kHz, and the 2x linear-interpolation upsampler

### Takeaway
22.05 kHz sampling has Nyquist 11.025 kHz; real resamplers keep roughly 10 to 10.7 kHz flat. A 2x linear-interpolation upsampler is a 3-tap triangular filter with -1.13 dB at 5 kHz, -4.84 dB at 10 kHz, -6.02 dB at 11.025 kHz, and images at 11 to 22 kHz that are only 17 dB below at the 5 kHz image and 2.6 dB below at the 10 kHz image. A 4-point cubic/Lagrange midpoint interpolator keeps the passband much flatter (0.36 dB down at 5 kHz) and cuts mid-band images roughly 10 dB more, but the images near 11 to 14 kHz remain strong.

### Cited Findings
- Shannon: x(t) is uniquely reconstructible from samples; ideal reconstruction is a sum of shifted sinc functions; between samples the result can show "overshoot or ringing". — [J. O. Smith, Digital Audio Resampling, Theory of Ideal Bandlimited Interpolation](https://ccrma.stanford.edu/~jos/resample/Theory_Ideal_Bandlimited_Interpolation.html)
- When reducing sampling rate, the lowpass cutoff must be placed below half the new lower rate; the scale factor keeps unity passband gain. — [J. O. Smith, same page](https://ccrma.stanford.edu/~jos/resample/Theory_Ideal_Bandlimited_Interpolation.html)
- Xiph: signals with content over Nyquist must be lowpassed before sampling; resampling does not irreparably damage a signal; if done without obvious error the result is audibly indistinguishable; naive resampling can and often will clip occasionally. — [Xiph](https://people.xiph.org/~xiphmont/demo/neil-young.html)
- Linear interpolation convolves with a triangular pulse; frequency response H_l(f) = Ts²·sinc²(f·Ts); the spectrum is "rolled off near half the sampling rate", nowhere flat in the passband; sidelobes contain attenuated copies (images) of the original band; "Spectral imaging distortion is suppressed by only 26 dB" in Smith's L=10 example (first sidelobe level). — [J. O. Smith, Physical Audio Signal Processing, Linear Interpolation Frequency Response](https://ccrma.stanford.edu/~jos/pasp/Linear_Interpolation_Frequency_Response.html)
- Smith: the same qualitative remarks apply for all upsampling factors L≥2. — [J. O. Smith, Linear Interpolation Resampling (search summary)](https://ccrma.stanford.edu/%7Ejos/pasp/Linear_Interpolation_Resampling.html)
- Smith's resampling document includes "Linear Interpolation Error Bound" and "Relation of Interpolation Error to Quantization Error" sections (titles only; contents not read). — [J. O. Smith, Digital Audio Resampling](https://ccrma.stanford.edu/~jos/resample/resample.html)

### Numerical example: 2x linear vs 2x cubic (computed; inference)
Zero-stuff to 44.1 kHz then filter. Linear kernel [0.5, 1, 0.5] gives H(f) = (1 + cos ω)/2 = cos²(πf/44100), ω = 2πf/44100. Cubic/Hermite/4-point-Lagrange at the midpoint (Catmull-Rom/Hermite at t=0.5 gives the same weights, -1/16, 9/16, 9/16, -1/16): H(ω) = [1 + (9/8)cos ω - (1/8)cos 3ω]/2. Image of input frequency f appears at 22050 - f.

| Input f | Linear gain at f | Linear image at 22050-f | Linear image rel. to signal | Cubic gain at f | Cubic image level | Cubic image rel. to signal |
|---|---|---|---|---|---|---|
| 1 kHz | -0.04 dB | -45.9 dB | -45.9 dB | 0.00 dB | -82.3 dB | -82 dB |
| 5 kHz | -1.13 dB | -18.3 dB | -17.2 dB | -0.36 dB | -27.8 dB | -27.4 dB |
| 8 kHz | -2.99 dB | -10.7 dB | -7.7 dB | -1.99 dB | -13.8 dB | -11.8 dB |
| 10 kHz | -4.84 dB | -7.4 dB | -2.6 dB | -4.32 dB | -8.1 dB | -3.8 dB |
| 11.025 kHz | -6.02 dB | -6.02 dB | 0 dB | -6.02 dB | -6.02 dB | 0 dB |

Image-to-signal ratio for linear is tan²(πf/44100) (hand check: 5 kHz gives -17.1 dB, 10 kHz gives -2.6 dB).

Flat (white) spectrum 0 to 11.025 kHz, average power: linear in-band -1.59 dB, image band -12.46 dB (image power about 10.9 dB below in-band). Cubic: in-band -1.07 dB, image band -14.1 dB (about 13.0 dB below). For rain the actual spectrum tilts down with frequency (assumed; not measured), so the image power would be lower than the white-noise bound, and high-frequency content in the recording is further limited by the downsampling filter (about 10 kHz).

### Inferences
- 22.05 kHz keeps Nyquist 11.025 kHz. The practical flat bandwidth is the resampler's passband: soxr default 0.913 × 11.025 = 10.07 kHz (header), SoX default 95% (-3 dB) = 10.47 kHz, FFmpeg swr cutoff 0.97 (6 dB point) = 10.69 kHz.
- Aliasing audibility when downsampling to 22.05 kHz: content above Nyquist folds around 11.025 kHz, so leakage in the transition band lands at about 10 to 11 kHz, not in the low mids; with 100+ dB stopband (soxr HQ) it is inaudible; with swr filter_size 32 the stopband depth is not documented in the fetched pages.
- Firmware linear interpolation is about -1.1 dB at 5 kHz and -4.8 dB at 10 kHz: audible as dulling (high shelf) but the rain is noise so the main effect is a gentler top end. The images (11 to 22 kHz) are strongest at 11 to 14 kHz, where the ear is less sensitive and where smart speakers/transducers roll off; at 18 to 22 kHz images are below -25 dB. Whether they are audible depends on the speaker; the image of a 10 kHz component is almost as large as the component itself.
- Pre-compensation: since rain is spectrally continuous, boost at the encode/resample stage (e.g. +1.1 dB at 5 kHz, +4.8 dB at 10 kHz, small FIR) can cancel the droop without changing the images; not tested.
- Cubic is worth it when cheap (4 MACs per output pair, or exactly 2 per interpolated sample, using weights -1/16, 9/16 shifted by 3 bit shifts and adds): it removes about 0.8 dB at 5 kHz and 10 dB more image at 5 kHz. It does not fix the 10 to 11 kHz images (only 1.2 dB better at 10 kHz). A short windowed-sinc FIR (e.g. 8 to 16 taps, half-band) would be needed to push images below about -40 dB across 11 to 22 kHz; I did not compute a specific design.
- Because cubic weights contain negative lobes, the output can overshoot the input peak (see section 4); linear cannot.

### Gaps
- Did not retrieve J. O. Smith's resampling pages on filter length vs transition band vs stopband tradeoff (only titles) or on cubic/Lagrange interpolation frequency responses; the cubic row is my own computation.
- Did not find a source for rain spectra or typical speaker response above 10 kHz.

## 4. Intersample peaks and headroom

### Takeaway
With peak at -15.6 dBFS, any plausible resampler overshoot or upsampler overshoot fits with more than 12 dB spare. Overshoot is a concern only after normalizing close to 0 dBFS; allow roughly 1 dB or more (SoX suggests -3 dB for normalized output).

### Cited Findings
- Sinc reconstruction can overshoot or ring between samples. — [J. O. Smith, Digital Audio Resampling](https://ccrma.stanford.edu/~jos/resample/Theory_Ideal_Bandlimited_Interpolation.html)
- Naive resampling can and often will clip occasionally. — [Xiph](https://people.xiph.org/~xiphmont/demo/neil-young.html)
- SoX: `norm -3` should be the maximum level used at the output file in most cases; gain: beware of clipping. — [SoX manual mirror](https://linux.die.net/man/1/sox)

### Inferences
- Linear interpolation is a convex combination of neighbouring samples with non-negative weights, so it cannot exceed the input peak (documented property of the triangular kernel; the no-overshoot conclusion is my derivation).
- Cubic midpoint weights (-1/16, 9/16, 9/16, -1/16) have sum of absolute values 1.25, so worst-case overshoot is +1.94 dB above the sample peak (20log10(1.25)); a typical noise signal gets far less.
- For the resampler (downsample to 22.05 kHz), a lowpass FIR has sum of absolute taps above 1 (ringing), so the peak can rise by a fraction of a dB to a few dB depending on content; this is reason to leave a margin below 0 dBFS when normalizing. Rain's -15.6 dBFS peak leaves 15.6 dB.
- Practical target when normalizing in float: peak around -1 to -3 dBFS (SoX's suggestion), which still captures 12.6 to 14.6 dB of the possible 15.6 dB SNR gain.

### Gaps
- EBU Tech 3341 / ITU-R BS.1770 true-peak definitions (4x oversampling) fetched but the PDF was unreadable; not cited here.
- No numeric worst-case overshoot figure found for the sinc/FIR resamplers in the documents fetched.

## 5. Resampler quality facts from official docs (FFmpeg swresample, libsoxr, SoX)

### Takeaway
All three are good enough that the bottleneck is not the resampler: with soxr HQ (precision 20, passband to about 10 kHz) or SoX default (95% bandwidth) the passband is flat to 10 to 10.5 kHz with high stopband attenuation. FFmpeg's default swr is documented with filter_size 32 and cutoff 0.97, but no stopband figure appears in the fetched docs.

### Cited Findings
- swr: `filter_size` default 32; `phase_shift` default 10 (range 0-30); `linear_interp` default enabled; `cutoff` is "6dB point (swr) / 0dB point (soxr) ratio", default 0.97 with swr and 0.91 with soxr; `resampler` default swr. — [FFmpeg Resampler docs](https://ffmpeg.org/ffmpeg-resampler.html)
- soxr option `precision`: bits to which the resampled signal is calculated; default 20, "with suitable dithering, appropriate for a destination bit-depth of 16"; 28 = SoX "Very High Quality". — [FFmpeg Resampler docs](https://ffmpeg.org/ffmpeg-resampler.html)
- libsoxr header: recipes SOXR_QQ ("Quick" cubic interpolation), LQ/MQ (16-bit, larger/medium rolloff), HQ = SOXR_20_BITQ, VHQ = SOXR_28_BITQ; SOXR_ROLLOFF_SMALL <= 0.01 dB, SOXR_ROLLOFF_MEDIUM <= 0.35 dB; quality_spec `passband_end` ("0dB pt. bandwidth to preserve; nyquist=1") typical 0.913, `stopband_begin` ("Aliasing/imaging control; > passband_end") typical 1, `precision` typical 20; SOXR_VR = variable-rate. — [soxr.h](https://raw.githubusercontent.com/chirlu/soxr/master/src/soxr.h)
- soxr README: "fast and very high quality results for any constant (rational or irrational) resampling ratio"; phase response, preserved bandwidth, aliasing and rejection level are configurable; latency about 1000 output samples (about 20 ms) in its example. — [soxr README](https://github.com/chirlu/soxr/blob/master/README)
- SoX `rate`: default quality is "high" (when no option is given); the "quick" algorithm uses cubic interpolation, all others band-limited; default bandwidth 95% (based on the 3 dB point), `-s` steep filter 99%, `-b` allows 74 to 99.7%; `-a` allows aliasing above the passband. — [SoX manual mirror](https://linux.die.net/man/1/sox)
- SoX quality table (-q -l -m -h -v) did not survive extraction. — [SoX manual mirror](https://linux.die.net/man/1/sox)

### Numerical readout (inference)
Target rate 22.05 kHz (Nyquist 11.025 kHz):
- soxr default passband_end 0.913 -> flat to about 10.07 kHz, stopband from 11.025 kHz.
- SoX `rate` default 95% -> -3 dB at 10.47 kHz; `-s` 99% -> 10.91 kHz.
- swr default cutoff 0.97 -> 6 dB point at 10.69 kHz; mapping to a flat-passband width is not documented. FFmpeg cutoff semantics differ between engines (6 dB vs 0 dB point), so "0.91" and "0.97" are not comparable.
- The soxr quick/cubic mode is the same class of interpolator as the firmware cubic option in section 3.

### Gaps
- FFmpeg docs give no stopband attenuation or passband ripple figure for swr or soxr; soxr docs fetched give no dB stopband numbers (the official soxr design notes/docs were not located). Therefore "stopband attenuation of HQ" is not quantified here.
- SoX docs quality-level table (bandwidth/rejection per -q level) not retrieved.
- SoX documentation URL sox.sourceforge.net/sox.html returned 404; the linux.die.net mirror was used (a mirror of the man page, secondary).
