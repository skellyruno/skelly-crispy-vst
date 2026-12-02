# Skell Crispy 1.2.0
Harmonic saturation and dynamics by Skell Audio. Adapted from the supplied Crisp VST code; the repository owner confirmed ownership and authorized publication on 2026-12-02.

## Sound
Focused saturation preserves the complementary low band. Multiband mode provides independent low/mid/high intensity with 200 Hz and 4 kHz crossovers. Mix at zero is exactly dry. Advanced settings include drive, threshold, ratio, knee, makeup and Analog/Digital character. All twelve parameter IDs, ranges, defaults and the CrispState tree remain intact. Plugin identity is SkAu/Crsy, audio.skell.crispy.

## Editor
SkellCore hardware-knob renderer (exact verified offline snapshot copied into Source/SkellCore), independent original procedural cosmic-skull artwork, metallic chassis, segmented output meter and real parameter attachments. The artwork does not embed reference image pixels. Original repository SkellCore and SkellWorld components and AGENTS.md remain unchanged.

## Build
CMake 3.22+, C++17, JUCE 8.0.15. Prefer the verified offline JUCE_PATH; configure with -DFETCHCONTENT_FULLY_DISCONNECTED=ON when it is supplied.
```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DJUCE_PATH=/path/to/JUCE -DFETCHCONTENT_FULLY_DISCONNECTED=ON
cmake --build build --config Release --target Crisp_VST3 CrispyDSPTests CrispyShapeTests --parallel 2
ctest --test-dir build -C Release --output-on-failure
```
Windows uses Visual Studio 2022 x64. VST3 output: build/Crisp_artefacts/Release/VST3/Skell Crispy.vst3.

## Validation
Local exact source build: Linux VST3 and five native SkellCore captures. Both native DSP tests, Quick4 audio render and preset/state checks passed. Eight-instance 48 kHz callback profile passed; the final 192 kHz profile recorded 4 deadline misses (an earlier run passed). Windows, independent plugin host and listening/FL Studio tests remain open. No release approval or production merge.

## Local renderer
Set SKELLCORE_PATH to the verified SkellCore offline snapshot and QUICK4_PATH to the verified Quick4 source. Build CrispyCapture and run under Xvfb with an output folder. Inspect the five real editor captures. Shared SkellCore template documentation is preserved in docs/QUICKSTART_TEMPLATE_README.md.
