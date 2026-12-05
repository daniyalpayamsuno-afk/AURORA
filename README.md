# AURORA / Prism
D.A PRODUCTION stereo modulation and diffusion effect. The default Prism preset uses six layers, organic modulation, 0.32 Hz drift and 55% mix.

## Build
Extract the archive into a GitHub repository. Keep CMakeLists.txt and .github/workflows/build.yml at repository root. Push or run Build AURORA manually. The workflow compiles Windows x64 VST3 and macOS universal AU, runs the engine test, and exports native editor captures at three sizes. The macOS workflow validates the AU with auval. It uses ad-hoc signing. Install successful build artifacts by extracting the inner archive and retaining the bundle structure.

## Design and sound
The supplied image is design/approved-target.webp. The final segment of design/approved-sound.wav is the listening target. The native editor uses re-created artwork. Assets holds the 2× raster components. The assets directory in lowercase in the design package is relocated here to design/masters so extraction works on case-insensitive systems. Continuous readouts and the scope are drawn directly in JUCE. The scope combines live pan history and smoothed layer energy. The design board is illustrative. Font rendering, menu chrome and glass reflections can differ from the approved image.

## Verification
The standalone C++ engine passed stereo movement, frozen sustain, finite output and bypass tests at 44.1, 48, 96 and 192 kHz. Native CI compilation, DAW validation, listening parity and visual parity remain pending.
