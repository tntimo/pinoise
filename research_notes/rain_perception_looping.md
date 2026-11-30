# Rain perception, codec/bandwidth degradations, and seamless looping of stochastic ambience (sleep/masking noise device)

Method note: sources were reached via web search plus direct reads of two PDFs (McDermott & Simoncelli 2011 full text; Fink et al. DAFx-16). Several publisher pages (PMC, PubMed, HAL) blocked automated fetch, so some claims rest on search-result summaries and are marked "(secondary)". Items I could not source are in Gaps.

## 1. Physical/statistical structure of rain sound and what makes a texture realistic (McDermott & Simoncelli)

### Takeaway
Rain is a sparse superposition of many independent impulsive events. Listeners recognise it from time-averaged subband statistics: per-band envelope marginals (variance/skew/kurtosis = sparsity), cross-band envelope correlations, and modulation power. A lossy codec that smears envelope sparsity or decorrelates/correlates bands would hurt realism, but the studies do not test codecs directly.

### Cited Findings
- Raindrop sound has two mechanisms: impact noise and, for some drop sizes, a bubble formed beneath the surface. Their importance depends on drop size. — [NASA Earth Observatory, "How do raindrops make sound underwater"](https://earthobservatory.nasa.gov/features/Rain/rain_2.php)
- Medwin, Nystuen et al. (JASA 1992) classify drops by diameter: minuscule <=0.8 mm (very weak impact noise); small 0.8-1.1 mm (broadband impact plus a much stronger "type I" damped microbubble near 15 kHz); mid-size 1.1-2.2 mm (impact only); large >=2.2 mm (impact plus dominant "type II" primary bubble at 2-10 kHz depending on drop diameter, plus weaker secondary bubbles). — [Nystuen, "The Anatomy of Underwater Rain Noise" (abstract of Medwin et al. work)](https://staff.washington.edu/jan4/JANystuenWebsite/Publications/j_pubs/mnjso92.html)
- Small drops (0.8-1.2 mm) generate a bubble on essentially every splash and produce the "drizzle" peak at 13-25 kHz underwater; bubble frequency is inversely proportional to bubble radius (Minnaert). The 13-25 kHz peak vanishes at wind >8-10 m/s. — [NASA Earth Observatory](https://earthobservatory.nasa.gov/features/Rain/rain_2.php) and [Nystuen, Listening to Raindrops](https://staff.washington.edu/jan4/JANystuenWebsite/AirSeaExchangeProject/LISTEN.html) (secondary summary)
- Calculated heavy-rain spectrum built from single-drop spectra and drop-size distribution matches ocean measurements. — [Nystuen / Medwin et al. 1992 abstract](https://staff.washington.edu/jan4/JANystuenWebsite/Publications/j_pubs/mnjso92.html)
- McDermott & Simoncelli (Neuron 71:926-940, 2011): sound textures (rain, fire, insects) are temporally homogeneous superpositions of many similar events and are recognised via time-averaged statistics of an auditory-model decomposition. — [Paper PDF, McDermott lab](https://mcdermottlab.mit.edu/papers/McDermott_Simoncelli_2011_sound_texture_synthesis.pdf)
- Model: 30 cochlear bandpass filters, ERB-spaced, 52-8844 Hz; envelopes compressed with power 0.3; 20 modulation filters; statistics measured at 400 Hz envelope rate; sounds resampled to 20 kHz, 7 s excerpts analysed. Authors note higher envelope rates (high-frequency modulations >200 Hz) did not noticeably improve synthesis. — same PDF (Experimental Procedures)
- Statistics: per-band envelope mean, variance, skew, kurtosis (marginals = sparsity); modulation band power; cross-band envelope correlations (C1) and modulation-band phase correlations (C2). — same PDF
- Cochlear marginals alone (spectral power + sparsity) generally failed to produce compelling textures, except water-like sounds (sparse independent bandpass events); adding cross-band correlations gave natural, identifiable textures. — same PDF (abstract, Exp. 1)
- Omitting any single statistic class lowered realism; omitting cochlear marginals degraded realism for a large fraction of sounds. Forcing sparsity to pink-noise values (non-sparse) while keeping other statistics made listeners prefer the correct-marginals version more strongly (t(9)=8.1, p<0.0001). Skew and kurtosis add beyond variance alone (t(8)=4.1, p=0.003). — same PDF (Exp. 2)
- Synthesis quality declined with biologically implausible filter banks (Exp. 3). Failures: pitched sounds, rhythm, reverberation. Rain textures in the set rated realistic ("Heavy rain on hard surface" mean 6.57, "Rain" 6.53, "Jungle rain" 6.40 on a 1-7 scale). — same PDF
- Stimulus level used was 70 dB SPL over headphones; 15 s syntheses from 7 s originals were identified as well as shorter ones. — same PDF
- McDermott, Schemitsch & Simoncelli (Nat. Neurosci. 16:493-498, 2013): discrimination of different textures improves with excerpt duration, while discrimination of different excerpts of the same texture gets worse with duration. Interpreted as the auditory system summarising by statistics that converge for long excerpts, so detailed temporal structure is lost for long texture. — [Nat. Neurosci. via search summary](https://www.cns.nyu.edu/pub/lcv/mcdermott12.pdf) (secondary; exact durations not retrieved)

### Inferences
- Underwater data (Nystuen/Medwin) is documented; airborne rain on a window/roof is NOT the same: bubbles occur in surface water films/puddles, but the dominant source is impact on solids. The 13-25 kHz bubble peak should not be assumed for airborne recordings (my inference; not sourced).
- The texture model's analysis band stops near 8.8 kHz (filters 52-8844 Hz, 20 kHz sampling), so that study itself says nothing about the 10 kHz+ band.
- A low-rate lossy codec could damage (a) sparsity/kurtosis, because quantisation noise fills the gaps between impulses and raises low-level envelope (pre-echo/noise smearing at frame boundaries), (b) cross-band correlation, because per-band quantisation or noise substitution creates independent noise per band, and (c) modulation power at fast rates. Per McDermott & Simoncelli, (a) matters most for realism. This is inference; no source tests codec distortion of these statistics.
- Because rain is inherently noise-like with near-statistical homogeneity, listeners judge the statistics, not the exact waveform, so waveform error (low SNR) is acceptable as long as statistics are preserved.

### Gaps
- Typical airborne heavy-rain spectrum slope on window/roof with dB numbers and impulse density (events/s): not found in a citable primary source.
- Minnaert constant: search claimed f = 3.26/R (R in m, Hz) but the retrieved source described a 14 kHz peak from a "230 µm diameter" bubble, which does not agree with R = 0.23 mm; unresolved, do not rely on it.
- Direct studies of how codecs alter envelope kurtosis/cross-band correlation of textures: not found.

## 2. Audibility of band-limiting to about 10-11 kHz

### Takeaway
Adult thresholds above 9 kHz rise steeply with age (about 50 dB HL by age 51+ at 9 kHz in one study), and at low listening levels equal-loudness contours push 10 kHz content nearer threshold, so removing content above 10-11 kHz is likely inaudible to many adults and marginal for young listeners on a small speaker. Precise numbers could not be retrieved.

### Cited Findings
- ISO 7029:2017 gives expected median thresholds for ages 18-80 at 125 Hz-8 kHz and, informatively, 9-12.5 kHz for ages 22-80. — [ISO 7029 scope preview](https://webstore.ansi.org/preview-pages/ISO/preview_ISO+7029-2017.pdf)
- In adults 21-70 with normal standard audiograms, threshold at 9 kHz rose significantly from the 31-40 group and reached about 50 dB HL from age 51; at 10, 11.5 and 12.5 kHz all age groups differed significantly except 31-40 vs 41-50. — [Wang et al. 2021, PMC8394048 (search summary)](https://pmc.ncbi.nlm.nih.gov/articles/PMC8394048)
- Extended high-frequency (9-16 kHz) response ability decreases gradually with age and frequency in adults 18-64. — [PMC9244329](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC9244329/)
- A 2026 reference dataset of EHF audiometry for 717 participants aged 18-88 exists. — [Dorey et al., JSLHR](https://pubs.asha.org/doi/10.1044/2026_JSLHR-26-00256)

### Inferences
- At the target use (low level, small speaker/trimmer volume, e.g. 30-50 dB(A)), equal-loudness contours (ISO 226:2003, values not retrieved) are shallow above 10 kHz and near the absolute threshold, so a rain signal's 10-20 kHz content would be at or below threshold for most adults over 40. Treat as likely, not documented.
- Small speakers typically roll off above 8-12 kHz and are poor at 10 kHz+ (general engineering knowledge, not sourced here). Band-limiting to 10-11 kHz is therefore probably inaudible in the target use; the likely perceptual loss is a slight reduction in "air/sizzle" for young listeners on a wide-band speaker.
- If the user wants confirmation: an A/B listening test with 10.5 kHz lowpass vs full band on the actual hardware at the real playback level is the definitive check.

### Gaps
- Exact median thresholds (dB HL) at 10 and 12.5 kHz by age: in ISO 7029 Annex/Wang Table 1, not retrieved.
- ISO 226:2003 contour values at 10-16 kHz for 20-40 phon: not retrieved.
- No source found on measured response of small consumer speakers; no direct study on audibility of 10 kHz lowpass on rain.

## 3. Audibility of codec noise (granular/warbly artefacts, noise-to-mask ratio)

### Takeaway
No primary source retrieved. Conceptually, noise-like content is the most forgiving case for waveform-matching error, but low-rate predictive coders can produce level-dependent granular noise and modulation artefacts that matter during quiet passages between rain impulses.

### Cited Findings
- Per McDermott & Simoncelli, perceptual realism of textures depends on envelope sparsity and cross-band correlation, not on waveform match (see section 1). — [Paper PDF](https://mcdermottlab.mit.edu/papers/McDermott_Simoncelli_2011_sound_texture_synthesis.pdf)
- Replacing the sparse envelope marginals with those of pink noise measurably reduced realism (see section 1), showing that filling the gaps between events is audible. — same PDF

### Inferences
- Noise-to-mask ratio reasoning: codec noise at or below the masking threshold of the rain signal itself (in each critical band) is inaudible. Rain is broadband at high level relative to quantisation noise in the same band, so steady quantisation noise is masked. The risk is in temporal gaps (low-level segments) and in bands where the signal is weak (above 8 kHz), where quantisation noise at a fixed step could exceed the local signal. Not sourced.
- Granular/warbly artefacts of 3-bit predictive (ADPCM-like) coders arise when step-size adaptation tracks the envelope: noise power varies with the signal, producing amplitude-modulated noise. In a noise-like signal, a modulated noise adds to a noise masker, so it is mostly perceived as a slight change in roughness, not as a distinct tone. Inference only.
- Recommended check: measure the codec's SNR per band across the 300 Hz-10 kHz range and look for modulation (>20 Hz) added to the noise floor; listen on headphones at the quietest passages, not at average level.

### Gaps
- No primary source found for audibility of 3-bit predictive coder artefacts, noise substitution (PNS) in AAC/Opus, or NMR values for noise signals. Not covered because searches were spent on other questions; ITU-R BS.1387 (PEAQ) / Zwicker & Fastl / Moore chapters on masking would be the places to look.

## 4. Looping stochastic ambience: crossfades, repetition detection, mitigation

### Takeaway
Crossfade law depends on the correlation of the two overlapping segments: uncorrelated (different noise segments) needs equal power; correlated (identical audio) needs equal gain. Listeners learn and detect repeating noise within a few repetitions even at sub-second period, so a loop of a rain recording should be as long as possible, or layered/randomised.

### Cited Findings
- Cross-faded power depends on correlation r: E[x_mix^2] = sigma^2 (w^2 + 2 w w_i r + w_i^2). — [Fink, Holters, Zölzer, DAFx-16 (2016), eqs. 1-11](https://www.hsu-hh.de/ant/wp-content/uploads/sites/699/2017/10/Fink-Holters-Zölzer-2016-Signal-matched-power-complementary-cross-fading-and-dry-wet-mixing.pdf)
- Rule of thumb: uncorrelated signals use the equal-power crossfade (-3 dB at centre); correlated signals use linear crossfade (-6 dB at centre). The authors note the rules are practical, not exact, and derive curves that preserve power exactly given the measured correlation. — same paper
- Typical crossfade times: 10-30 ms for blending takes; several seconds for songs. — same paper
- Audacity's Crossfade Tracks defaults to constant gain; its docs say constant-power shapes suit unrelated material. — [Audacity manual](https://www.audacityteam.org/manual/effects/fading/crossfade-tracks) (secondary)
- Agus, Thorpe & Pressnitzer (Neuron 66:610-618, 2010): listeners detect repetitions embedded in noises up to 4 s long; performance for repeated (reference) noises became abruptly near-perfect after a few exposures, listeners were unaware of the repeats, and memories persisted for several weeks. — [HAL record](https://hal.archives-ouvertes.fr/hal-00488683) and [QUB record](https://pure.qub.ac.uk/en/publications/rapid-formation-of-robust-auditory-memories-insights-from-noise/) (secondary summaries; exact durations/percent correct not retrieved)
- McDermott et al.: different excerpts of the same texture become harder to discriminate as excerpt duration grows (statistics converge). — [Nat. Neurosci. 2013 via summary](https://www.cns.nyu.edu/pub/lcv/mcdermott12.pdf)

### Inferences
- Midpoint gain g (two equal gains) satisfies g^2(2+2r)=1 from Fink eq. 11: r=0 gives g=0.707 (-3 dB), r=1 gives g=0.5 (-6 dB). Derived arithmetic.
- Mismatch effects (derived from the same formula): equal-power applied to fully correlated material sums to amplitude 2 x 0.707 = 1.414, a +3 dB bump at the centre; equal-gain applied to uncorrelated material gives power 0.25+0.25=0.5, a -3 dB dip. Partial correlation gives intermediate error, so the correct law is chosen by r.
- For a loop made by crossfading the end of a rain recording into its start, the two segments are different stretches of a noise-like signal, so r is about 0 and equal power is the right law. A linear fade is right only when the overlapped audio is literally the same samples (e.g. overlap-add of the same region). Zero-crossing alignment is irrelevant for broadband noise crossfades of >10 ms; it matters only for very short edits.
- Crossfade length: for noise, 50-500 ms hides the seam statistically, but a long crossfade creates a region with a different statistic: the sum of two sparse impulse trains with weights below 1 is less sparse (lower kurtosis) than either; so a short-ish fade (tens to a couple of hundred ms) minimises a "smoothed" patch, while the level must stay constant. Inference tied to the sparsity findings; not tested in any source.
- Repetition: Agus et al. imply a loop period of a few seconds would be learned and noticed by attentive listeners; for sleep listening, longer loops (tens of seconds to minutes) and layering two loops with coprime-ish lengths (period of combined texture = LCM) are practical mitigations. Randomised segment ordering with equal-power crossfades removes strict periodicity. Inference.

### Gaps
- Exact Agus et al. numbers (shortest noise duration at which repetition was detectable, performance rates): not retrieved; the paper (PMC5121232) was blocked.
- No source found for crossfade length vs content in AES literature, or for Audiokinetic/FMOD looping guidance.
- No data on whether repetition at sleep-appropriate low level and unattended listening is noticed as in attended lab tasks.

## 5. Masking/sleep noise practice: spectra and levels

### Takeaway
Guidance supports quiet levels (bedroom <30 dB(A) for undisturbed sleep per WHO; infant nursery <=50 dBA hourly), and infant sleep machines measured at maximum volume far exceed that. Evidence that continuous noise improves sleep is rated very low.

### Cited Findings
- WHO Community Noise Guidelines (1999) recommend <30 dB(A) in bedrooms at night for good sleep quality. — [WHO Europe noise fact sheet](https://www.who.int/Europe/News-Room/Fact-Sheets/Item/Noise)
- WHO Night Noise Guidelines for Europe (2009): outdoor annual average Lnight of 40 dB as target; 55 dB interim. This is outdoor, not a bedroom playback level. — [WHO Europe publication](https://www.who.int/europe/publications/i/item/9789289041737)
- Hugh et al., Pediatrics 2014 ("Infant sleep machines and hazardous sound pressure levels"): 14 machines tested at maximum volume; mean maximum 79 dBA at 30 cm, 71 at 100 cm, 63 at 200 cm (one source says 300 cm); three exceeded 85 dBA; nearly all exceeded 50 dBA, the nursery/NICU hourly limit used as benchmark; authors advise lowest volume, distance from crib, limited use. The study measured output only, not hearing damage. — [PubMed 24590753 via search summary](https://pubmed.ncbi.nlm.nih.gov/24590753/); conflicting distance reporting noted above
- Riedy et al. 2021 (Sleep Med Rev) systematic review of continuous noise: highly variable results, evidence for improved sleep very low by GRADE. — [PubMed 34964434](https://pubmed.ncbi.nlm.nih.gov/34964434)
- Capezuti et al. 2022 (J Clin Sleep Med): 19 studies with positive findings (6 white, 9 pink, 4 multi-audio); no strong evidence; no adverse effects reported for short-term use. — [PMC9163611](https://pmc.ncbi.nlm.nih.gov/articles/PMC9163611) (secondary)

### Inferences
- Spectral slopes by definition: white 0 dB/oct (flat per Hz), pink -3 dB/oct, brown -6 dB/oct. Standard definitions; not sourced here. Rain on a hard surface is broadband and roughly pink-to-white in A-weighted perception (inference).
- Use case at 30-50 dB(A) is within the range cited by WHO/Hugh guidance, giving a design target: a maximum level of ~50 dB(A) at the sleeper's ear position, with the typical level lower.
- 8-12 dB-level tolerances of a small speaker trimmer do not change the conclusion; set hard max output below 50 dBA at 1 m.

### Gaps
- No primary study found on required masking level vs intrusive noise (SNR of masker to noise) for sleep.
- EPA "Levels document" (55 dB Ldn outdoor, 45 dB indoor) not retrieved.
- Brown vs pink vs white comparative sleep trials: only the Capezuti summary count; no effect sizes.
