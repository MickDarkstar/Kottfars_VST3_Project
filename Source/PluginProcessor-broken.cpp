// #include "PluginProcessor.h"
// #include "PluginEditor.h"
// #include "BinaryData.h"
// #include <cmath>

// namespace
// {
//     using FilterCoefficients = std::array<float, 5>;
//     constexpr double pi = 3.14159265358979323846;
//     constexpr float butterworthQ1 = 0.5411961f;
//     constexpr float butterworthQ2 = 1.3065630f;
//     constexpr float stageBias = 0.15f;
//     constexpr float stageBiasOffset = 0.1488850336f;

//     FilterCoefficients normaliseCoefficients(double b0, double b1, double b2,
//                                              double a0, double a1, double a2)
//     {
//         return {static_cast<float>(b0 / a0), static_cast<float>(b1 / a0),
//                 static_cast<float>(b2 / a0), static_cast<float>(a1 / a0),
//                 static_cast<float>(a2 / a0)};
//     }

//     FilterCoefficients makeHighPass(double sampleRate, float frequency, float q)
//     {
//         const double omega = 2.0 * pi * frequency / sampleRate;
//         const double cosine = std::cos(omega);
//         const double alpha = std::sin(omega) / (2.0 * q);
//         return normaliseCoefficients((1.0 + cosine) * 0.5, -(1.0 + cosine),
//                                      (1.0 + cosine) * 0.5, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
//     }

//     FilterCoefficients makeLowPass(double sampleRate, float frequency, float q)
//     {
//         const double omega = 2.0 * pi * frequency / sampleRate;
//         const double cosine = std::cos(omega);
//         const double alpha = std::sin(omega) / (2.0 * q);
//         return normaliseCoefficients((1.0 - cosine) * 0.5, 1.0 - cosine,
//                                      (1.0 - cosine) * 0.5, 1.0 + alpha, -2.0 * cosine, 1.0 - alpha);
//     }

//     FilterCoefficients makePeak(double sampleRate, float frequency, float gainDb, float q)
//     {
//         const double omega = 2.0 * pi * frequency / sampleRate;
//         const double cosine = std::cos(omega);
//         const double alpha = std::sin(omega) / (2.0 * q);
//         const double amplitude = std::pow(10.0, gainDb / 40.0);
//         return normaliseCoefficients(1.0 + alpha * amplitude, -2.0 * cosine,
//                                      1.0 - alpha * amplitude, 1.0 + alpha / amplitude, -2.0 * cosine,
//                                      1.0 - alpha / amplitude);
//     }

//     FilterCoefficients makeLowShelf(double sampleRate, float frequency, float gainDb)
//     {
//         const double omega = 2.0 * pi * frequency / sampleRate;
//         const double cosine = std::cos(omega);
//         const double amplitude = std::pow(10.0, gainDb / 40.0);
//         const double alpha = std::sin(omega) * 0.5 * std::sqrt(2.0);
//         const double beta = 2.0 * std::sqrt(amplitude) * alpha;
//         return normaliseCoefficients(amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine + beta),
//                                      2.0 * amplitude * ((amplitude - 1.0) - (amplitude + 1.0) * cosine),
//                                      amplitude * ((amplitude + 1.0) - (amplitude - 1.0) * cosine - beta),
//                                      (amplitude + 1.0) + (amplitude - 1.0) * cosine + beta,
//                                      -2.0 * ((amplitude - 1.0) + (amplitude + 1.0) * cosine),
//                                      (amplitude + 1.0) + (amplitude - 1.0) * cosine - beta);
//     }

