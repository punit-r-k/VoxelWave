# T05 | Source tools, probes and reusable scenes

## Agent prompt
Make the sandbox useful as a reproducible experiment. Read PHYSICS P4/P5 and CONTRACTS A2/A4. Depends T03,T04; headless portion can proceed if GUI blocked. Target C3 complete.

## Requirements
- [ ] Implement Gaussian time pulse and sine source, evaluating shared host increments with the exact n+1 convention. Reject duplicates, boundary/solid positions, invalid frequencies, nonfinite amplitude/phase/time, nonpositive sigma; warn about poor wavelength resolution. Reuse increment storage. GUI source placement and controls for frequency/amplitude/phase, paused edits reset field. Keep source count <=16.
- [ ] Probes read field after rotation; sample bounded GUI history once per batch with time label, headless mode every step when requested. Draw trace plot with labeled axes and normalized amplitude. CSV export with `step,time_s,probe_id,field`; escape labels or restrict allowed identifiers. No absolute dB/SPL claims. No whole-grid readback per step in GPU benchmark.
- [ ] Create built-in deterministic scenes accessible by name without dependencies: open pulse; full reflecting wall; single slit; double slit; multiroom house; L-shaped underground tunnel. Use 64x64 block geometry, k=8 by default. Example wall at block x=31, gap y=30..33 for single slit; double gaps y=23..25 and 38..40; choose source to left, probes to right. House: external walls and internal partition with doorway, source in left room and probes in both; tunnel: corridor with corner and no overlapping source/probe. Use original artwork. Draw actual results, not fabricated wave rings.
- [ ] Scene save/load JSON when nlohmann/json available. Keep CPU-only baseline working via built-ins; if no JSON dependency available, document blocked optional JSON path and preserve schema. Create valid example JSON matching built-ins. Validate version, fields, dimension and memory bounds, malformed input, invalid geometry before replacing active scene. Save canonical order and use temporary file then rename if practical. GUI save/load can use simple fixed file names or path input, no native dialog required. Do not overwrite files without explicit save action.
- [ ] Add CLI `--scene`, `--scene-file` where available, `--output`, `--sample-every`; help describes supported features. Implement exact time output. Keep UI source/probe controls concise.

## Tests
- [ ] P01 sine values at t=0, quarter-period, half-period match expected; Gaussian peak at centerTime equals amplitude.
- [ ] P02 source injected once at n+1, correct position, disabled source does nothing; CPU repeat/reset deterministic.
- [ ] P03 reject invalid source/probe geometry and frequencies >= Nyquist.
- [ ] P04 probe samples correspond to current field, exact time within roundoff, expected CSV header/rows; bounded history.
- [ ] P05 all built-in scenes compile, mask valid, sources/probes free, 100 steps finite; full barrier has no transmission when initialized on one side.
- [ ] P06 JSON roundtrip preserves scene; malformed/missing version, unknown material and invalid coordinates rejected without damaging current state (if JSON enabled).
- [ ] P07 manual GUI: build two rooms, place source/probe, run, move opening while paused, reset, observe changed trace; screenshot/video actual application.

## Exit C3
Provide actual house and slit demonstration evidence, saved scene or built-in command, probe CSV, CPU regression. Note that JSON is optional for the baseline; interactive GUI and built-in scenes are required for full C3. Update STATUS.
