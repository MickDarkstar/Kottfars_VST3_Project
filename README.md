# Köttfärs — Modern Metal Amp Sim (VST3 / Standalone)
**By Fehrm Audio (Created by BjazzZ)**

A JUCE-based VST3 and Standalone high-gain metal guitar amplifier plugin built for Cubase 15 on Windows.

## Sound Concept
Köttfärs is designed as a fast, mix-ready modern-metal starting point built around a 4x oversampled, 4-stage cascaded asymmetrical saturation engine:
- **Köttfaktor (0–100%):** Main saturation and gain control. Start around **55–70%** for tight modern rhythm guitar.
- **Bite (0–100%):** Shapes pick-attack crunch and tightness—sweeping pre-distortion sub-bass cut, pushing 2.1 kHz upper-mid grind, and blending from smooth tube warmth into harder asymmetric crunch.
- **Boost (`BOOST: ON / OFF`):** Engages an integrated overdrive/boost stage (tight pre-HPF low cut + upper-mid push) for percussive palm mutes.
- **Pickup Switch (`PICKUP: ACTIVE / PASSIVE`):** Optimizes input headroom (-6.5 dB pad) and low-mid balance for hot active pickups (such as EMG 81/85) versus lower-output passive humbuckers.
- **Gate & Output:** Fast-acting noise gate for tight stops and a master output level control.
- **Cabinet Convolution (`MEGABITE` IR):** Includes a bundled speaker Impulse Response (`Megabite-IR.wav`) baked into `BinaryData`, plus support for loading external `.wav` IRs or bypassing the cab entirely.

> **Note:** Köttfärs is an original metal amp concept and is not affiliated with or a clone of any commercial product. Always audition in context and level-match when comparing tones.

## Build on Windows
### Requirements
- Visual Studio 2022 with the **Desktop development with C++** workload
- CMake 3.22+
- Internet access on the initial configure (CMake fetches JUCE 8.0.6)

### Configure & Compile (VST3 + Standalone)
From a PowerShell or Developer PowerShell terminal in the project root:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target Kottfars_VST3 Kottfars_Standalone
```

### Build Output Locations
- **VST3 Plugin:** Automatically copied to `C:\Program Files\Common Files\VST3\` after build (also available under `build\Kottfars_artefacts\Release\VST3\`). Run a plugin rescan in Cubase 15 if it does not appear automatically.
- **Standalone App:** `build\Kottfars_artefacts\Release\Standalone\Kottfars <version>.exe`

### Version Management
Use the included `bump-version.ps1` script whenever you want to increment the version across `CMakeLists.txt`, `PluginProcessor.h`, and `PluginEditor.cpp` (automatically generating a unique VST3 `PLUGIN_CODE` so builds can be A/B tested side-by-side in Cubase):

```powershell
.\bump-version.ps1 -Part patch      # 1.4.1 -> 1.4.2
.\bump-version.ps1 -Part minor      # 1.4.1 -> 1.5.0
.\bump-version.ps1 -Part major      # 1.4.1 -> 2.0.0
.\bump-version.ps1 -Version 1.4.1   # Set exact version
```
*(Re-run `cmake -S . -B build ...` after bumping the version so JUCE updates the plugin metadata).*

## Usage
1. Insert **Köttfärs** on a mono DI guitar track (do not feed it an already amp-simulated signal).
2. Select **PICKUP: ACTIVE** for active pickups (e.g., EMG 81/85) or **PICKUP: PASSIVE** for passive pickups.
3. Start with **Köttfaktor** around **60%**, **Bite** around **55%**, and **BOOST: ON**.
4. Keep raw DI peaks around `-12 dBFS` to `-6 dBFS` so the input stage stays dynamic.
5. Use **LOAD IR** to load any custom `.wav` cabinet impulse, **RESET IR** to return to the built-in **Megabite** cab, or **CAB BYPASS** if running an external IR loader after the plugin.

## Project Structure
- `Source/PluginProcessor.*` — 4x oversampled DSP chain, gate, pre/post EQ, and convolution IR loader
- `Source/PluginEditor.*` — Custom dark gunmetal UI, rotary controls, and Fehrm Audio About overlay (`?`)
- `Source/Assets/Megabite-IR.wav` — Bundled default cabinet impulse response
- `CMakeLists.txt` — JUCE 8.0.6 VST3/Standalone build configuration
- `bump-version.ps1` — Manual semantic version & VST3 plugin ID bump script

## Changelog
- **1.4.1** — Added **Bite** rotary control for tighter low-end and sharper upper-mid crunch; updated documentation and version bump workflow.
- **1.4.0** — Overhauled preamp with 4x oversampled 4-stage saturation, added **Boost** and **Active/Passive Pickup** switches, fixed embedded `Megabite-IR.wav` loading, and added the **Fehrm Audio** (`BjazzZ`) About overlay.
- **1.1.1** — Fixed accented UTF-8 display and tightened high-gain preamp response.
