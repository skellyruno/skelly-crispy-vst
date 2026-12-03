# Cinematic visual freeze — DSP handoff

Continue from this complete local source package, not the older GitHub main (`64bfd782bb3e32d51c96f248afd37eeb74dc7064`). This is a development milestone, not a release.

## Visual pipeline
The same native anatomical geometry, offline 3D fluid density and depth integration author a 96-frame RGBA animation atlas (256 × 288 each). The editor interpolates premultiplied pixels; phase speed, particle movement and lighting still respond to the output meter. Baked volume playback is not live fluid simulation. Source-side bake: build CrispyCapture, then run `CrispyCapture <output-directory> --bake-spirit` with a valid JUCE GUI environment. Copy `spirit_loop.png` into Assets/Spirit and rebuild. The five original Blender Cycles planet sprites were rerendered using tools/render_celestial_planets.py. No runtime Blender dependency. Keep the full body, legs, studio green, planetary controls, preset header, footer and all approved layout sizes intact during DSP work.

## Verification
Native Linux VST3 and 6 actual editor captures passed. 96-frame loop seam test passed; full-cycle 12 sampled skeletal poses retain lower limbs. Paint p50 3.44 ms / p95 9.05 ms / max 55.24 ms; prior volumetric p95 23.78 ms. Shared decoded RGBA atlas is approximately 27 MiB; per-editor interpolation buffer is approximately 0.28 MiB, excluding other graphics. Cold editor opening and multi-editor memory scaling are not measured. Both DSP tests passed, state recall retained 12 IDs with zero normalized error, output and input f32 A/B files exactly match Volumetric. Final offline serial eight-instance profiles at 48/192 kHz had zero missed deadlines; intermediate 192 kHz run had one miss. This does not establish host real-time stability. Shared SkellCore and Quick4 warnings remain; Windows build and FL Studio tests are unverified.

## DSP and release priorities
1. Establish independent listening and objective A/B baselines for vocals, bass, drums and full mixes; retain dry and 0% null tests and zero reported latency.
2. Audit Analog/Digital harmonic balance, aliasing, compressor behavior and multiband low-end/transient preservation, using level-matched comparisons; preserve approved preset behavior and all parameter IDs.
3. Profile sustained callbacks, automation, multiple instances, 44.1–192 kHz, small/large blocks and editor open/close. Diagnose deadline spikes rather than relying on one clean run.
4. Import the exact verified source and binary assets onto current main after checking the head; preserve repository-specific AGENTS, workflows and shared SkellCore files. No unverified partial sync.
5. Windows VST3 CI, real FL Studio loading/playback/state/close testing, final release audit and packaging.
