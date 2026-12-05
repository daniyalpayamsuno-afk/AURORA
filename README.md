# AURORA / Prism
D.A PRODUCTION stereo modulation and diffusion effect. The default Prism preset uses six layers, organic modulation, 0.32 Hz drift and 55% mix.

## Build
Push or run Build AURORA manually (Actions → Build AURORA → Run workflow). The workflow compiles the Windows x64 VST3 and the macOS universal (arm64 + x86_64) AU, runs the engine tests, exports native editor captures at three sizes, and validates the plug-ins with pluginval (strictness 10) on both platforms and with `auval -strict` on macOS. Failures are reported as annotations on the run summary.

Downloads appear on the run page as `Aurora-Prism-Windows-x64-VST3.zip` and `Aurora-Prism-macOS-Universal-AU.zip`. Running the workflow manually with **Publish** ticked also attaches both files to a GitHub pre-release.

Installation:
* Windows: unzip and copy `AURORA.vst3` to `C:\Program Files\Common Files\VST3`. The MSVC runtime is linked statically, so no Visual C++ redistributable is needed.
* macOS: unzip and copy `AURORA.component` to `~/Library/Audio/Plug-Ins/Components`. The component is ad-hoc signed, not notarized, so remove the download quarantine once: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/AURORA.component`, then rescan plug-ins in the host (Logic: Plug-in Manager → Reset & Rescan).

Local DSP-only check on any platform: `cmake -S . -B build -DAURORA_DSP_ONLY=ON && cmake --build build && ctest --test-dir build`.

## Design and sound
The supplied image is design/approved-target.webp. The final segment of design/approved-sound.wav is the listening target. The native editor uses re-created artwork. Assets holds the 2× raster components. The assets directory in lowercase in the design package is relocated here to design/masters so extraction works on case-insensitive systems. Continuous readouts and the scope are drawn directly in JUCE. The scope combines live pan history and smoothed layer energy. The design board is illustrative. Font rendering, menu chrome and glass reflections can differ from the approved image.

## Verification
The standalone C++ engine passes stereo movement, frozen sustain, finite output and bypass tests at 44.1, 48, 96 and 192 kHz, a drift continuity test (75 s at the maximum rate, including Motion Shape changes) and an extreme-settings test. CI compiles both formats and validates them with pluginval and auval. Listening parity and visual parity remain to be judged by ear and eye in a DAW.

## Changes in 0.1.1
* Drift oscillators no longer click when their phase accumulator wraps (audible every ~1 minute at high drift rates); Motion Shape changes are smoothed.
* Fixed a rare out-of-bounds delay-line read caused by float rounding at high sample rates.
* Meter smoothing is now sample-rate independent; denormals are flushed in the feedback paths.
* Constant 4 s tail (the 1-hour tail reported while frozen made offline bounces render for an hour).
* Unused output channels are cleared; empty buffers are handled; layer/shape values are rounded rather than truncated.
* Preset changes from the editor are recorded as gestures and reported to the host; host program changes are no longer recorded as automation.
* Motion Shape menu follows host automation (parameter attachment) instead of polling.
* The editor repaints only the scope at 30 Hz instead of the full scaled surface; scope motion is reduced on silence.
* Windows build links the MSVC runtime statically.
