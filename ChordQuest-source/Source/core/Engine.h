// Chord Quest - the MIDI engine (framework independent, real-time safe after prepare()).
//
// Trigger notes come in (from FL Studio's piano roll / a keyboard), each trigger is replaced
// by the chord mapped to its key, optionally fed into the arpeggiator, and the resulting notes
// are sent out as MIDI to whatever instrument listens on the plugin's MIDI output port.
#pragma once

#include "Params.h"
#include "Theory.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace cq
{

struct MidiEvent
{
    int time = 0;                // sample offset inside the block
    uint8_t data[3] { 0, 0, 0 };
    int size = 3;

    bool isNoteOn() const  { return (data[0] & 0xF0) == 0x90 && data[2] > 0; }
    bool isNoteOff() const { return (data[0] & 0xF0) == 0x80 || ((data[0] & 0xF0) == 0x90 && data[2] == 0); }
    int channel() const    { return data[0] & 0x0F; }
    int note() const       { return data[1]; }
    int velocity() const   { return data[2]; }

    static MidiEvent noteOn (int t, int ch, int note, int vel)
    { MidiEvent e; e.time = t; e.data[0] = (uint8_t) (0x90 | (ch & 15)); e.data[1] = (uint8_t) note; e.data[2] = (uint8_t) vel; return e; }
    static MidiEvent noteOff (int t, int ch, int note)
    { MidiEvent e; e.time = t; e.data[0] = (uint8_t) (0x80 | (ch & 15)); e.data[1] = (uint8_t) note; e.data[2] = 0; return e; }
};

struct Transport
{
    bool playing = false;
    bool hasPpq = false;
    double ppq = 0.0;     // position at block start (quarter notes)
    double bpm = 120.0;
};

// One step of an RPG melody pattern. "tone" indexes the held chord tones (wrapping over
// octaves), "scl" moves by scale degrees (passing tones), "chrom" by semitones.
struct PatternStep
{
    int tone = 0;
    int oct = 0;
    int scl = 0;
    int chrom = 0;
    int len = 1;      // in arp steps
    int vel = 100;    // percent of the played velocity
    bool rest = false;
};

const std::vector<PatternStep>& rpgPattern (int arpMode);   // empty for classic modes
const char* arpModeFlavour (int arpMode);                    // flavour text for the UI

// Pitch preview of a mode on a given chord (for the UI melody display). Fills one pitch per
// arp step (-1 = rest, -2 = held) for up to maxSteps steps.
std::vector<int> previewArp (int arpMode, const std::vector<int>& chordNotes, int octaves,
                             int key, int scaleIndex, int maxSteps);

class Engine
{
public:
    Engine();

    void prepare (double sampleRate);
    void reset();

    void setCustomBank (const CustomBank& b) { custom = b; }

    // Process one block. 'out' is cleared and filled (sorted by time).
    void process (const std::vector<MidiEvent>& in, std::vector<MidiEvent>& out,
                  int numSamples, const Transport& transport, const ParamValues& params);

    // ---- UI <-> audio communication (lock free) ----
    std::atomic<int> learnSlot { -1 };          // UI arms learn on a slot (0..11), -1 = off
    std::atomic<bool> learnedReady { false };   // engine -> UI: a chord was captured
    std::array<std::atomic<int>, kMaxChordNotes> learnedNotes {};
    std::atomic<int> learnedCount { 0 };
    std::atomic<int> learnedForSlot { -1 };

    std::atomic<uint32_t> activeSlotMask { 0 }; // which key slots are currently triggered
    std::atomic<int> arpStepIndex { -1 };       // current arp step (for the UI), -1 = idle
    std::atomic<int> heldNoteCount { 0 };
    std::atomic<int> lastTrigger { -1 };

private:
    struct Pending { int64_t time; MidiEvent ev; int trigger; };
    struct ArpOff { double ppq; int note; int ch; };

    void handleTrigger (const MidiEvent& e, int64_t absTime, const ParamValues& p, std::vector<MidiEvent>& out);
    void releaseTrigger (int trigger, int ch, int time, const ParamValues& p, std::vector<MidiEvent>& out);
    void handleLearn (const MidiEvent& e);

    void outNoteOn (int time, int ch, int note, int vel, std::vector<MidiEvent>& out);
    void outNoteOff (int time, int ch, int note, std::vector<MidiEvent>& out);
    void allOutNotesOff (int time, std::vector<MidiEvent>& out);

    // arp input (chord tones or raw notes)
    void arpNoteOn (int note, int vel, int ch, double ppqNow);
    void arpNoteOff (int note);
    void arpAllOff (int time, std::vector<MidiEvent>& out);
    std::vector<int> sortedHeld() const;
    void stepNotes (int step, const ParamValues& p, std::vector<int>& pitches, int& lenSteps, int& velOut);

    double sampleRate = 44100.0;
    int64_t sampleClock = 0;
    CustomBank custom;

    // chord stage: what each trigger note produced
    std::array<std::vector<int>, 128> triggerNotes;
    std::array<int, 128> triggerChannel {};
    std::array<bool, 128> triggerActive {};
    std::array<bool, 128> triggerToArp {};
    std::array<int, 12> slotHeld {};
    double blockPpqStart = 0.0;
    double blockPpqPerSample = 0.0;
    std::array<int, 128> outRef {};             // output reference counts
    std::vector<Pending> pending;               // strummed notes not yet sent
    std::vector<int> lastChord;                 // for Smooth voicing

    // learn
    std::array<bool, 128> learnHeld {};
    std::vector<int> learnMax;
    int learnHeldCount = 0;

    // arp
    std::array<int, 128> arpRef {};
    std::array<int, 128> arpVel {};
    std::array<int, 128> arpOrder {};
    int arpOrderCounter = 0;
    int arpChannel = 0;
    bool arpRunning = false;
    double arpNextBase = 0.0;   // unswung ppq of next step
    int arpStep = 0;
    double internalPpq = 0.0;
    double lastPpqEnd = -1.0;
    bool wasPlaying = false;
    std::vector<ArpOff> arpOffs;
    std::array<int, 128> arpOutRef {};
    uint32_t rng = 0x12345678u;
    int lastRandomIndex = -1;
    bool prevArpOn = false;
    bool prevChordOn = true;
};

} // namespace cq
