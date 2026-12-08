#include "PluginEditor.h"

#include <cstring>

ChordQuestEditor::ChordQuestEditor (ChordQuestProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setOpaque (true);
    setResizable (false, false);
    setSize (cq::QuestUI::kWidth * kZoom, cq::QuestUI::kHeight * kZoom);
    startTimerHz (30);
}

ChordQuestEditor::~ChordQuestEditor()
{
    stopTimer();
    for (int k = 0; k < cq::NumParams; ++k)
        if (inGesture[(size_t) k]) proc.param (k)->endChangeGesture();
}

void ChordQuestEditor::paint (juce::Graphics& g)
{
    ui.render (*this);

    {
        const auto& cv = ui.canvas();
        juce::Image::BitmapData bd (image, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < cv.h(); ++y)
        {
            auto* line = bd.getLinePointer (y);
            const uint32_t* src = cv.data() + (size_t) y * (size_t) cv.w();
            if (bd.pixelStride == 4)
            {
                std::memcpy (line, src, (size_t) cv.w() * 4);
            }
            else
            {
                for (int x = 0; x < cv.w(); ++x)
                    bd.setPixelColour (x, y, juce::Colour (src[x]));
            }
        }
    }

    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality); // nearest neighbour: crisp pixels
    g.drawImage (image, 0, 0, getWidth(), getHeight(), 0, 0, image.getWidth(), image.getHeight());
}

void ChordQuestEditor::mouseMove (const juce::MouseEvent& e)        { ui.mouseMove (px (e), py (e)); }
void ChordQuestEditor::mouseDown (const juce::MouseEvent& e)        { ui.mouseDown (*this, px (e), py (e)); repaint(); }
void ChordQuestEditor::mouseDrag (const juce::MouseEvent& e)        { ui.mouseDrag (*this, px (e), py (e)); repaint(); }
void ChordQuestEditor::mouseUp (const juce::MouseEvent& e)          { ui.mouseUp (*this, px (e), py (e)); repaint(); }
void ChordQuestEditor::mouseDoubleClick (const juce::MouseEvent& e) { ui.mouseDoubleClick (*this, px (e), py (e)); repaint(); }
void ChordQuestEditor::mouseExit (const juce::MouseEvent&)          { ui.mouseExit(); }

void ChordQuestEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const float delta = std::abs (w.deltaY) > std::abs (w.deltaX) ? w.deltaY : -w.deltaX;
    ui.mouseWheel (*this, px (e), py (e), w.isReversed ? -delta : delta);
    repaint();
}

//==============================================================================
float ChordQuestEditor::getParam (int index) const { return proc.getPlain (index); }

void ChordQuestEditor::setParam (int index, float plainValue)
{
    auto* p = proc.param (index);
    const float norm = p->convertTo0to1 (plainValue);
    if (inGesture[(size_t) index])
    {
        p->setValueNotifyingHost (norm);
    }
    else
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (norm);
        p->endChangeGesture();
    }
}

void ChordQuestEditor::beginGesture (int index)
{
    if (! inGesture[(size_t) index]) { inGesture[(size_t) index] = true; proc.param (index)->beginChangeGesture(); }
}

void ChordQuestEditor::endGesture (int index)
{
    if (inGesture[(size_t) index]) { inGesture[(size_t) index] = false; proc.param (index)->endChangeGesture(); }
}

cq::Chord ChordQuestEditor::getSlotChord (int pc) const        { return proc.getSlotChord (pc); }
void ChordQuestEditor::setSlotChord (int pc, const cq::Chord& c) { proc.setSlotChord (pc, c); }
void ChordQuestEditor::setLearnSlot (int slot)                  { proc.engine.learnSlot.store (slot); }
int ChordQuestEditor::getLearnSlot() const                      { return proc.engine.learnSlot.load(); }
uint32_t ChordQuestEditor::getActiveSlots() const               { return proc.engine.activeSlotMask.load(); }
int ChordQuestEditor::getArpStep() const                        { return proc.engine.arpStepIndex.load(); }
int ChordQuestEditor::getLastTrigger() const                    { return proc.engine.lastTrigger.load(); }
int ChordQuestEditor::getHeldNotes() const                      { return proc.engine.heldNoteCount.load(); }
double ChordQuestEditor::getBpm() const                         { return proc.getBpm(); }