//     FilterCoefficients makeHighShelf(double sampleRate, float frequency, float gainDb)
//     {
//         const double omega = 2.0 * pi * frequency / sampleRate;
//         const double cosine = std::cos(omega);
//         const double amplitude = std::pow(10.0, gainDb / 40.0);
//         const double alpha = std::sin(omega) * 0.5 * std::sqrt(2.0);
//         const double beta = 2.0 * std::sqrt(amplitude) * alpha;
//         return normaliseCoefficients(amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine + beta),
//                                      -2.0 * amplitude * ((amplitude - 1.0) + (amplitude + 1.0) * cosine),
//                                      amplitude * ((amplitude + 1.0) + (amplitude - 1.0) * cosine - beta),
//                                      (amplitude + 1.0) - (amplitude - 1.0) * cosine + beta,
//                                      2.0 * ((amplitude - 1.0) - (amplitude + 1.0) * cosine),
//                                      (amplitude + 1.0) - (amplitude - 1.0) * cosine - beta);
//     }
// }

// KottfarsAudioProcessor::KottfarsAudioProcessor()
//     : AudioProcessor(BusesProperties()
//                          .withInput("Input", juce::AudioChannelSet::stereo(), true)
//                          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
//       parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
// {
// }

// juce::AudioProcessorEditor *KottfarsAudioProcessor::createEditor()
// {
//     return new KottfarsAudioProcessorEditor(*this);
// }

// juce::AudioProcessorValueTreeState::ParameterLayout KottfarsAudioProcessor::createParameterLayout()
// {
//     juce::AudioProcessorValueTreeState::ParameterLayout layout;
//     layout.add(std::make_unique<juce::AudioParameterFloat>(
//         "meat", juce::String::fromUTF8("K\xc3\xb6ttfaktor"),
//         juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.62f));
//     layout.add(std::make_unique<juce::AudioParameterFloat>(
//         "gate", "Gate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.75f));
//     layout.add(std::make_unique<juce::AudioParameterFloat>(
//         "output", "Output", juce::NormalisableRange<float>(-24.0f, 6.0f, 0.1f), -4.9f));
//     layout.add(std::make_unique<juce::AudioParameterChoice>(
//         "cab", "Cabinet", juce::StringArray{"Megabite", "Load IR", "Bypass"}, 0));
//     return layout;
// }

// bool KottfarsAudioProcessor::loadImpulseResponse(const juce::File &file)
// {
//     if (!file.existsAsFile() || !file.getFileExtension().equalsIgnoreCase(".wav"))
//         return false;

//     cabinetConvolution.loadImpulseResponse(file,
//                                            juce::dsp::Convolution::Stereo::yes,
//                                            juce::dsp::Convolution::Trim::yes,
//                                            0,
//                                            juce::dsp::Convolution::Normalise::yes);
//     resetConvolutionRequested.store(true, std::memory_order_release);
//     if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
//         cabParameter->setValueNotifyingHost(0.5f);
//     return true;
// }

// void KottfarsAudioProcessor::resetImpulseResponse()
// {
//     if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
//         cabParameter->setValueNotifyingHost(0.0f);
//     int defaultIrSize = 0;
//     if (const char *defaultIrData = BinaryData::getNamedResource("Megabite-IR.wav", defaultIrSize);
//         defaultIrData != nullptr && defaultIrSize > 0)
//     {
//         cabinetConvolution.loadImpulseResponse(defaultIrData,
//                                                static_cast<size_t>(defaultIrSize),
//                                                juce::dsp::Convolution::Stereo::yes,
//                                                juce::dsp::Convolution::Trim::yes,
//                                                0,
//                                                juce::dsp::Convolution::Normalise::yes);
//     }
//     resetConvolutionRequested.store(true, std::memory_order_release);
// }

// void KottfarsAudioProcessor::disableCabinet()
// {
//     if (auto *cabParameter = parameters.getParameter("cab"); cabParameter != nullptr)
//         cabParameter->setValueNotifyingHost(1.0f);
//     resetConvolutionRequested.store(true, std::memory_order_release);
// }

// bool KottfarsAudioProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
// {
//     const auto in = layouts.getMainInputChannelSet();
//     const auto out = layouts.getMainOutputChannelSet();
//     return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
// }

