# ss303

A 303-style bass synthesizer for Windows: **VST3** plugin plus a **standalone** application,
built with JUCE 8 and packaged with an NSIS installer.

![ss303](docs/screenshot.png)

## Features

- Saw / square oscillator, 3-wave sub oscillator, octave switch (0 / +1)
- 4-pole diode ladder solved as a real MNA circuit: exponential junctions at a
  standing bias current, trapezoidal capacitor companions, cached Jacobian LU
  with Newton only while a junction conducts
- Resonance / env-mod / decay / accent taken from the ladder bias and the
  inverting feedback stage, distortion with dry / wet
- 13-step sequencer over C1..C2: every step carries its own pitch, accent and
  slide; tempo, hold, SEQ / ACC / SLIDE switches
- LFO with rate and depth, routed to pitch, cutoff or volume
- Fully drawn custom GUI, no stock widgets, no bitmap face

## Install

Download `ss303-Setup-1.0.0.exe` from [Releases](../../releases) and run it.

- VST3 goes to `C:\Program Files\Common Files\VST3\ss303.vst3`
- Standalone goes to `C:\Program Files\ss303\ss303.exe`

## Build from source

Requirements: Visual Studio 2022 (MSVC x64), CMake 3.22+, Ninja, JUCE 8.

```cmd
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Artifacts:

- `build/ss303_artefacts/Release/VST3/ss303.vst3`
- `build/ss303_artefacts/Release/Standalone/ss303.exe`

Installer (NSIS 3.x):

```cmd
installer\build_setup.cmd
```

## Layout

```
Source/            processor, editor, look & feel, custom components
installer/         NSIS script and build command
tools/             pixel-measurement helpers used while matching the reference UI
```

## License

MIT - Seater Saturn

