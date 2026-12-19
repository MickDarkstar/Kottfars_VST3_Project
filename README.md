# Köttfärs - one-knob metal amp (VST3 project)

A JUCE-based VST3/Standalone plugin project for Cubase 15 on Windows.

## Sound concept
Köttfärs is designed as a fast, simple modern-metal starting point:
- tight input low cut
- one control that moves preamp gain and upper-mid bite together
- soft asymmetric saturation
- built-in speaker/mic-style bandwidth and contour
- smooth output saturation to catch peaks

The control is intentionally named **Köttfaktor**. Start around 55-70% for tight rhythm guitar; use less for hotter active pickups and more for lower-output passive pickups.

## Important sound note
This first version uses algorithmic cabinet voicing, not a measured impulse response (IR), and is not a clone of Bogren Digital's proprietary OneKnob product. It is an original one-knob metal amp concept. For a truly mix-ready result, audition it in the actual mix and level-match it. The output stage is not a certified brickwall limiter.

## Build on Windows
Requirements:
- Visual Studio 2022 with the C++ desktop workload
- CMake 3.22+
- Internet access for the first configure (CMake downloads JUCE 8.0.6)

From a Developer PowerShell:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Kottfars_VST3
```

``` powershell: run both CMake commands so JUCE regenerates the new version string and plugin ID:

cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Kottfars_VST3 Kottfars_Standalone
```

The build is configured to copy the VST3 after build. If the copy step is not available in your environment, find `Kottfars.vst3` under `build/Kottfars_artefacts/Release/VST3/` and copy it to:

`C:\Program Files\Common Files\VST3\`

Then in Cubase 15, run a plugin rescan if it does not appear automatically.

## Use
1. Insert Köttfärs on a mono guitar track.
2. Feed it a DI guitar signal, not an already amp-simulated signal.
3. Start with Köttfaktor around 60%.
4. Keep input peaks sensible; do not drive the plugin with clipped DI.
5. For double-tracked rhythm guitars, record separate performances and pan them.
6. Load a WAV cabinet IR with **LOAD IR**, or use **RESET IR** to return to the built-in cabinet voicing. If you use another cab/IR plugin after Köttfärs, reset to the built-in voicing only when you want it active.

## Project structure
- `Source/PluginProcessor.*` - audio processing and parameter state
- `Source/PluginEditor.*` - minimal one-knob interface
- `CMakeLists.txt` - JUCE VST3 build configuration

## Version
1.1.1 - fixes accented UTF-8 display and tightens the high-gain preamp response.