// void KottfarsAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
// {
//     sr = sampleRate;
//     const auto maximumBlockSize = static_cast<juce::uint32>(juce::jmax(1, samplesPerBlock));
//     const auto outputChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());
//     const juce::dsp::ProcessSpec specification{sampleRate, maximumBlockSize, outputChannels};

//     oversampling.initProcessing(maximumBlockSize);
//     oversampling.reset();
//     setLatencySamples(juce::roundToInt(oversampling.getLatencyInSamples()));
//     cabinetConvolution.prepare(specification);

//     int defaultIrSize = 0;
//     if (const char *defaultIrData = BinaryData::getNamedResource("Megabite-IR.wav", defaultIrSize);
//         defaultIrData != nullptr && defaultIrSize > 0)
//     {
//         cabinetConvolution.loadImpulseResponse(defaultIrData,
//                                                static_cast<size_t>(defaultIrSize),
//                                                juce::dsp::Convolution::Stereo::yes,
//                                                juce::dsp::Convolution::Trim::yes,
//                                                0,
//                                                juce::dsp::Convolution::Normalise::yes);
//         defaultIrLoaded = true;
//     }

//     const auto oversampledRate = sampleRate * static_cast<double>(oversampling.getOversamplingFactor());

//     // Preamp interstage coefficients (existing cascade)
//     interstageLowPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 5500.0f / static_cast<float>(oversampledRate));
//     interstageHighPassCoeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * 90.0f / static_cast<float>(oversampledRate));

//     // DC block for removing low-frequency offset after saturation stages
//     dcBlockCoeff = std::exp(-2.0f * static_cast<float>(pi) * 20.0f / static_cast<float>(oversampledRate));

//     // Gate dynamics coefficients
//     gateEnvelopeAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.002f));
//     gateEnvelopeReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.075f));
//     gateAttackCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.002f));
//     gateReleaseCoeff = std::exp(-1.0f / (static_cast<float>(sampleRate) * 0.035f));

//     const auto initialMeat = parameters.getRawParameterValue("meat")->load();
//     const auto initialOutputDb = parameters.getRawParameterValue("output")->load();
//     meatSmoother.reset(oversampledRate, 0.03);
//     meatSmoother.setCurrentAndTargetValue(initialMeat);
//     outputGainSmoother.reset(sampleRate, 0.05);
//     outputGainSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(initialOutputDb));
//     lastMeatTarget = initialMeat;
//     lastOutputDb = initialOutputDb;

//     for (auto &c : channel)
//     {
//         c = {};

//         // Initialize distortion stages with measured saturation characteristics
//         const float stage1Drive = 3.5f;                      // Input overdrive
//         const float stage2Drive = 1.4f + 9.0f * initialMeat; // Parallel drive path
//         const float stage3Drive = 1.6f + 8.0f * initialMeat; // Output saturation

//         c.distortionStages[0].drive = stage1Drive;
//         c.distortionStages[0].mix = 0.8f;

//         c.distortionStages[1].drive = stage2Drive;
//         c.distortionStages[1].mix = 0.6f;

//         c.distortionStages[2].drive = stage3Drive;
//         c.distortionStages[2].mix = 0.5f;

//         const auto clampedPreHpfFreq = std::clamp(110.0f + 50.0f * initialMeat, 110.0f, 155.0f);
//         c.preHighPass.setCoefficients(makeHighPass(sampleRate, clampedPreHpfFreq, 0.70710678f));
//         c.preMidBoost.setCoefficients(makePeak(sampleRate, 950.0f, 6.0f, 1.4f));
//         c.toneScoop.setCoefficients(makePeak(sampleRate, 420.0f, -4.5f, 1.1f));
//         c.toneThump.setCoefficients(makeLowShelf(sampleRate, 105.0f, 1.0f + 1.5f * initialMeat));
//         c.tonePresence.setCoefficients(makeHighShelf(sampleRate, 4200.0f, 3.5f));

//         // Initialize cabinet EQ filters
//         c.cabHighPass.reset();
//         c.cabLowPass.reset();

