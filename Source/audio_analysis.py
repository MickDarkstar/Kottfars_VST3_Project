#!/usr/bin/env python3
"""
Audio Analysis Tool for VST Amp Simulation
Analyzes reference WAV files to extract spectral and temporal characteristics
for improving cabinet IR and distortion DSP chains.
"""

import numpy as np
from scipy.io import wavfile
from scipy.fft import fft, rfft, rfftfreq
import matplotlib.pyplot as plt

def load_wav(filepath):
    """Load WAV file and return sample rate, samples."""
    sr, data = wavfile.read(filepath)
    # Handle 16-bit integer data
    if data.dtype == np.int16:
        samples = data.astype(np.float32) / 32768.0
    elif data.dtype == np.int32:
        samples = data.astype(np.float32) / 2147483648.0
    else:
        samples = data.astype(np.float32)
    return sr, samples

def analyze_spectrum(sr, samples, sample_count):
    """Analyze spectral characteristics."""
    # Convert to stereo if mono
    if len(samples.shape) == 1:
        samples = np.tile(samples, (2, 1)).T
    
    n_samples = min(8192, len(samples) // 2)
    windowed = np.hanning(n_samples) * samples[:n_samples]
    spectrum = rfft(windowed)
    freqs = rfftfreq(n_samples, sr)
    
    return freqs, np.abs(spectrum), np.angle(spectrum)

def analyze_temporal(samples):
    """Analyze temporal characteristics - envelope, RMS, attack/decay."""
    # RMS per block of 1024 samples
    block_size = 1024
    hop = block_size // 4
    
    rms_values = []
    energy_values = []
    
    for i in range(0, len(samples) - block_size, hop):
        block = samples[i:i+block_size]
        rms = np.sqrt(np.mean(block**2))
        energy = np.sum(block**2)
        rms_values.append(rms)
        energy_values.append(energy)
    
    return np.array(rms_values), np.array(energy_values)

def extract_cabinet_frequency_response(di_samples, cab_samples):
    """
    Estimate cabinet frequency response by deconvolving DI signal from cab signal.
    This approximates the impulse response characteristics.
    """
    # Normalize signals
    di = di_samples.flatten()
    cab = cab_samples.flatten()
    
    # Calculate correlation to find delay
    max_correlation = np.correlate(di, cab, mode='full')
    lag = np.argmax(max_correlation[np.where(max_correlation == np.max(max_correlation))[0]]) - len(di) + 1
    
    # Estimate frequency response via spectral ratio
    n_fft = min(4096, len(di))
    di_fft = rfft(di[:n_fft])
    cab_fft = rfft(cab[:n_fft])
    
    # Avoid division by zero
    magnitude_response = np.abs(cab_fft) / (np.abs(di_fft) + 1e-8)
    
    return lag, magnitude_response

def analyze_distortion_stage(di_samples, amp_samples):
    """Analyze how the amp distorts the DI signal."""
    di = di_samples.flatten()
    amp = amp_samples.flatten()
    
    # Calculate input/output ratio to estimate headroom usage
    threshold = 0.3  # Typical guitar pickup level after preamp gain
    
    overdrive_ratio = []
    for i in range(0, len(di) - 1024, 1024):
        block = di[i:i+1024]
        amp_block = amp[i:i+1024]
        
        # Count samples above threshold
        peaks_in = np.sum(np.abs(block) > threshold) / len(block)
        peaks_out = np.sum(np.abs(amp_block) > threshold) / len(block)
        
        overdrive_ratio.append(peaks_out / (peaks_in + 1e-8))
    
    return np.array(overdrive_ratio)

def main():
    print("=== VST Amp Simulation Analysis Tool ===")
    print()
    
    # Define file paths
    amp_file = r"c:\Cubase Projects 15\VST Developer\Mixdown\Kottfars.wav"
    ref_file = r"c:\Cubase Projects 15\VST Developer\Mixdown\AmpKnobBDHIII.wav"
    di_file = r"c:\Cubase Projects 15\VST Developer\Mixdown\DI Signal.wav"
    
    print(f"Loading reference files...")
    print(f"  Amp (Kottfars): {amp_file}")
    print(f"  Reference: {ref_file}")
    print(f"  DI Signal: {di_file}")
    
    try:
        sr_amp, amp_samples = load_wav(amp_file)
        sr_ref, ref_samples = load_wav(ref_file)
        sr_di, di_samples = load_wav(di_file)
        
        print(f"\nLoaded files:")
        print(f"  Amp: {sr_amp} Hz, {len(amp_samples)} samples")
        print(f"  Reference: {sr_ref} Hz, {len(ref_samples)} samples")
        print(f"  DI: {sr_di} Hz, {len(di_samples)} samples")
        
        # Analyze amp frequency response relative to DI
        if sr_amp == sr_di:
            print(f"\n=== CABINET SIMULATION ANALYSIS ===")
            delay, cab_freq_response = extract_cabinet_frequency_response(
                di_samples, amp_samples
            )
            print(f"  Estimated cabinet delay: {delay} samples ({delay/sr_amp*1000:.2f}ms)")
            
            # Find peak frequencies
            freq_bins = np.where(cab_freq_response > np.max(cab_freq_response) * 0.5)[0]
            if len(freq_bins) > 0:
                peak_freqs = freq_bins[freq_bins] / len(cab_freq_response) * sr_amp
                print(f"  Cabinet peaks near: {peak_freqs[:10]} Hz")
            
        # Analyze distortion characteristics
        if sr_di == sr_amp:
            print(f"\n=== DISTORTION ANALYSIS ===")
            drive_ratio = analyze_distortion_stage(di_samples, amp_samples)
            avg_drive = np.mean(drive_ratio)
            print(f"  Average distortion ratio: {avg_drive:.2f}")
            
            # Estimate compression from RMS
            di_rms, _ = analyze_temporal(di_samples)
            amp_rms, _ = analyze_temporal(amp_samples)
            if len(di_rms) > 0 and len(amp_rms) > 0:
                comp_ratio = np.mean(amp_rms[di_rms > 0.5]) / (np.mean(di_rms[di_rms > 0.5]) + 1e-8)
                print(f"  RMS compression ratio: {comp_ratio:.2f}x")
        
        # Reference comparison
        if sr_ref == sr_amp:
            print(f"\n=== REFERENCE COMPARISON ===")
            ref_delay, ref_freq_response = extract_cabinet_frequency_response(
                di_samples, ref_samples
            )
            amp_delay, amp_freq_response = extract_cabinet_frequency_response(
                di_samples, amp_samples
            )
            
            print(f"  Reference delay: {ref_delay} samples")
            print(f"  Amp delay: {amp_delay} samples")
            
            # Frequency response difference
            freq_diff = np.abs(amp_freq_response - ref_freq_response)
            print(f"  Max frequency response difference: {np.max(freq_diff):.2f}")
        
        print("\n=== RECOMMENDATIONS ===")
        print("1. Use measured cabinet IRs instead of algorithmic approximation")
        print("2. Implement harmonic saturation stages (even + odd harmonics)")
        print("3. Add interstage impedance coupling simulation")
        print("4. Use parallel distortion paths for natural dynamic response")
        
    except Exception as e:
        print(f"Error analyzing files: {e}")

if __name__ == "__main__":
    main()
