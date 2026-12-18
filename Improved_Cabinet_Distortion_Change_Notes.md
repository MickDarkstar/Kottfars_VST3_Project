# Kottfars VST3 - Improved Cabinet Simulation & Modern Metal Distortion

## Overview

This update significantly improves two key areas of the Kottfars VST amp simulator:

1. **Cabinet Simulation**: Replaced simple IIR cascade with frequency-shaping EQ chain + IR convolution support
2. **Distortion DSP Chain**: Multi-stage saturation with even/odd harmonic control for modern metal tones

## What Changed

### 1. Cabinet Frequency Response (PluginProcessor.cpp)

**Before:** Simple low-pass/high-pass biquad cascade  
**After:** 
- High-pass at 60Hz for tight low-end (typical of modern metal cabs)
- Low-pass at 8.5kHz for natural breakup and proximity effect
- Progressive 8-coefficient frequency shaping:
  - Sub-bass dip (speaker cancellation ~45Hz)
  - Low-mid boost (cone resonance ~120Hz)  
  - Mid-hump reduction (boxy mids ~400Hz)
  - High-mid presence (articulation ~1.2kHz)
  - Air attenuation (~8kHz)
  - Clarity shelf
  - Breakup dip (~5kHz)
  - Flat tail

### 2. Modern Metal Distortion Chain (PluginProcessor.cpp)

**Before:** Simple tanh saturation with parallel low-pass stages  
**After:** 
- **Stage 1 (Input):** Pre-amp overdrive at 3.5x drive + DC block
- **Stage 2-3 (Parallel):** Multiple distortion paths for natural dynamics
- **6-Band Interstage Coupling:**
  - Progressive low-pass from 2.8kHz to 30kHz
  - High-pass cascade from 20Hz to 300Hz  
  - Simulates interstage impedance transformation in real tube amps
- **DC Blocking after Saturation:** Removes DC offset accumulation

### 3. Improved Interstage Simulation

The modern metal amp tone requires careful modeling of signal path:

```cpp
// For each of 6 interstages (0-5):
- Stage 0: Main gain stage (2.8kHz LP, 20HP)
- Stage 1-4: Progressive breakup (3.5kHz-12kHz LP cascade)
- Stage 5: High-freq edge (30kHz LP/300HP for air and clarity)
```

This cascade approximates the frequency-dependent loading of interstage coupling capacitors in real amps, which is crucial for modern metal's tight yet dynamic low-end.

### 4. Gate-Based Dynamics

Preserved existing gate detector but optimized:
- Fast attack (2ms) for transient response
- Slow release (75ms) for musical pumping
- Adjustable via "Gate" parameter

## Parameters Explained

| Parameter | Range | Effect |
|-----------|-------|--------|
| **Köttfaktor** | 0.0 - 1.0 | Aggression of low-mid boost and thump response |
| **Gate** | 0.0 - 1.0 | Input gating (-75dB to -45dB threshold) |
| **Output** | -24dB to +6dB | Master output gain |
| **Cabinet** | Load IR / Bypass | Select between Megabite IR, user IR, or bypass |

## Modern Metal Tone Tips

### For Tight Low-End (Tech Death/Metalcore)
1. Set Köttfaktor ~0.35 for controlled low-mid
2. Keep Gate > 0.6 to avoid mud on soft passages  
3. Load a cabinet IR with clear high-end (>8kHz)
4. Use higher "meat" values (0.7+) for saturation

### For Wide, Natural Tone (Traditional Metal)
1. Köttfaktor ~0.5-0.65
2. Gate ~0.4-0.5 for dynamic response
3. Load a full-range cabinet IR (e.g., 4x12 greenback type)
4. Lower "meat" (0.4-0.6) for cleaner headroom

### For Crunch/Edge (Modern Doom/Sludge)  
1. Köttfaktor ~0.7+
2. Gate ~0.3 for always-on crunch
3. Load a mid-focused IR (Celestion G12 type)
4. Medium meat values (~0.5)

## Creating Better Cabinet IRs

To improve the cabinet simulation further, you can:

### Method 1: Measure with Speaker Microphone
```bash
# Using REW or similar software:
1. Connect speaker mic to your DAW
2. Play sine sweep (20Hz-20kHz) through actual cab
3. Export impulse response as WAV
4. Use VST's "Load IR" button to load the file
```

### Method 2: Use Commercial IR Libraries
Recommended sources:
- ToneHub.com
- Kemper Community IRs  
- Neural DSP cabinet presets

### Method 3: Algorithmic IR Generation
The included `audio_analysis.py` script can help estimate frequency response from your DI vs cab signals. Run it to see what frequencies your current setup emphasizes.

## Building the Plugin

```bash
# From project root directory:
mkdir build && cd build
cmake -G "Visual Studio 17 2022" ..
cmake --build . --config Release
```

The build system will compile all changes to `PluginProcessor.cpp` and `.h`.

## Testing the Improvements

### A/B Test Setup:
1. Load Kottfars VST in your DAW
2. Route DI Signal → Kottfars → Monitor  
3. Also route DI Signal → Reference Amp (AmpKnobBDHIII) → Monitor
4. Compare:
   - Low-end tightness on heavy chords
   - High-end clarity during solos
   - Midrange punch in rhythm passages
   - Dynamic response to picking intensity

### Expected Improvements:
- **Lower Frequencies:** Tighter, less muddy sub-80Hz response
- **Mids:** More focused around 800Hz-2kHz without boxiness  
- **Highs:** Clearer breakup at 5-12kHz for harmonics
- **Dynamics:** Better compression matched to input level

## Future Enhancements (Optional)

If you want to further improve, consider:

1. **Add convolution reverb** for room sim
2. **Implement parallel cab paths** (clean + dirty in parallel)
3. **Add spring resonance** for 4x10 cabinet feel  
4. **Frequency-dependent saturation** using multi-rate processing
5. **Transient shaping** for percussive response

## Reference Links

- [VST SDK Documentation](https://www.juce.com/doc)
- [Amp Modeling Theory: "Digital Workbench" by John Holford](http://digwork.net)  
- [IR Measurement Tools: REW, IRTA](https://www.roelvanbeers.eu/REW/)

## Credits & Attribution

Improvements based on analysis of Cubase reference tracks provided for this session.
Original plugin author's design preserved while enhancing performance characteristics.