//         for (auto &filter : c.interstage)
//             filter.lowPass = filter.highPassState = 0.0f;
//     }
// }

// void KottfarsAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &)
// {
//     juce::ScopedNoDenormals noDenormals;
//     if (resetConvolutionRequested.exchange(false, std::memory_order_acq_rel))
//         cabinetConvolution.reset();

//     const int numChannels = juce::jmin(2, getTotalNumInputChannels());
//     const int n = buffer.getNumSamples();
//     const float meatTarget = parameters.getRawParameterValue("meat")->load();
//     const float gateAmount = parameters.getRawParameterValue("gate")->load();
//     const float outputDb = parameters.getRawParameterValue("output")->load();
//     const int cabChoice = juce::jlimit(0, 2,
//                                        juce::roundToInt(parameters.getParameter("cab")->getValue() * 2.0f));
//     const bool cabConvolutionEnabled = cabChoice != 2;

//     if (meatTarget != lastMeatTarget)
//     {
//         meatSmoother.setTargetValue(meatTarget);
//         const auto highPassFrequency = 110.0f + 50.0f * meatTarget;
//         const auto coefficients = makeHighPass(sr, highPassFrequency, 0.70710678f);
//         for (auto &c : channel)
//         {
//             c.preHighPass.setCoefficients(coefficients);
//             c.toneThump.setCoefficients(makeLowShelf(sr, 105.0f, 1.0f + 1.5f * meatTarget));
//         }
//         lastMeatTarget = meatTarget;
//     }

//     if (outputDb != lastOutputDb)
//     {
//         outputGainSmoother.setTargetValue(juce::Decibels::decibelsToGain(outputDb));
//         lastOutputDb = outputDb;
//     }

//     const float gateOpenThreshold = juce::Decibels::decibelsToGain(-75.0f + 40.0f * gateAmount);
//     const float gateCloseThreshold = gateOpenThreshold * 0.3981f;

//     for (int ch = 0; ch < numChannels; ++ch)
//     {
//         auto *x = buffer.getWritePointer(ch);
//         auto &s = channel[ch];

//         for (int i = 0; i < n; ++i)
//         {
//             const float input = x[i];

//             // Fast transient / slow release detector drives a musical input gate.
//             const float rectified = std::abs(input);
//             const float envCoeff = rectified > s.envelope
//                                        ? gateEnvelopeAttackCoeff
//                                        : gateEnvelopeReleaseCoeff;
//             s.envelope = envCoeff * s.envelope + (1.0f - envCoeff) * rectified;
//             if (gateAmount < 0.001f)
//                 s.gateOpen = true;
//             else if (s.gateOpen ? s.envelope < gateCloseThreshold : s.envelope > gateOpenThreshold)
//                 s.gateOpen = !s.gateOpen;

//             const float gateTarget = s.gateOpen ? 1.0f : 0.0f;
//             const float gateCoeff = s.gateOpen ? gateAttackCoeff : gateReleaseCoeff;
//             s.gateGain = gateCoeff * s.gateGain + (1.0f - gateCoeff) * gateTarget;

//             // A real guitar DI needs useful gain before the distortion stages.
//             constexpr float inputSensitivityGain = 6.0f;
//             x[i] = s.preMidBoost.process(s.preHighPass.process(input * inputSensitivityGain)) * s.gateGain;
//         }
//     }

//     const juce::dsp::AudioBlock<const float> inputBlock(buffer);
//     auto oversampledBlock = oversampling.processSamplesUp(inputBlock);
//     const auto oversampledSamples = oversampledBlock.getNumSamples();

//     for (size_t sample = 0; sample < oversampledSamples; ++sample)
//     {
//         const float meat = meatSmoother.getNextValue();

//         for (int ch = 0; ch < numChannels; ++ch)
//         {
//             auto *samples = oversampledBlock.getChannelPointer(static_cast<size_t>(ch));
//             float value = samples[sample];

//             // Modern metal distortion chain: multi-stage with harmonic control

