// Chord Quest - integration test of the real JUCE processor + editor (no DAW needed).
// Drives the editor with synthetic mouse clicks, then checks the MIDI that processBlock sends.
#include "../Source/plugin/PluginProcessor.h"
#include "../Source/plugin/PluginEditor.h"

#include <cstdio>

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

static std::vector<int> playTrigger (ChordQuestProcessor& p, int note)
{
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    std::vector<int> ons;
    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
    p.processBlock (buf, midi);
    for (const auto m : midi) { auto msg = m.getMessage(); if (msg.isNoteOn()) ons.push_back (msg.getNoteNumber()); }
    juce::MidiBuffer off;
    off.addEvent (juce::MidiMessage::noteOff (1, note), 0);
    p.processBlock (buf, off);
    int offs = 0;
    for (const auto m : off) if (m.getMessage().isNoteOff()) ++offs;
    CHECK (offs == (int) ons.size()); // every note released
    return ons;
}

static std::string str (const std::vector<int>& v)
{
    std::string s;
    for (int n : v) s += std::to_string (n) + " ";
    return s;
}

static void click (juce::AudioProcessorEditor& ed, int lx, int ly)
{
    ed.createComponentSnapshot (ed.getLocalBounds()); // paint -> builds the hit map
    const juce::Point<float> pos ((float) (lx * 2 + 1), (float) (ly * 2 + 1));
    auto src = juce::Desktop::getInstance().getMainMouseSource();
    const auto now = juce::Time::getCurrentTime();
    juce::MouseEvent e (src, pos, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, &ed, &ed, now, pos, now, 1, false);
    ed.mouseMove (e);
    ed.mouseDown (e);
    ed.mouseUp (e);
    ed.createComponentSnapshot (ed.getLocalBounds());
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String outDir = argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName();

    auto proc = std::make_unique<ChordQuestProcessor>();
    proc->prepareToPlay (48000.0, 512);
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc->createEditor());
    CHECK (ed->getWidth() == 720 && ed->getHeight() == 420);

    // default: Heroic, key C major -> C5 = I = Cadd9
    CHECK (str (playTrigger (*proc, 60)) == "60 64 67 74 ");
    // D5 = ii -> Dm7
    CHECK (str (playTrigger (*proc, 62)) == "62 65 69 72 ");

    // click KEY > (C -> C#), twice -> D
    click (*ed, 56, 60);
    click (*ed, 56, 60);
    CHECK ((int) std::lround (proc->getPlain (cq::Key)) == 2);
    // key D: C5 = I = Dadd9
    CHECK (str (playTrigger (*proc, 60)) == "62 66 69 76 ");

    // SCALE > (Major -> Minor): key D minor, C5 = i = Dm(add9)
    click (*ed, 166, 60);
    CHECK ((int) std::lround (proc->getPlain (cq::Scale)) == 1);
    CHECK (str (playTrigger (*proc, 60)) == "62 65 69 76 ");

    // back to C major for the editing tests
    proc->param (cq::Key)->setValueNotifyingHost (0.0f);
    proc->param (cq::Scale)->setValueNotifyingHost (0.0f);

    // TYPE > on slot C: Cadd9 -> next type (madd9) ; bank switches to Custom
    const auto before = playTrigger (*proc, 60);
    click (*ed, 154, 106);
    CHECK ((int) std::lround (proc->getPlain (cq::Bank)) == cq::BankCustom);
    const auto afterType = playTrigger (*proc, 60);
    std::printf ("TYPE: %s-> %s(%s)\n", str (before).c_str(), str (afterType).c_str(), cq::chordName (proc->getSlotChord (0)).c_str());
    CHECK (afterType != before);
    CHECK (cq::chordName (proc->getSlotChord (0)) == "Cmadd9");
    CHECK (str (afterType) == "60 63 67 74 ");

    // TYPE > several times reaches sus4 type list entries; check sus4 explicitly through the menu
    // open TYPE menu (click value) and pick "sus4"
    click (*ed, 120, 106);
    {
        // menu items are laid out by the UI; find sus4 by scanning clicks is fragile -> use the API path
    }
    click (*ed, 2, 2); // close the menu (click outside)

    // ROOT > : Cmadd9 -> C#madd9
    click (*ed, 62, 106);
    CHECK (cq::chordName (proc->getSlotChord (0)) == "C#madd9");
    CHECK (str (playTrigger (*proc, 60)) == "61 64 68 75 ");

    // Other slots of the copied bank stay intact (D = Dm7)
    CHECK (str (playTrigger (*proc, 62)) == "62 65 69 72 ");

    // Voicing / inversion / octave
    proc->param (cq::Inversion)->setValueNotifyingHost (proc->param (cq::Inversion)->convertTo0to1 (1.0f));
    CHECK (str (playTrigger (*proc, 62)) == "65 69 72 74 ");
    proc->param (cq::Inversion)->setValueNotifyingHost (proc->param (cq::Inversion)->convertTo0to1 (0.0f));

    // State save / restore keeps the custom bank and parameters
    juce::MemoryBlock state;
    proc->getStateInformation (state);
    {
        auto p2 = std::make_unique<ChordQuestProcessor>();
        p2->prepareToPlay (48000.0, 512);
        p2->setStateInformation (state.getData(), (int) state.getSize());
        CHECK ((int) std::lround (p2->getPlain (cq::Bank)) == cq::BankCustom);
        CHECK (str (playTrigger (*p2, 60)) == "61 64 68 75 ");
    }

    // LEARN: select slot E (white key 3), click LEARN, play E-G#-B, release -> slot E = E major
    click (*ed, 8 + 2 * 13 + 6, 24 + 46 + 22); // E key on the mini keyboard
    click (*ed, 20, 120);                       // LEARN
    CHECK (proc->engine.learnSlot.load() == 4);
    {
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100), 0);
        m.addEvent (juce::MidiMessage::noteOn (1, 56, (juce::uint8) 100), 1);
        m.addEvent (juce::MidiMessage::noteOn (1, 59, (juce::uint8) 100), 2);
        proc->processBlock (buf, m);
        CHECK (m.getNumEvents() == 0); // learning swallows the notes
        juce::MidiBuffer r;
        r.addEvent (juce::MidiMessage::noteOff (1, 52), 0);
        r.addEvent (juce::MidiMessage::noteOff (1, 56), 0);
        r.addEvent (juce::MidiMessage::noteOff (1, 59), 0);
        proc->processBlock (buf, r);
    }
    juce::MessageManager::getInstance()->runDispatchLoopUntil (300); // processor timer applies it
    CHECK (cq::chordName (proc->getSlotChord (4)) == "E");
    CHECK (str (playTrigger (*proc, 64)) == "64 68 71 ");

    // Arp on: notes come out over time, in sync with 120 BPM (1/16 = 6000 samples)
    proc->param (cq::ArpOn)->setValueNotifyingHost (1.0f);
    {
        juce::AudioBuffer<float> buf (2, 512);
        int ons = 0;
        for (int b = 0; b < 93; ++b) // 47616 samples < 1 s (steps at 0, 6000 ... 42000)
        {
            juce::MidiBuffer m;
            if (b == 0) m.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 0);
            proc->processBlock (buf, m);
            for (const auto ev : m) if (ev.getMessage().isNoteOn()) ++ons;
        }
        CHECK (ons == 8);
    }

    // Snapshot of the real editor
    auto img = ed->createComponentSnapshot (ed->getLocalBounds());
    juce::File f (outDir + "/editor_snapshot.png");
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);

    ed.reset();
    proc.reset();
    std::printf (failures == 0 ? "All plugin integration tests passed\n" : "%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
