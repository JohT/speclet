/*
  ==============================================================================
  This file is part of the VST spectrum analyzer plugin "speclet" (working title)
  Copyright 2011 by Johannes Troppacher
	------------------------------------------------------------------------------
  This file may use parts of the JUCE library - "Jules' Utility Class Extensions"
  Copyright 2004-6 by Raw Material Software ltd.
	------------------------------------------------------------------------------
  This file may use parts of the fftw library
  Copyright 2003 Matteo Frigo, Copyright 2003 Massachusetts Institute of Technology
	------------------------------------------------------------------------------
  This file may use parts of the wave++ library
  Copyright 1999 by S. E. Ferrando, L. A. Kolasa and N. Kovacevic
  ==============================================================================
*/
#pragma once

#include "dsp/DspThread.h"
#include "dsp/SignalGenerator.h"
#include "parameter/SpecletParameters.h"
#include <atomic>
#include <juce_core/juce_core.h>
#include <memory>
#include <vector>



//==============================================================================
class SpecletAudioProcessor : public juce::AudioProcessor, public juce::AudioProcessorValueTreeState::Listener
{
public:
    //==============================================================================
    SpecletAudioProcessor();
    ~SpecletAudioProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    auto isBusesLayoutSupported(const BusesLayout &layouts) const -> bool override;

    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;

    //==============================================================================
    auto createEditor() -> juce::AudioProcessorEditor * override;
    auto hasEditor() const -> bool override;

    //==============================================================================
    auto getName() const -> const juce::String override;

    auto acceptsMidi() const -> bool override;
    auto producesMidi() const -> bool override;
    auto isMidiEffect() const -> bool override;
    auto getTailLengthSeconds() const -> double override;

    //==============================================================================
    auto getNumPrograms() -> int override;
    auto getCurrentProgram() -> int override;
    void setCurrentProgram(int index) override;
    auto getProgramName(int index) -> const juce::String override;
    void changeProgramName(int index, const juce::String &newName) override;

    //==============================================================================
    //these methods are called, when parameter changes were recognised
    void parameterChanged (const juce::String& parameterID, float newValue) override;
    //==============================================================================
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;
    //==============================================================================
    void updateTransformation();
    void updateSignalGenerator();
    //==============================================================================
    // these are used to persist the UI's size - the values are stored along with the
    // filter's other parameters, and the UI component will update them when it gets
    // resized.
    int lastUIWidth = 800; //NOLINT(readability-magic-numbers)
    int lastUIHeight = 360;//NOLINT(readability-magic-numbers)
    //==============================================================================

    auto getSpecletParameters() -> SpecletParameters & { return parameters; }
    auto getTransformationFactory() -> TransformationFactory & { return transformationFactory; }

private:
    SpecletParameters parameters;

    std::atomic<int> parameterRouting;
    std::atomic<int> droppedInputSamples{0};
    SignalGenerator signalGenerator = SignalGenerator();

    juce::AbstractFifo inputFifo{1}; // Placeholder, the real size is set in prepareToPlay.
    std::vector<float> inputCircularBuffer;
    TransformationFactory transformationFactory; // Declared before dspThread, which uses it.
    std::unique_ptr<DspThread> dspThread;

    //==============================================================================
    auto getSampleFromRouting(const float *inL, const float *inR) -> float;

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpecletAudioProcessor)
};
