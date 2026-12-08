#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "../core/Engine.h"

class ChordQuestProcessor : public juce::AudioProcessor,
                            private juce::Timer
{
public:
    ChordQuestProcessor();
    ~ChordQuestProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- used by the editor (message thread) ----
    juce::AudioProcessorValueTreeState apvts;
    cq::Engine engine;

    float getPlain (int index) const { return raw[(size_t) index]->load(); }
    juce::RangedAudioParameter* param (int index) const { return params[(size_t) index]; }

    cq::Chord getSlotChord (int pc) const;
    void setSlotChord (int pc, const cq::Chord& c);
    double getBpm() const { return bpm.load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override; // picks up chords captured by LEARN
    void setParamFromMessageThread (int index, float plain);

    std::array<std::atomic<float>*, cq::NumParams> raw {};
    std::array<juce::RangedAudioParameter*, cq::NumParams> params {};

    mutable juce::SpinLock customLock;
    cq::CustomBank custom;
    std::atomic<int> customVersion { 1 };
    int engineCustomVersion = 0;

    std::atomic<double> bpm { 120.0 };
    std::vector<cq::MidiEvent> inEvents, outEvents;
    juce::MidiBuffer passThrough;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordQuestProcessor)
};
