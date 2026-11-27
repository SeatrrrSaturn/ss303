# ss303

A 303-style bass synthesizer for Windows: **VST3** plugin plus a **standalone** application,
built with JUCE 8 and packaged with an NSIS installer.

![ss303](docs/screenshot.png)

## Features

- Saw / square oscillator, 3-wave sub oscillator, octave switch
- 303 flavour resonant low-pass filter with env-mod, decay and accent
- Vibrato (speed / amount), germanium-style distortion with dry / wet
- 15-key pattern lane: click a key to arm the step, the LED above it lights up
- Sequencer with slide / accent / vibrato lanes, hold, SEQ / ARP / EXT switches
- Fully redrawn custom GUI (no stock widgets)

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
