// Chord Quest - music theory helpers: scales, chord qualities, chord banks, naming.
#pragma once

#include <array>
#include <string>
#include <vector>

namespace cq
{

constexpr int kMaxChordNotes = 8;

// A chord stored as semitone offsets relative to the C of the trigger note's octave.
// Example: slot D holding Dm7 => {2, 5, 9, 12}.
struct Chord
{
    int n = 0;
    std::array<int, kMaxChordNotes> notes {};

    void clear() { n = 0; }
    void add (int semis) { if (n < kMaxChordNotes) notes[(size_t) n++] = semis; }
    bool operator== (const Chord& o) const;
    void sort();
};

struct ChordQuality
{
    const char* name;           // suffix, e.g. "m7"
    std::vector<int> intervals; // from root
};

const std::vector<ChordQuality>& chordQualities();

using CustomBank = std::array<Chord, 12>;

const char* pitchClassName (int pc);           // C, C#, D, Eb ...
std::string noteName (int midiNote);           // C5 style (FL Studio: middle C = C5)

int scaleSize (int scaleIndex);                // always 7 for now
const int* scaleIntervals (int scaleIndex);
bool inScale (int pc, int key, int scaleIndex);
int scaleStep (int pitch, int steps, int key, int scaleIndex); // move a pitch by N scale degrees

// The chord a slot (pitch class 0..11) produces for the given bank / key / scale.
Chord slotChord (int bank, int key, int scaleIndex, int slotPc, const CustomBank& custom);

// Degree label of a key slot for the current bank ("I", "ii", "bVII" ...), empty for Custom.
std::string slotDegreeLabel (int bank, int key, int scaleIndex, int slotPc, const CustomBank& custom);
std::string degreeLabel (const Chord& c, int key);  // same, for any chord
int whiteKeyDegree (int pc); // 0..6 for white keys, -1 for black keys

// Build a chord from root pitch class and quality index (used by the slot editor).
Chord makeChord (int rootPc, int qualityIndex);

// Absolute MIDI notes for a trigger, after octave / inversion / voicing.
std::vector<int> renderChord (const Chord& c, int triggerNote, int octaveShift, int inversion, int voicing);

// Smooth voice leading: the inversion of 'chord' that moves the least from 'prev'.
std::vector<int> voiceLead (const std::vector<int>& chord, const std::vector<int>& prev);

// "Cmaj7", "D/F#", "Am9" ... or "?" for unknown shapes.
std::string chordName (const Chord& c);
// Root pitch class and quality index if recognised (returns false otherwise).
bool analyseChord (const Chord& c, int& rootPc, int& qualityIndex, int& bassPc);

// Spelling that follows the key: "E" major -> E G# B, "Ab" -> Ab C Eb, "D/F#" ...
std::string spellNote (int pc, int key);
std::string chordNameInKey (const Chord& c, int key);
std::vector<std::string> chordTonesInKey (const Chord& c, int key);

CustomBank defaultCustomBank();

} // namespace cq