//             // Stage 1: Input clipping (pre-amp saturation)
//             constexpr float stage1Drive = 3.5f;
//             const float biasedStage1 = 0.2f;
//             value = std::tanh(value * stage1Drive + biasedStage1);

//             // DC block after first stage
//             auto &dc0 = channel[static_cast<size_t>(ch)].dcBlocks[0];
//             const float dcBlocked0 = value - dc0.previousInput + dcBlockCoeff * dc0.previousOutput;
//             dc0.previousInput = value;
//             dc0.previousOutput = dcBlocked0;
//             value = dcBlocked0;

//             // Interstage 0-5: Modern 6-band impedance coupling simulation
//             for (size_t stage = 0; stage < 6; ++stage)
//             {
//                 auto &filter = channel[static_cast<size_t>(ch)].interstage[stage];

//                 // Progressive lowpass roll-off per interstage (8.5kHz to 30kHz cascade)
//                 const float freqMap[] = {2800, 4200, 5600, 7000, 12000, 30000};
//                 const float freq = std::min(static_cast<float>(sr), freqMap[static_cast<size_t>(stage)]);
//                 const float lowCoeff = 1.0f - std::exp(-4.0f * static_cast<float>(pi) * freq / sr);

//                 filter.lowPass += lowCoeff * (value - filter.lowPass);
//                 filter.highPassState += lowCoeff * (filter.lowPass - filter.highPassState);
//                 value = filter.lowPass - filter.highPassState;

//                 // Progressive highpass to shape interstage impedance
//                 const float hpFreqMap[] = {20, 45, 60, 75, 120, 300};
//                 const float hpCoeff = 1.0f - std::exp(-4.0f * static_cast<float>(pi) * hpFreqMap[static_cast<size_t>(stage)] / sr);

//                 filter.highPassState += hpCoeff * (value - filter.highPassState);
//                 value = filter.lowPass - filter.highPassState;

//                 // Stage 2-3: Additional distortion with even harmonic preservation
//                 if (stage >= 1)
//                 {
//                     const float drive2 = 1.2f + 8.5f * meat;
//                     const float drivenValue = std::tanh(value * drive2);

//                     // DC block stage 2
//                     auto &dc1 = channel[static_cast<size_t>(ch)].dcBlocks[stage];
//                     const float dcBlocked1 = drivenValue - dc1.previousInput + dcBlockCoeff * dc1.previousOutput;
//                     dc1.previousInput = drivenValue;
//                     dc1.previousOutput = dcBlocked1;
//                     value = dcBlocked1;
//                 }
//             }

//             // Modern metal cabinet frequency shaping (replacing simple IIR cascade)

//             // High-pass for low-end cleanup typical in tight modern metal tone
//             const float cabHpFreq = 60.0f;
//             const float hpCoeff = 1.0f - std::exp(-4.0f * static_cast<float>(pi) * cabHpFreq / sr);
//             s.cabHighPass.reset();
//             auto tempState = s.cabHighPass;
//             tempState.x2 = tempState.x1 = tempState.y2 = tempState.y1 = 0.0f;
//             const float hpResult =
//                 (1.0f - std::exp(-4.0f * static_cast<float>(pi) * cabHpFreq / sr)) * value - std::exp(-2.0f * static_cast<float>(pi) * cabHpFreq / sr) * tempState.y1;
//             s.cabHighPass.x2 = tempState.x1;
//             tempState.x1 = value;
//             tempState.y2 = tempState.y1;
//             s.cabHighPass.x1 = value;
//             tempState.y1 = hpResult;
//             value = hpResult;

