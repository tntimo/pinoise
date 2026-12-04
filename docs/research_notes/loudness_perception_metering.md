# Loudness perception and metering for a noise bed + rain loop + rare thunder stingers

Scope: how to level-match a steady brown-noise bed, a steady rain loop and rare thunder stingers. Primary standards were read as text (EBU R 128 / Tech 3341 / 3342 / 3343 of 2023, ITU-R BS.1770-5, ISO 226:2003). "Computed" means I ran the numbers myself from the primary-source coefficients (scripts in the session scratchpad, not in the repo). Audiokinetic pages returned HTTP 403, so Wwise material is secondary (search snippets) and flagged. No FMOD documentation was found.

## 1. Psychoacoustics: loudness vs level, equal-loudness contours, low-level noise

### Takeaway
Loudness grows as a compressive power law (about 10 dB per doubling above ~40 phon, for 1 kHz tones). Equal-loudness contours are steep at low frequency and flatten as level rises. So turning the volume down removes bass faster than treble, and quiet rain is dominated by 2-5 kHz content. Level-matching by one number at one volume setting will not hold across volume settings.

### Cited Findings
- Sone: 1 sone = loudness of a 1 kHz tone at 40 dB SPL (40 phon). Above 40 phon, N = 2^((L_N-40)/10), i.e. every +10 phon (+10 dB at 1 kHz) is almost exactly a doubling. Stevens power law exponent about 0.3 on intensity. Formulas hold for single sines or narrowband signals; broadband signals need critical-band models, and corrections are needed near threshold. — [Wikipedia: Sone](https://en.wikipedia.org/wiki/Sone) (secondary; cites Stevens 1936 Psychol. Rev. 43:405; Fastl & Zwicker, Psychoacoustics, 3rd ed., p. 207; Moore, Cochlear Hearing Loss)
- Loudness level (phon) is defined as the SPL of a frontal 1 kHz sine judged as loud as the sound. — [ISO 226:2003 sample, 3.3](https://cdn.standards.iteh.ai/samples/34222/d93363dbdafa470aab734f04d091065b/ISO-226-2003.pdf)
- ISO 226:2003 equation (1) is valid 20-90 phon (20 Hz-4 kHz) and 20-80 phon (5-12.5 kHz); below 20 phon it is only informative. Subjects 18-25 years, pure tones, frontal free field. — same ISO 226 sample, section 4 and 3.6
- ISO 226:2003 has been replaced by ISO 226:2023; the pure-tone contours are essentially unchanged except a 0.4 dB change at 20 Hz at low levels (ISO 389-7 revision). — [search summary of ISO 226:2023 preview](https://webstore.ansi.org/preview-pages/ISO/preview_ISO+226-2023.pdf) (secondary)
- ISO 226 Table 1 parameters (alpha_f, L_U, T_f) at 63 Hz = 0.409, -13.0, 37.5; 125 Hz = 0.349, -6.2, 22.1; 250 Hz = 0.301, -2.0, 11.4; 500 Hz = 0.267, 0.0, 4.4; 1 kHz = 0.250, 0.0, 2.4; 2 kHz = 0.243, -1.0, -1.3; 4 kHz = 0.242, 1.2, -5.4; 20 Hz = 0.532, -31.6, 78.5. — [ISO 226:2003 sample, Table 1](https://cdn.standards.iteh.ai/samples/34222/d93363dbdafa470aab734f04d091065b/ISO-226-2003.pdf)
- Computed from Table 1 with the standard's equation (1) (I applied the equation from the standard's published form; I verified it returns 40.0 dB SPL at 1 kHz / 40 phon). SPL needed for equal loudness:

  | phon | 63 Hz | 125 Hz | 250 Hz | 500 Hz | 1 kHz | 2 kHz | 4 kHz |
  |---|---|---|---|---|---|---|---|
  | 20 | 58.6 | 43.9 | 32.0 | 23.4 | 20.0 | 18.2 | 15.1 |
  | 40 | 73.1 | 60.6 | 50.4 | 43.1 | 40.0 | 39.2 | 36.6 |
  | 60 | 85.9 | 75.6 | 67.5 | 62.1 | 60.0 | 60.0 | 57.6 |
  | 80 | 98.4 | 90.1 | 84.3 | 80.9 | 80.0 | 80.6 | 78.3 |

  So 63 Hz needs +38.6 dB over 1 kHz at 20 phon, +33.1 at 40, +25.9 at 60, +18.4 at 80. Dropping playback from 80 to 40 phon costs 63 Hz about 14.7 dB of relative loudness against 1 kHz.
- Ear is most sensitive around 2-4 kHz (T_f is lowest, -5.4 dB at 4 kHz); the 63 Hz threshold is about 35 dB above 1 kHz. — ISO 226 Table 1
- Critical bands: ERB(f) = 24.7 (4.37 f + 1) Hz, f in kHz (Glasberg & Moore 1990, Hearing Res. 47:103), valid 100 Hz-10 kHz at moderate level. Computed: about 35.5 Hz at 100 Hz, 133 Hz at 1 kHz, 457 Hz at 4 kHz. — [Wikipedia: ERB](https://en.wikipedia.org/wiki/Equivalent_rectangular_bandwidth) (secondary, cites original)
- Temporal integration: studies of tone pulses report a time constant of about 200 ms near threshold, falling to about 100 ms well above it; reviews put critical integration constants at 100-200 ms; many loudness models assume 50-150 ms. For very short pulses, a level difference of about 3 dB per halving of duration is expected from energy summation. — [core.ac.uk 13720064, loudness of tone pulses](https://core.ac.uk/download/13720064.pdf); [core.ac.uk 13742834](https://core.ac.uk/download/13742834.pdf); [AAU thesis review](https://vbn.aau.dk/files/549500262/BP_PhDThesis.pdf) (secondary summaries of the literature, from search results; I did not read these in full)
- Standard tests compare 5 ms and 200 ms tones; the long-short level difference varies non-monotonically with level and is largest at moderate levels. — [PMC3138798](https://pmc.ncbi.nlm.nih.gov/articles/PMC3138798), [core.ac.uk 13742834](https://core.ac.uk/download/13742834.pdf)

### Inferences
- Brown noise (-6 dB/oct) has most energy below 200 Hz, which sits on the steep part of the contours. At low volume it falls toward or below the 20-40 phon contours, so its audible part shrinks to the mid-range tail; it will "disappear" before rain does. Rain (energy mostly 1-10 kHz, per general knowledge, not sourced here) stays on the flat part. Expect balance to shift toward rain as volume drops and toward the noise bed as volume rises (assuming the small speaker can reproduce the LF at all; the speaker's own LF roll-off adds to this).
- Level-matching is therefore specific to a playback level. Pick a reference listening level (the level actually used in bed, VOLUME_LEVEL) and match there, then check once at the lowest used volume.
- Thunder is dominated by LF. Playing it at low volume loses the rumble more than the crack, so perceived thunder "weight" is volume dependent too.
- The 10 dB-per-doubling rule applies only to tones/narrowband above 40 phon. For a broadband mix with band-wise differing slopes it is a rough guide (+10 dB = about 2x loudness), not exact.
- Masking of one source by another: noise masks within a critical band (ERB above). A brown-noise bed occupies low bands where it can mask thunder rumble, and barely masks rain (few overlapping bands above 1 kHz). A dense rain loop masks the thunder crack's HF part. This follows from the band widths above plus standard masking theory; I did not fetch Zwicker & Fastl or Moore text, so it is inference.

### Gaps
- No primary text from Zwicker & Fastl or Moore was fetched; spectral/partial masking figures (e.g. masking slopes, "10 dB per decade of duration below ~100 ms") are not sourced and should not be quoted.
- ISO 226 equation (1) was not parsed from the sample text (garbled); the equal-loudness table above is computed from the standard's known form and checked only at 1 kHz. The 31.5 Hz row was omitted because its Table 1 alpha is garbled in the extract.
- No source measuring brown noise vs rain perceived loudness at low playback level.

## 2. ITU-R BS.1770 K-weighting, gating, EBU R128 family

### Takeaway
LUFS = -0.691 + 10 log10 of K-weighted mean square, with two stages of filtering (shelf about +4 dB above 2 kHz, high-pass about -13 dB at 20 Hz, -1.1 dB at 100 Hz). Gates are -70 LUFS absolute and -10 LU relative (400 ms blocks, 75% overlap) for integrated loudness only. The rain (-38.3 LUFS) is far above the absolute gate; thunder (-42.5 LUFS, LRA 25 LU) is subject to the relative gate, which discards its quiet parts.

### Cited Findings
- K-weighting is two cascaded biquads: stage 1 high-shelf "head" filter, stage 2 high-pass (RLB). 48 kHz coefficients, stage 1: b0 1.53512485958697, b1 -2.69169618940638, b2 1.19839281085285; a1 -1.69065929318241, a2 0.73248077421585. Stage 2: b0 1.0, b1 -2.0, b2 1.0; a1 -1.99004745483398, a2 0.99007225036621. Other sample rates need re-derived coefficients. — [ITU-R BS.1770-5, Tables 1-2](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf)
- Loudness: L_K = -0.691 + 10 log10(sum_i G_i z_i); z_i = mean square of the K-filtered channel. LFE not included. — same, Eq. (2), section on channels
- Gating: 400 ms blocks, 75% overlap. Absolute gate a = -70 LKFS. Relative gate r = (loudness of blocks above a) - 10. Gated loudness is the energy mean of blocks above both (Eqs. 3-7). Relative threshold is computed from the mean *power*, not from a mean in dB. — same
- EBU R128 (2023): programme loudness target -23.0 LUFS (+-0.5 LU, +-1.0 LU for live); max true peak -1 dBTP (+-0.3 dB measurement tolerance); relative gate changed from -8 to -10 LU in revision 2; measure the whole signal without emphasis on foreground elements; Loudness Range, Max Momentary and Max Short-term "may be used to characterise" the signal. — [EBU R 128-2023](https://tech.ebu.ch/docs/r/r128.pdf)
- Tech 3341 (EBU Mode): Momentary = sliding 0.4 s rectangular window, ungated; Short-term = sliding 3 s rectangular window, ungated, update at least 10 Hz; Integrated is gated. Max M and max S must be available. Calibration: 1 kHz stereo sine, peak -18 dBFS, reads -18.0 LUFS (in-phase, both channels); a -23 dBFS-peak sine reads -23 LUFS; level offsets map 1:1 (-33 dBFS gives -33 LUFS). — [EBU Tech 3341-2023](https://tech.ebu.ch/docs/tech/tech3341.pdf)
- Tech 3341 test 4 uses 10 s segments at -72 dBFS next to louder material and expects integrated to ignore them; the absolute gate removes content below -70 LUFS. Scales shown go down to -59 LUFS (EBU +18 scale). — same, Table 1 and 2.7
- LRA (Tech 3342): input is 3 s short-term loudness at at least 10 Hz; absolute gate -70 LUFS; relative gate -20 LU below the absolute-gated level; LRA = 95th minus 10th percentile of what remains. Designed so that "a single unusually loud sound, such as a gunshot, cannot by itself be responsible for a large LRA", and so low-level atmospheres/background do not inflate the range. Not to be confused with crest factor or dynamic range. Misleadingly high for very short programmes or isolated utterances. — [EBU Tech 3342-2023](https://tech.ebu.ch/docs/tech/tech3342.pdf)
- Tech 3343: short-term (3 s) is useful for foreground levelling; momentary is more agile. Foreground sounds should be set a little below -23 LUFS because background adds to programme loudness. Programmes consisting only of background elements may be intentionally lower than -23 LUFS but must be flagged. LRA is not suitable for short-form content; use Max Short-term Loudness. Short-form (<60 s) limits: programme -23 LUFS, max true peak -1 dBTP, max short-term -18.0 LUFS (+5 LU), LRA not applicable. — [EBU Tech 3343-2023](https://tech.ebu.ch/docs/tech/tech3343.pdf), and [R 128 s1 as quoted there](https://tech.ebu.ch/docs/tech/tech3343.pdf)
- Computed K-weighting gain (stage 1 x stage 2, 48 kHz, from the coefficients above): 20 Hz -13.3 dB; 50 Hz -3.9; 63 Hz -2.7; 100 Hz -1.1; 125 Hz -0.7; 200 Hz -0.3; 500 Hz 0.0; 1 kHz +0.7; 2 kHz +3.1; 4 kHz +4.0; 8-10 kHz +4.0. (Reproduced with scipy freqz; please re-check if used as a spec.)
- Known K-weighting limits: in a listening test with octave-band pink noise, the 63 Hz band needed about 9.98 dB gain to match 1 kHz while BS.1770 predicted only 2.73 dB (error about 7.2 dB); 125 Hz: about 3.8 dB error; RMS error across the 8 octave bands 3.18 dB; BS.1770 over-estimates (reads too loud) low-frequency bands. The paper also notes measurement window size gives significant variance in loudness prediction. Authors propose alternative weighting (shelf gain 5 dB, high-pass at 130 Hz, plus a 500 Hz peak). Conclusion: algorithm is successful for broadband material but disagrees with listeners for narrow-band stimuli. — [Fenton & Lee, AES 143 (2017)](https://eprints.hud.ac.uk/33794/1/AES%20143_AlternativeFilters_FentonLee4_Final.pdf) (convention paper, not fully peer reviewed per its own notice)
- Design basis: K-weighting is a model of broadband programme loudness; it is "an estimation of subjective loudness", LFE excluded, shelf models head diffraction. — BS.1770-5 text (sections on pre-filter and Annex 1)

### Inferences
- Applying the absolute and relative gates to the project files (measured values given in the brief, not re-measured here):
  - Rain, -38.3 LUFS integrated: 31.7 dB above the -70 LUFS gate. The absolute gate does nothing. The relative gate sits 10 LU below the mean power, so only genuinely quieter passages (e.g. gaps) would drop out. For a steady loop almost nothing is gated and integrated is roughly equal to the plain energy mean.
  - Thunder, -42.5 LUFS integrated with LRA 25 LU: the abs gate still does nothing, but the relative gate removes blocks more than 10 LU below the gated mean, i.e. the decaying rumble and any leading silence. Integrated therefore describes the loud part ("foreground") and is higher than the whole-file mean power would be. The LRA of 25 LU is mostly the 3 s windows between the 10th and 95th percentile after a -20 LU gate; it says the file swings widely, but the number says nothing about the peak window.
  - Neither number says how loud the thunder is *when it plays* inside the mix. For that, Max Short-term (and Max Momentary) of the thunder file is the relevant figure.
- For -38 LUFS content the gates are not the problem; the K-weight's LF roll-off is. Brown noise (below) is the real out-of-scope case for K-weighting.
- Using EBU practice as a template: set bed/background sources lower than a foreground target, since background adds to total (Tech 3343). That matches the case for treating noise and rain as "bed" and thunder as foreground.

### Gaps
- BS.1770-5 text was read for coefficients, gating and true peak. I did not read any BS.1770 annex on performance with LF-heavy or non-programme signals beyond what is quoted; no source explicitly discusses brown noise or signals below -70 LUFS beyond the gate definition.
- No primary study of K-weighting with brown noise.

## 3. Peak vs RMS vs LUFS; crest factor of rain, brown noise, thunder

### Takeaway
Matching steady sources by true peak is a poor idea: peak depends on the rare largest sample (crest factor), which differs per source, while loudness depends on the band-weighted energy over 0.4-3 s. For continuous sources use a loudness-type measure (K-weighted LUFS, short-term or integrated) plus a listening check at the real playback level; keep peak only as a headroom check. For stingers use max short-term (3 s) or max momentary loudness for balance, and true peak for clip safety.

### Cited Findings
- Crest factor = peak/RMS, in dB the gap between peak and average; unprocessed drums can reach 16-18 dB. — [Wikipedia: Crest factor](https://en.wikipedia.org/wiki/Crest_factor), [Sweetwater/iZotope pages from search](https://www.izotope.com/en/learn/what-is-crest-factor) (secondary)
- R128 rationale: peak normalisation caused large loudness differences between programmes and is the main cause of viewer complaints; programme loudness should be used to normalise, true peak only to check the technical ceiling. — [EBU R 128-2023](https://tech.ebu.ch/docs/r/r128.pdf)
- EBU Tech 3342: LRA must not be confused with crest factor/dynamic range. — Tech 3342
- Computed (simulation, my own, 120 s of random noise normalised to -20 dBFS RMS, filtered with the BS.1770 K-weighting, 48 kHz): white noise crest 14.6 dB, K-weighted loudness -16.9 LUFS; pink noise crest 14.1 dB, -22.4 LUFS; ideal 1/f-amplitude (brown) noise crest 8.9 dB, -61.3 LUFS. Note the same RMS gives widely different LUFS: LUFS is 3 dB above RMS dBFS for white, 2.4 dB below for pink, and 41 dB below for ideal brown noise with all its energy extending to the lowest FFT bins (a real generator band-limited by a leaky integrator and a speaker would sit between these). Gaussian noise peaks near 4-5 sigma over a 2 min run (14-15 dB), consistent with the white/pink figures.
- No published crest factor for recorded rain was found. — search results showed none; see Gaps.

### Inferences
- Rain: dense sum of many small impacts approaches Gaussian noise, so a crest factor about 12-15 dB for a processed loop is plausible; real recordings with heavy drips or thunder-adjacent peaks can exceed that. This is inference from the Gaussian simulation, not a measurement of the file.
- Brown noise: smoother waveform with strong LF excursions; ideal crest is lower than white or pink in my simulation (8.9 dB), but real implementations (leaky integrator, clamped) differ. Matching rain to brown noise by true peak would set the brown noise's RMS about 5 dB higher than rain's relative to equal peaks, and since much of that energy is LF at low perceived loudness, the brown noise would end up either too quiet (if perceived) or sit dominating headroom. A shared peak target therefore gives balance that depends on crest factor (1 dB crest difference = 1 dB balance error) and is not related to what listeners perceive.
- Best predictor for the continuous bed: an energy-based measure with a low-frequency penalty that matches ear sensitivity. K-weighting (short-term or integrated) is better than peak, but it under-penalises LF (Fenton & Lee: error of about 7 dB at 63 Hz), so for brown noise it will read the bed too loud relative to how it is heard (the ear hears less of LF than K says, so you would under-level the noise bed if you chase equal LUFS). Use a modified weighting, e.g. A-weighting (approximates the 40 phon contour, per the Wikipedia equal-loudness article) or a loudness model (ISO 532-1 Zwicker) for noise-versus-rain balance, then confirm by ear. This recommendation is mine; ISO 532 was not fetched.
- Stingers: ear integrates over about 100-200 ms (Section 1), so a thunder crack of 50-100 ms is judged by energy over that window; momentary (400 ms) and short-term (3 s) windows are longer than the ear's integration, and 3 s will read lower than the perceived impact if the loud part is brief; for thunder with long rumble (seconds) the 3 s max short-term is reasonable. Use max short-term as primary, max momentary as secondary. EBU itself uses Max Short-term for short-form content (-18 LUFS cap, +5 LU over target) and has no stinger-specific rule.

### Gaps
- No measurement of crest factor for rain, thunder or brown noise from the actual project files (the rain and thunder samples were not analysed in this session; only the values in the brief were used).
- No source for the claim that A-weighting matches brown noise better than K-weighting; this is reasoned from the contour table and from the Fenton & Lee finding.
- No peer-reviewed rain crest factor found.

## 4. Headroom, true peak, summation

### Takeaway
True peak can exceed the highest sample by oversampling, so -1 dBTP leaves room for conversion. Uncorrelated sources add in power (+3 dB for two equal sources), correlated ones in amplitude (+6 dB). In a mix of three sources, budget headroom from summed power, plus a soft limiter on the mix for the rare thunder-over-rain case.

### Cited Findings
- True peak = peak of the oversampled signal. BS.1770 Annex 2 describes oversampling at 4x (192 kHz from 48 kHz) with a 48-tap FIR and gives true peak in dBTP; sample-peak meters can under-read the true waveform peak. R128 sets max -1 dBTP in production; permitted maximum may be lower for lossy distribution, see Tech 3344. Tolerance +-0.3 dB. — [BS.1770-5 Annex 2](https://www.itu.int/dms_pubrec/itu-r/rec/bs/R-REC-BS.1770-5-202311-I!!PDF-E.pdf), [EBU R 128](https://tech.ebu.ch/docs/r/r128.pdf)
- Tech 3341 true-peak test: a 12 kHz sine at fs/4 at -6 dBFS sample peak with a phase that places samples off the crest must read -6 dBTP (+0.2/-0.4); sines at 0 and +3 dB are included, showing inter-sample peaks above the highest sample. — [Tech 3341, Table 1 tests 15-23](https://tech.ebu.ch/docs/tech/tech3341.pdf)
- Tech 3343 recommends relaxing peak safety relative to loudness: -1 dBTP in production; generous headroom is a "welcome bonus" for e.g. crowd noise. — [Tech 3343](https://tech.ebu.ch/docs/tech/tech3343.pdf)
- Power summation for uncorrelated signals is standard acoustics: 10 log10(2) = +3.01 dB for two equal levels; fully correlated equal signals give +6.02 dB. (Arithmetic, no source needed; also follows from BS.1770 Eq. 2 which sums channel powers.)

### Inferences
- For a bed of noise plus rain (uncorrelated, similar level), the RMS rises by up to 3 dB over either alone; true peak does not simply add (Gaussian peaks rarely align), so the practical peak increase is less than the sum of peaks but more than +3 dB in the worst case. A thunder stinger on top adds its own peak on top of the bed's instantaneous value: size the soft-limiter knee for bed RMS + thunder peak, not for the bed alone.
- A worst-case peak budget: bed peak (RMS + crest) plus thunder peak, can approach arithmetic sum; a soft limiter (as in tuning.h LIMITER_KNEE) rounds this but adds distortion on the thunder transient; prefer to set thunder gain so the limiter engages rarely.
- Inter-sample overshoot matters mostly for HF-rich, near-full-scale material; at the low listening levels of a sleep device, headroom is not the limiting factor; a 16-bit DAC clip is. Inference.

### Gaps
- No primary source on soft-limiting algorithms or their loudness effect.
- Not verified how correlated the project's mixed sources are (rain loop is stereo or mono? not checked).

## 5. Game-audio practice (Wwise, FMOD), sleep/ambient apps

### Takeaway
Game audio uses LUFS integrated (K-weighted) targets for the *whole mix* per platform, with true-peak ceilings; asset-level balance is by role, set by ear against the measured mix. No ambience-specific LUFS target was found in an accessible source. No FMOD or sleep-app sources found.

### Cited Findings
- Audiokinetic mastering guidance (secondary, via search summary; the page itself returned HTTP 403): mobile/handheld target -18 LUFS integrated (+-2 LU), -1 dBTP max, LRA max 20; consoles: Sony -24 LUFS (+-2 LU), earlier -23 LUFS +-2 dB measured over at least 30 minutes of representative gameplay. — [Audiokinetic: Mastering a game with Wwise part 1](https://audiokinetic.com/en/mastering-a-game-with-wwise-part1) (not directly read)
- An Audiokinetic chapter (translated; summary only) lists RMS asset references for console games: ambience -16 dB, music -16 dB, SFX -16 dB, dialogue -12 dB (RMS, not LUFS). — [Audiokinetic chapter 3](https://audiokinetic.com/zh/loudness-processing-best-practice-chapter-3-scalable-loudness-processing-for-games) (not directly read; treat as unverified)
- Meta VR: -16 LUFS for standalone Quest apps, -18 LUFS for PCVR; adjust the mix until not exceeded. — [Meta developer docs](https://developers.meta.com/horizon/documentation/unity/audio-loudness-meter-overview/) (from search summary)
- Short-term loudness is the usual readout when mixing to a target; momentary is not used as a target. — search summaries ([Boris FX](https://borisfx.com/blog/lufs-explained-loudness-standards-for-streaming/)); consistent with Tech 3343 above.
- Tech 3343 gives the broadcast analogue of bed levels: background sounds add to programme loudness, so foreground elements are set cautiously low; background-only programmes may be below target but flagged.

### Inferences
- The same pattern applies here: choose the whole-mix reference level at the working volume, then set roles by ear (bed lowest, rain next, thunder as foreground on top). Loudness numbers are a cross-check against drift, not the primary decision.
- These targets are for entertainment at room playback levels, not for sleep sound devices; their absolute numbers (-16 to -24 LUFS) are not applicable at -38 LUFS bedtime listening.

### Gaps
- FMOD documentation: no relevant page found.
- Audiokinetic pages were not readable (HTTP 403); the figures above are second-hand.
- Consumer sleep/ambient app loudness practice: no source found.

## 6. Guidance: which metric for which source

Documented basis in sections 1-4; the choices below are my recommendation (inference).

| Source | Primary metric | Why | Check |
|---|---|---|---|
| Brown noise bed (steady) | A-weighted or loudness-model level (ISO 532-1) at the working volume; K-weighted LUFS only as a drift check | K-weighting under-penalises LF by about 7 dB at 63 Hz (Fenton & Lee) | Listen at working volume and at the lowest used volume |
| Rain loop (steady) | Integrated or long short-term LUFS (K-weighted), gating irrelevant at -38 LUFS | Broadband material is what BS.1770 models; steady so integrated equals short-term mean | Compare against bed by ear |
| Rare thunder | Max short-term LUFS (3 s), plus max momentary (0.4 s) for the crack; true peak for headroom | Matches ear integration of 100-200 ms and EBU short-form practice; integrated is distorted by the relative gate and long decay | Play on top of bed + rain at working volume |
| Mix ceiling | True peak (-1 dBTP), plus soft limiter | Headroom/clip check, not balance | |

- Do not match steady sources by true peak. Different crest factors translate 1:1 into balance errors, and peak is set by rare samples.
- Match bed and rain at one reference playback level; do not expect the balance to hold at other volumes because LF perceived loudness changes about 15 dB faster than 1 kHz over a 40 dB level range (computed, Section 1).
- Because the bed (brown noise) is not measured by ear-weighted standards well, compare the noise and rain by listening for equal prominence first, record the LUFS and A-weighted numbers for that match, and use those as the stored reference.
