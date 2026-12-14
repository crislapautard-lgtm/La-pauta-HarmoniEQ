# La Pauta HarmoniEQ

A standalone, lightweight JUCE 8 audio effect plugin for Windows VST3.

## Initial feature set
- Six parametric EQ bands.
- Per-band mode: Off, Harmonic, Exciter, or Saturation.
- Per-band Frequency, Gain, Q, Amount, and Mix controls.
- Resizable custom interface with a modern dark look, turquoise highlights, and warm yellow accents.
- Real-time DSP designed for modest Windows PCs.

## Build (Windows)
Requirements: CMake 3.22+, Visual Studio 2022 with the Desktop development with C++ workload, and internet access for the first JUCE download.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target LaPautaHarmoniEQ_VST3
```

The VST3 bundle is produced under `build/LaPautaHarmoniEQ_artefacts/Release/VST3/`.

## CPU-conscious approach
Six lightweight IIR filters and simple waveshaping; no neural models, GPU processing, convolution, or always-running analysis. Oversampling is intentionally omitted in this first low-CPU version.

## Status
Initial project scaffold. A successful CI build and validation in a VST3 host are still required before release.
