#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "../ui/QuestUI.h"

class ChordQuestEditor : public juce::AudioProcessorEditor,
                         private juce::Timer,
                         private cq::UIHost
{
public:
    static constexpr int kZoom = 2; // 360x210 pixel art -> 720x420 window (Cthulhu-like size)

    explicit ChordQuestEditor (ChordQuestProcessor&);
    ~ChordQuestEditor() override;

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    void timerCallback() override { repaint(); }

    // cq::UIHost
    float getParam (int index) const override;
    void setParam (int index, float plainValue) override;
    void beginGesture (int index) override;
    void endGesture (int index) override;
    cq::Chord getSlotChord (int pc) const override;
    void setSlotChord (int pc, const cq::Chord& c) override;
    void setLearnSlot (int slot) override;
    int getLearnSlot() const override;
    uint32_t getActiveSlots() const override;
    int getArpStep() const override;
    int getLastTrigger() const override;
    int getHeldNotes() const override;
    double getBpm() const override;

    // Map from the editor's own size so the hit-test always matches what is drawn.
    int px (const juce::MouseEvent& e) const { return (int) std::floor (e.position.x * (float) cq::QuestUI::kWidth / (float) juce::jmax (1, getWidth())); }
    int py (const juce::MouseEvent& e) const { return (int) std::floor (e.position.y * (float) cq::QuestUI::kHeight / (float) juce::jmax (1, getHeight())); }

    ChordQuestProcessor& proc;
    cq::QuestUI ui;
    juce::Image image { juce::Image::ARGB, cq::QuestUI::kWidth, cq::QuestUI::kHeight, true };
    std::array<bool, cq::NumParams> inGesture {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordQuestEditor)
};
