// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "diapason/analyzer.h"
#include "diapason/strobe.h"

#include <atomic>
#include <mutex>

// The tuner passes audio through untouched. The audio thread only mixes to mono and writes into a
// lock-free FIFO; an analysis thread feeds the measurement core and publishes the latest frame.
class DiapasonProcessor : public juce::AudioProcessor
{
public:
    DiapasonProcessor();
    ~DiapasonProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Latest published frame, for the editor. Returns false if nothing new since `seenSequence`.
    bool latestFrame (diapason::Frame& out, std::uint64_t& seenSequence) const;
    // Latest strobe phases, for the editor. Returns false if nothing new since `seenSequence`.
    bool latestStrobe (diapason::StrobeState& out, std::uint64_t& seenSequence) const;
    // Samples dropped because the analysis thread fell behind (shown, never hidden), since the
    // plugin was loaded: the count never goes back.
    std::uint64_t droppedSamples() const { return dropped_.load(); }
    double analysisSampleRate() const { return analysisRate_.load(); }

    juce::AudioProcessorValueTreeState parameters;

private:
    class AnalysisThread;

    static BusesProperties buses();

    juce::AbstractFifo fifo_ { 1 };
    std::vector<float> fifoData_;
    std::vector<float> mono_;
    std::atomic<std::uint64_t> dropped_ { 0 };
    std::atomic<double> analysisRate_ { 0.0 };
    double sampleRate_ = 0.0;

    mutable std::mutex frameMutex_;
    diapason::Frame published_;
    std::uint64_t sequence_ = 0;
    diapason::StrobeState strobePublished_;
    std::uint64_t strobeSequence_ = 0;

    std::unique_ptr<AnalysisThread> thread_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DiapasonProcessor)
};
