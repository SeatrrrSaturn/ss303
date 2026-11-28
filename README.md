# ss303

**A 303-style bass synth whose filter is an actual circuit, not a biquad.**

Windows x64 · VST3 + Standalone · JUCE 8 · C++17 · MIT

[![Release](https://img.shields.io/github/v/release/SeatrrrSaturn/ss303?style=flat-square)](../../releases)
[![Platform](https://img.shields.io/badge/platform-Windows%20x64-informational?style=flat-square)](#install)
[![Built with JUCE](https://img.shields.io/badge/built%20with-JUCE%208-3ddc84?style=flat-square)](https://juce.com)
[![License](https://img.shields.io/badge/license-MIT-blue?style=flat-square)](LICENSE)

![ss303](docs/screenshot.png)

---

## Why this one

Most 303 emulations are a saw oscillator into a TPT/state-variable ladder with
a tanh saturator bolted on. ss303 instead runs a **4-pole diode ladder as a real
MNA circuit** every sample:

- four exponential junctions biased at a standing current `If`, so the stage
  resistance is `rd = Vt/If` and the corner tracks the bias (`fc = If / 2π·Vt·C`)
- trapezoidal capacitor companions, so the cutoff does not fall apart up high
- feedback returned as a **voltage through the inverting stage into the first
  base**, not as an invented current — the resonance peak is loop gain, not a
  knob mapped to `Q`
- output taken through the coupling cap with a DC blocker, so the standing
  offset never pollutes the tail

Speed comes from the solver, not from cheating the physics:

| situation | what runs | cost |
|---|---|---|
| steady note, junctions near the bias point | one back substitution on the cached LU | ~1.2–2.4 % of one core, real time |
| transient / big signal | full Newton with capped steps and a factorisation per iteration | only while it is actually needed |

Cached Jacobian, Newton gated on conduction, linear fall-back when the junctions
are off — that is the whole trick.

## Features

- **Oscillator** — saw / square, 3-wave sub oscillator with level, octave switch (0 / +1)
- **Filter** — circuit-level diode ladder (above), env-mod, decay, accent, drive
- **Sequencer** — 13 steps over **C1..C2**, every step carries its own pitch,
  accent and slide; tempo 40–240 BPM, hold, SEQ / ACC / SLIDE switches
- **LFO** — rate + depth, routed to pitch, cutoff or volume
- **Output** — germanium-style distortion with dry / wet
- **UI** — fully drawn panel, no bitmaps, no stock widgets; silent by default so
  the plugin never surprises you when it is inserted

## Install

Two builds of the same plugin — pick the one your machine allows:

| installer | installs to | needs admin |
|---|---|---|
| `ss303-Setup-1.0.0.exe` ([Releases](../../releases/latest)) | `C:\Program Files\ss303`, `C:\Program Files\Common Files\VST3` | yes |
| `ss303-Setup-1.0.0-user.exe` ([Releases](../../releases/latest)) | `%LOCALAPPDATA%\Programs\ss303`, `%LOCALAPPDATA%\Programs\Common\VST3` | no |

The user-level build is for locked-down machines; point your host's VST3 search
path at `%LOCALAPPDATA%\Programs\Common\VST3` and it shows up like any other
plugin. Uninstall from *Apps & features*.

## Build from source

Requires Visual Studio 2022 (MSVC x64), CMake 3.22+, Ninja and a JUCE 8 checkout.

```cmd
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_LOCAL=<path-to-juce>
cmake --build build --parallel
```

Artifacts:

- `build/ss303_artefacts/Release/VST3/ss303.vst3`
- `build/ss303_artefacts/Release/Standalone/ss303.exe`

Installer (NSIS 3.x): `installer\build_setup.cmd` (system-wide) or
`makensis installer\installer_user.nsi` (per-user).

## How the filter is built

The ladder is solved as `A·x = b` with four node voltages as unknowns:

```
cap companion  2C/h on the diagonal, branch current history on the right
junction       i = If·exp(vd/Vt) linearised to g = i/Vt, stamped node to node
bias           +If DC into the top node, so every junction sits at vd = 0
input          VCO through 1k, summed with the resonance return at the same node
feedback       last stage → coupling cap → inverting stage → 1k into stage 1
```

If the residual after a cached solve is small, or every junction sits inside
`|vd| < 0.5·Vt`, the factorisation is reused and no Newton pass runs at all.

## Roadmap

- resonance depth is calibrated on the conservative side; the full "last-stage
  capacitor current → inverting amp → compensation" return is the next step
- pattern storage and MIDI export

## Notes

`Source/Circuit303.*` is plain C++17 with no JUCE dependency, so it can be
compiled and swept offline — that is how the frequency response and the CPU
numbers above were measured.

## 中文

ss303 是一个 303 风格的低音合成器（VST3 + 独立程序，Windows x64）。它的滤波
器不是常见的 biquad，而是每个采样都求解的**四极二极管梯形电路**：指数结、梯形
电容伴随、反相级电压反馈，稳态走缓存 LU 回代，只有结导通时才做完整 Newton。
音序器 13 步、音域 C1–C2，每步独立音高 / 重音 / 滑音。

## License

MIT © Seater Saturn