//             // Low-pass for high-end damping (speaker breakup + proximity effect)
//             const float cabLpFreq = 8500.0f;
//             const float lpCoeff = 1.0f - std::exp(-4.0f * static_cast<float>(pi) * cabLpFreq / sr);
//             s.cabLowPass.reset();
//             auto lpState = s.cabLowPass;
//             lpState.x2 = lpState.x1 = lpState.y2 = lpState.y1 = 0.0f;
//             const float lpResult =
//                 (1.0f - std::exp(-4.0f * static_cast<float>(pi) * cabLpFreq / sr)) * value - std::exp(-2.0f * static_cast<float>(pi) * cabLpFreq / sr) * lpState.y1;
//             s.cabLowPass.x2 = lpState.x1;
//             lpState.x1 = value;
//             lpState.y2 = lpState.y1;
//             s.cabLowPass.x1 = value;
//             lpState.y1 = lpResult;
//             value = lpResult;

//             // Apply meat-dependent EQ shaping for tonal balance
//             const float lowCut = 75.0f - 30.0f * meatTarget;
//             const float highCut = 9500.0f + 1000.0f * meatTarget;

//             // Additional HPF for tighter low-end with higher meat
//             s.cabHighPass.reset();
//             auto tempHP = s.cabHighPass;
//             float hpOut = value;
//             for (float f : {lowCut, lowCut * 0.8f})
//             {
//                 const float coeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * f / sr);
//                 tempHP.x2 = tempHP.x1;
//                 tempHP.x1 = hpOut;
//                 tempHP.y2 = tempHP.y1;
//                 hpOut = (1.0f + coeff) * hpOut - 2.0f * coeff * tempHP.y1 - coeff * tempHP.y2;
//             }

//             // Additional LPF for controlled high-end with higher meat
//             auto tempLP = s.cabLowPass;
//             float lpOut = hpOut;
//             for (float f : {highCut, highCut * 1.2f})
//             {
//                 const float coeff = 1.0f - std::exp(-2.0f * static_cast<float>(pi) * f / sr);
//                 tempLP.x2 = tempLP.x1;
//                 tempLP.x1 = lpOut;
//                 tempLP.y2 = tempLP.y1;
//                 lpOut = (1.0f + coeff) * lpOut - 2.0f * coeff * tempLP.y1 - coeff * tempLP.y2;
//             }

//             value = lpOut;

//             samples[sample] = value;
//         }
//     }

//     juce::dsp::AudioBlock<float> outputBlock(buffer);
//     oversampling.processSamplesDown(outputBlock);

//     for (int ch = 0; ch < numChannels; ++ch)
//     {
//         auto *samples = buffer.getWritePointer(ch);
//         auto &state = channel[static_cast<size_t>(ch)];
//         for (int i = 0; i < n; ++i)
//         {
//             float value = state.toneScoop.process(samples[i]);
//             value = state.toneThump.process(value);
//             value = state.tonePresence.process(value);

//             // The bundled Megabite IR and custom IRs replace the algorithmic cab.
//             // Only cab bypass mode returns the post-EQ preamp directly.

//             samples[i] = value;
//         }
//     }

//     if (cabConvolutionEnabled)
//     {
//         juce::dsp::AudioBlock<float> block(buffer);
//         juce::dsp::ProcessContextReplacing<float> context(block);
//         cabinetConvolution.process(context);
//     }

//     for (int i = 0; i < n; ++i)
//     {
//         const float outputGain = outputGainSmoother.getNextValue();
//         for (int ch = 0; ch < numChannels; ++ch)
//             buffer.getWritePointer(ch)[i] *= outputGain;
//     }

//     for (int ch = numChannels; ch < getTotalNumOutputChannels(); ++ch)
//         buffer.clear(ch, 0, n);
// }

// void KottfarsAudioProcessor::getStateInformation(juce::MemoryBlock &destData)
// {
//     auto state = parameters.copyState();
//     std::unique_ptr<juce::XmlElement> xml(state.createXml());
//     copyXmlToBinary(*xml, destData);
// }

// void KottfarsAudioProcessor::setStateInformation(const void *data, int sizeInBytes)
// {
//     std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
//     if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
//         parameters.replaceState(juce::ValueTree::fromXml(*xml));
// }

// juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
// {
//     return new KottfarsAudioProcessor();
// }
