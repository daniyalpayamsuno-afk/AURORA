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

## DSP engine (0.2)
Six modulated voices form a feedback delay network:
* **Voices:** delay lines read with 4-point cubic Hermite interpolation. Six drift trajectories (golden-ratio rates; Organic mixes an LFO with band-limited random motion). Modulation depth is limited by rate so pitch drift stays musical.
* **Diffusion:** two lossless Schroeder allpasses per voice.
* **Space:** a 6×6 Householder feedback matrix with per-line RT60 gains, in-loop damping, DC blocking and bounded saturation. Freeze turns it into a lossless loop.
* **Color:** each voice passes through its own TPT state-variable band (the "prism"), spreading the layers across the spectrum. Voices use equal-power panning.
* **Glow:** anti-aliased (ADAA) saturation plus a high-band exciter.
* **Output stage:** width with mono-compatible low end, low/high cut, ducking, a wet safety limiter and an equal-power dry/wet mix.
* **Behaviour:** all parameters are smoothed, so changes are click-free. Output is sample-rate independent, with no latency, about 2 % CPU (one core, 48 kHz).

New parameters: Space, Duck, Low Cut, High Cut, in the section under the Glow collar.

## Presets
There are 50 factory presets in 10 categories: Signature, Chorus & Ensemble, Stereo & Width, Ambient & Pads, Shimmer & Glow, Vocals, Guitars & Keys, Drums & Rhythmic, Textures & Drones and Subtle & Mix. Choose them from the categorised menu or step through them with the ‹ › arrows. Hosts see them as programs named "Category / Name". The presets are defined in Source/Presets.h.

## Verification
* **Engine tests:** stereo movement, frozen sustain, finite output and bypass at 44.1–192 kHz; drift continuity; extreme settings; silence in → silence out; Space controls the decay; a 20 s Freeze is stable; width 0 gives mono; a single layer stays centred; all 50 presets run cleanly.
* **Editor capture test:** checks that every preset applies its values and survives a state round trip.
* **CI:** validates both formats with pluginval (strictness 10) and auval.
* **Listening tests:** `aurora_render in.wav out.wav [start length] [key=value ...]` renders audio offline.
