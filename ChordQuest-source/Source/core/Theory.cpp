#include "Theory.h"
#include "Params.h"

#include <algorithm>
#include <cctype>

namespace cq
{

bool Chord::operator== (const Chord& o) const
{
    if (n != o.n) return false;
    for (int k = 0; k < n; ++k)
        if (notes[(size_t) k] != o.notes[(size_t) k]) return false;
    return true;
}

void Chord::sort()
{
    std::sort (notes.begin(), notes.begin() + n);
}

const std::vector<ChordQuality>& chordQualities()
{
    static const std::vector<ChordQuality> q {
        { "",       { 0, 4, 7 } },
        { "m",      { 0, 3, 7 } },
        { "dim",    { 0, 3, 6 } },
        { "aug",    { 0, 4, 8 } },
        { "sus2",   { 0, 2, 7 } },
        { "sus4",   { 0, 5, 7 } },
        { "5",      { 0, 7 } },
        { "6",      { 0, 4, 7, 9 } },
        { "m6",     { 0, 3, 7, 9 } },
        { "7",      { 0, 4, 7, 10 } },
        { "maj7",   { 0, 4, 7, 11 } },
        { "m7",     { 0, 3, 7, 10 } },
        { "m7b5",   { 0, 3, 6, 10 } },
        { "dim7",   { 0, 3, 6, 9 } },
        { "mMaj7",  { 0, 3, 7, 11 } },
        { "7sus4",  { 0, 5, 7, 10 } },
        { "add9",   { 0, 4, 7, 14 } },
        { "madd9",  { 0, 3, 7, 14 } },
        { "6/9",    { 0, 4, 7, 9, 14 } },
        { "9",      { 0, 4, 7, 10, 14 } },
        { "maj9",   { 0, 4, 7, 11, 14 } },
        { "m9",     { 0, 3, 7, 10, 14 } },
        { "7b9",    { 0, 4, 7, 10, 13 } },
        { "maj7#11",{ 0, 4, 7, 11, 18 } },
        { "m11",    { 0, 3, 7, 10, 14, 17 } },
        { "13",     { 0, 4, 7, 10, 14, 21 } },
        { "7#9",    { 0, 4, 7, 10, 15 } },
        { "sus24",  { 0, 2, 5, 7 } },
        { "add11",  { 0, 4, 7, 17 } },
        { "maj7#5", { 0, 4, 8, 11 } },
        { "susb2",  { 0, 1, 7 } },
        { "sus#4",  { 0, 6, 7 } },
        { "b5",     { 0, 4, 6 } },
        { "sus4b5", { 0, 5, 6 } },
        { "susb2b5",{ 0, 1, 6 } },
        { "sus#4#5",{ 0, 6, 8 } },
        { "7sus4b5",{ 0, 5, 6, 10 } },
        { "maj7sus4",{ 0, 5, 7, 11 } },
    };
    return q;
}

const char* pitchClassName (int pc)
{
    static const char* names[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return names[((pc % 12) + 12) % 12];
}

std::string noteName (int midiNote)
{
    return std::string (pitchClassName (midiNote)) + std::to_string (midiNote / 12);
}

static const int kScales[][7] = {
    { 0, 2, 4, 5, 7, 9, 11 }, // Major
    { 0, 2, 3, 5, 7, 8, 10 }, // Minor
    { 0, 2, 3, 5, 7, 9, 10 }, // Dorian
    { 0, 1, 3, 5, 7, 8, 10 }, // Phrygian
    { 0, 2, 4, 6, 7, 9, 11 }, // Lydian
    { 0, 2, 4, 5, 7, 9, 10 }, // Mixolydian
    { 0, 2, 3, 5, 7, 8, 11 }, // Harmonic minor
    { 0, 2, 3, 5, 7, 9, 11 }, // Melodic minor
};

int scaleSize (int) { return 7; }

const int* scaleIntervals (int scaleIndex)
{
    return kScales[std::clamp (scaleIndex, 0, kNumScales - 1)];
}

static int mod12 (int v) { return ((v % 12) + 12) % 12; }

bool inScale (int pc, int key, int scaleIndex)
{
    const int* s = scaleIntervals (scaleIndex);
    const int rel = mod12 (pc - key);
    for (int k = 0; k < 7; ++k)
        if (s[k] == rel) return true;
    return false;
}

int scaleStep (int pitch, int steps, int key, int scaleIndex)
{
    if (steps == 0) return pitch;
    // snap down to the scale first
    int p = pitch;
    for (int guard = 0; guard < 12 && ! inScale (mod12 (p), key, scaleIndex); ++guard)
        --p;
    const int dir = steps > 0 ? 1 : -1;
    for (int s = 0; s != steps; s += dir)
    {
        p += dir;
        for (int guard = 0; guard < 12 && ! inScale (mod12 (p), key, scaleIndex); ++guard)
            p += dir;
    }
    return p;
}

//==============================================================================
// Chord banks.
//
// Mapping (like most chord plugins): the WHITE keys play the 7 degrees of the chosen
// KEY + SCALE (C = I, D = ii, E = iii ...), the BLACK keys play borrowed chords
// (C# = bII, D# = bIII, F# = #IV, G# = bVI, A# = bVII, all relative to the KEY).
// A bank is a "colour": how each degree is voiced + which borrowed chords it uses.
// Changing KEY or SCALE therefore changes every chord, in every bank.

enum Colour : int { T, S7, S9, A9, S2, S4, S47, S6, S11, OCT, PWR };

// scale-degree offsets (in scale steps) for each colour
static const std::vector<int>& colourSteps (int colour)
{
    static const std::vector<std::vector<int>> steps {
        { 0, 2, 4 },          // T    triad
        { 0, 2, 4, 6 },       // S7   seventh
        { 0, 2, 4, 6, 8 },    // S9   ninth
        { 0, 2, 4, 8 },       // A9   add9
        { 0, 1, 4 },          // S2   sus2
        { 0, 3, 4 },          // S4   sus4
        { 0, 3, 4, 6 },       // S47  7sus4
        { 0, 2, 4, 5 },       // S6   sixth
        { 0, 2, 4, 6, 10 },   // S11  eleventh
        { 0, 2, 4, 7 },       // OCT  triad + octave
        { 0, 4, 7 },          // PWR  power chord (root, fifth, octave)
    };
    return steps[(size_t) colour];
}

struct Borrowed { int bass; std::vector<int> intervals; }; // bass in semitones above the key

struct BankDef
{
    std::array<int, 7> degrees;       // colour per white key (degree I..VII)
    std::array<Borrowed, 5> borrowed; // C#, D#, F#, G#, A#
};

static const std::vector<int> MAJ { 0, 4, 7 }, MIN { 0, 3, 7 }, DIM { 0, 3, 6 }, AUG { 0, 4, 8 },
    MAJ7 { 0, 4, 7, 11 }, DOM7 { 0, 4, 7, 10 }, MIN7 { 0, 3, 7, 10 }, HDIM { 0, 3, 6, 10 },
    DIM7 { 0, 3, 6, 9 }, ADD9 { 0, 4, 7, 14 }, MAJ9 { 0, 4, 7, 11, 14 }, SIX9 { 0, 4, 7, 9, 14 },
    LYD { 0, 4, 7, 11, 18 }, SUS2 { 0, 2, 7 }, SUS47 { 0, 5, 7, 10 }, DOM9 { 0, 4, 7, 10, 14 },
    DOM13 { 0, 4, 7, 10, 14, 21 }, DOM7B9 { 0, 4, 7, 10, 13 }, MMAJ7 { 0, 3, 7, 11 },
    FIRSTINV { 0, 3, 8 };

static const BankDef& bankDef (int bank)
{
    static const BankDef defs[] = {
        // Scale Triads
        { { T, T, T, T, T, T, T },               { { { 1, MAJ }, { 3, MAJ }, { 6, DIM7 }, { 8, MAJ }, { 10, MAJ } } } },
        // Scale 7ths
        { { S7, S7, S7, S7, S7, S7, S7 },        { { { 1, MAJ7 }, { 3, MAJ7 }, { 6, DIM7 }, { 8, MAJ7 }, { 10, DOM7 } } } },
        // Scale 9ths
        { { S9, S9, S9, S9, S9, S9, S7 },        { { { 1, MAJ9 }, { 3, MAJ9 }, { 6, HDIM }, { 8, MAJ9 }, { 10, DOM9 } } } },
        // Heroic
        { { A9, S7, S7, S7, S47, S7, T },        { { { 1, MAJ7 }, { 3, ADD9 }, { 6, FIRSTINV }, { 8, MAJ7 }, { 10, ADD9 } } } },
        // Mystic Forest
        { { S9, A9, S9, S9, S2, S9, S7 },        { { { 1, MAJ9 }, { 3, SIX9 }, { 6, HDIM }, { 8, LYD }, { 10, SIX9 } } } },
        // Tavern
        { { OCT, T, T, OCT, OCT, T, T },         { { { 1, DIM7 }, { 3, MAJ }, { 6, FIRSTINV }, { 8, MAJ }, { 10, MAJ } } } },
        // Sorrow
        { { S9, S7, S7, S7, S7, S7, S7 },        { { { 1, MAJ7 }, { 3, MAJ7 }, { 6, DIM7 }, { 8, MAJ7 }, { 10, SUS47 } } } },
        // Final Dungeon
        { { S7, T, T, S7, S7, S7, S7 },          { { { 1, MAJ }, { 3, AUG }, { 6, DIM }, { 8, AUG }, { 10, DOM7B9 } } } },
        // Royal Castle
        { { OCT, S7, S7, A9, S4, S7, T },        { { { 1, MAJ7 }, { 3, MAJ7 }, { 6, DIM7 }, { 8, MAJ }, { 10, MAJ7 } } } },
        // Desert Ruins
        { { S9, T, T, S7, S7, S7, S7 },          { { { 1, MAJ7 }, { 3, AUG }, { 6, DIM }, { 8, MAJ7 }, { 10, MIN7 } } } },
        // Ice Kingdom
        { { S9, S2, A9, S2, S6, S9, S7 },        { { { 1, LYD }, { 3, SIX9 }, { 6, HDIM }, { 8, MAJ9 }, { 10, SUS2 } } } },
        // Haunted Manor
        { { T, S7, T, S6, S7, T, S7 },           { { { 1, AUG }, { 3, AUG }, { 6, DIM7 }, { 8, DOM7 }, { 10, MMAJ7 } } } },
        // Sky Temple
        { { S2, S11, S4, S2, S47, S11, S4 },     { { { 1, SIX9 }, { 3, SUS2 }, { 6, HDIM }, { 8, ADD9 }, { 10, SIX9 } } } },
        // Lo-Fi Inn
        { { S9, S9, S7, S9, S9, S9, S7 },        { { { 1, DOM13 }, { 3, MAJ7 }, { 6, HDIM }, { 8, MAJ7 }, { 10, DOM9 } } } },
    };
    return defs[std::clamp (bank, 0, (int) (sizeof (defs) / sizeof (defs[0])) - 1)];
}

int whiteKeyDegree (int pc)
{
    static const int deg[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
    return deg[mod12 (pc)];
}

static int blackKeyIndex (int pc)
{
    static const int idx[12] = { -1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1 };
    return idx[mod12 (pc)];
}

// Key offset kept between -5 and +6 so the 7 degrees rise from around the trigger note.
static int keyOffset (int key) { key = mod12 (key); return key > 6 ? key - 12 : key; }

Chord slotChord (int bank, int key, int scaleIndex, int slotPc, const CustomBank& custom)
{
    slotPc = mod12 (slotPc);
    if (bank == BankCustom)
        return custom[(size_t) slotPc];

    const BankDef& def = bankDef (bank);
    Chord c;
    const int deg = whiteKeyDegree (slotPc);
    if (deg >= 0)
    {
        const int* s = scaleIntervals (scaleIndex);
        const int root = keyOffset (key) + s[deg];
        for (int st : colourSteps (def.degrees[(size_t) deg]))
        {
            const int d = deg + st;
            const int semis = (def.degrees[(size_t) deg] == PWR)
                                  ? st // power chord uses semitones directly
                                  : s[d % 7] + 12 * (d / 7) - s[deg];
            c.add (root + semis);
        }
        return c;
    }

    const auto& b = def.borrowed[(size_t) blackKeyIndex (slotPc)];
    const int bass = keyOffset (key) + b.bass;
    for (int i : b.intervals) c.add (bass + i);
    return c;
}

std::string slotDegreeLabel (int bank, int key, int scaleIndex, int slotPc, const CustomBank& custom)
{
    // Roman numeral from the chord actually produced, relative to the key:
    // case = quality (ii, IV), o = diminished, + = augmented, 6 / 64 = inversion figures.
    return degreeLabel (slotChord (bank, key, scaleIndex, slotPc, custom), key);
}

std::string degreeLabel (const Chord& c, int key)
{
    static const char* roman[12] = { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
    int root = 0, qi = 0, bass = 0;
    if (! analyseChord (c, root, qi, bass)) return "";
    const auto& q = chordQualities()[(size_t) qi].intervals;
    const bool minor3 = std::find (q.begin(), q.end(), 3) != q.end();
    const bool dim5 = std::find (q.begin(), q.end(), 6) != q.end() && std::find (q.begin(), q.end(), 7) == q.end();
    const bool aug5 = std::find (q.begin(), q.end(), 8) != q.end() && std::find (q.begin(), q.end(), 7) == q.end()
                      && std::find (q.begin(), q.end(), 4) != q.end();
    std::string r = roman[mod12 (root - key)];
    if (minor3)
        for (auto& ch : r) if (ch != 'b' && ch != '#') ch = (char) std::tolower ((unsigned char) ch);
    if (dim5) r += "o";
    if (aug5) r += "+";
    const int bassIv = mod12 (bass - root);
    if (bassIv == 3 || bassIv == 4) r += "6";
    else if (bassIv == 7) r += "64";
    return r;
}

Chord makeChord (int rootPc, int qualityIndex)
{
    const auto& q = chordQualities();
    qualityIndex = std::clamp (qualityIndex, 0, (int) q.size() - 1);
    Chord c;
    for (int i : q[(size_t) qualityIndex].intervals)
        c.add (mod12 (rootPc) + i);
    return c;
}

std::vector<int> renderChord (const Chord& c, int triggerNote, int octaveShift, int inversion, int voicing)
{
    std::vector<int> out;
    const int base = triggerNote - mod12 (triggerNote) + 12 * octaveShift;
    for (int k = 0; k < c.n; ++k)
        out.push_back (base + c.notes[(size_t) k]);
    std::sort (out.begin(), out.end());
    out.erase (std::unique (out.begin(), out.end()), out.end());
    if (out.empty()) return out;

    for (int k = 0; k < inversion; ++k) { out.front() += 12; std::sort (out.begin(), out.end()); }
    for (int k = 0; k > inversion; --k) { out.back() -= 12;  std::sort (out.begin(), out.end()); }

    const int n = (int) out.size();
    switch (voicing)
    {
        case 1: // Open: lift the 2nd lowest voice an octave
            if (n >= 3) out[1] += 12;
            break;
        case 2: // Drop 2: drop the 2nd highest voice an octave
            if (n >= 3) out[(size_t) (n - 2)] -= 12;
            break;
        case 3: // Wide: bass an octave down, top an octave up
            out.front() -= 12;
            if (n >= 4) out.back() += 12;
            break;
        default: break; // Close
    }
    std::sort (out.begin(), out.end());
    out.erase (std::unique (out.begin(), out.end()), out.end());

    std::vector<int> clipped;
    for (int note : out)
        if (note >= 0 && note <= 127) clipped.push_back (note);
    return clipped;
}

std::vector<int> voiceLead (const std::vector<int>& chord, const std::vector<int>& prev)
{
    if (chord.empty() || prev.empty()) return chord;
    double prevMean = 0;
    for (int n : prev) prevMean += n;
    prevMean /= (double) prev.size();

    std::vector<int> best = chord;
    double bestCost = 1e9;
    for (int k = -6; k <= 6; ++k)
    {
        std::vector<int> cand = chord;
        for (int i = 0; i < k; ++i) { cand.front() += 12; std::sort (cand.begin(), cand.end()); }
        for (int i = 0; i > k; --i) { cand.back() -= 12;  std::sort (cand.begin(), cand.end()); }
        if (cand.front() < 0 || cand.back() > 127) continue;
        double cost = 0, mean = 0;
        for (int n : cand)
        {
            int dmin = 128;
            for (int p : prev) dmin = std::min (dmin, std::abs (n - p));
            cost += dmin;
            mean += n;
        }
        mean /= (double) cand.size();
        cost += 0.5 * std::abs (mean - prevMean); // stay in the same register
        if (cost < bestCost) { bestCost = cost; best = cand; }
    }
    return best;
}

bool analyseChord (const Chord& c, int& rootPc, int& qualityIndex, int& bassPc)
{
    if (c.n == 0) return false;
    int lowest = c.notes[0];
    for (int k = 1; k < c.n; ++k) lowest = std::min (lowest, c.notes[(size_t) k]);
    bassPc = mod12 (lowest);

    unsigned pcsMask = 0;
    for (int k = 0; k < c.n; ++k) pcsMask |= 1u << mod12 (c.notes[(size_t) k]);

    const auto& q = chordQualities();
    // try the bass first, then the other notes
    std::vector<int> candidates { bassPc };
    for (int k = 0; k < c.n; ++k)
    {
        const int pc = mod12 (c.notes[(size_t) k]);
        if (std::find (candidates.begin(), candidates.end(), pc) == candidates.end())
            candidates.push_back (pc);
    }

    for (int root : candidates)
    {
        for (size_t qi = 0; qi < q.size(); ++qi)
        {
            unsigned m = 0;
            for (int iv : q[qi].intervals) m |= 1u << mod12 (root + iv);
            if (m == pcsMask)
            {
                rootPc = root;
                qualityIndex = (int) qi;
                return true;
            }
        }
    }
    return false;
}

std::string chordName (const Chord& c)
{
    if (c.n == 0) return "---";
    int root = 0, qi = 0, bass = 0;
    if (! analyseChord (c, root, qi, bass))
    {
        // Fallback: a known chord plus one tension on top, e.g. "Cmaj7(b9)"
        if (c.n >= 4)
        {
            Chord sorted = c;
            sorted.sort();
            Chord base = sorted;
            base.n = sorted.n - 1;
            const int top = sorted.notes[(size_t) (sorted.n - 1)];
            int r = 0, q = 0, b = 0;
            if (analyseChord (base, r, q, b))
            {
                static const char* tension[] = { "", "b9", "9", "#9", "", "11", "#11", "", "b13", "13", "", "" };
                const char* t = tension[mod12 (top - r)];
                if (*t)
                {
                    std::string s = std::string (pitchClassName (r)) + chordQualities()[(size_t) q].name + "(" + t + ")";
                    if (b != r) s += std::string ("/") + pitchClassName (b);
                    return s;
                }
            }
        }
        return std::string (pitchClassName (bass)) + "?";
    }
    std::string s = std::string (pitchClassName (root)) + chordQualities()[(size_t) qi].name;
    if (bass != root)
        s += std::string ("/") + pitchClassName (bass);
    return s;
}

//==============================================================================
// Key-aware spelling: letters follow the key (E major -> E G# B, Ab major -> Ab C Eb).
static const int kNaturalPc[7] = { 0, 2, 4, 5, 7, 9, 11 };
static const char kLetters[] = "CDEFGAB";
static const int kKeyLetter[12] = { 0, 0, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 };   // C C# D Eb E F F# G Ab A Bb B
static const int kIntervalLetter[12] = { 0, 1, 1, 2, 2, 3, 3, 4, 5, 5, 6, 6 }; // I bII II bIII III IV #IV V bVI VI bVII VII

static std::string spell (int letter, int pc)
{
    letter = ((letter % 7) + 7) % 7;
    int acc = mod12 (pc - kNaturalPc[letter]);
    if (acc > 6) acc -= 12;
    std::string s (1, kLetters[letter]);
    if (acc > 0) s += std::string ((size_t) acc, '#');
    if (acc < 0) s += std::string ((size_t) -acc, 'b');
    return s;
}

static int toneLetterOffset (int raw, const std::vector<int>& q)
{
    const bool has5 = std::find (q.begin(), q.end(), 7) != q.end();
    switch (raw)
    {
        case 0: return 0;
        case 1: case 13: case 2: case 14: case 15: return 1;
        case 3: case 4: return 2;
        case 5: case 17: case 18: return 3;
        case 6: return has5 ? 3 : 4;
        case 7: return 4;
        case 8: return has5 ? 5 : 4;
        case 20: case 21: return 5;
        case 9: return (std::find (q.begin(), q.end(), 6) != q.end() && ! has5) ? 6 : 5; // dim7 = bb7
        case 10: case 11: return 6;
        default: return kIntervalLetter[mod12 (raw)];
    }
}

static int rawIntervalFor (int semisFromRoot, const std::vector<int>& q)
{
    for (int iv : q) if (mod12 (iv) == mod12 (semisFromRoot)) return iv;
    return mod12 (semisFromRoot);
}

std::string spellNote (int pc, int key)
{
    const int k = mod12 (key);
    return spell (kKeyLetter[k] + kIntervalLetter[mod12 (pc - k)], pc);
}

std::string chordNameInKey (const Chord& c, int key)
{
    if (c.n == 0) return "---";
    int root = 0, qi = 0, bass = 0;
    const int k = mod12 (key);
    if (! analyseChord (c, root, qi, bass))
    {
        // keep the generic fallback, re-spelling only the root
        const std::string generic = chordName (c);
        size_t pos = 1;
        while (pos < generic.size() && (generic[pos] == '#' || generic[pos] == 'b')) ++pos;
        int r2 = 0, q2 = 0, b2 = 0;
        Chord base = c; base.sort(); base.n = std::max (1, base.n - 1);
        if (c.n >= 4 && analyseChord (base, r2, q2, b2))
            return spellNote (r2, k) + generic.substr (pos);
        return generic;
    }
    const auto& q = chordQualities()[(size_t) qi];
    const int rootLetter = kKeyLetter[k] + kIntervalLetter[mod12 (root - k)];
    std::string s = spell (rootLetter, root) + q.name;
    if (bass != root)
        s += "/" + spell (rootLetter + toneLetterOffset (rawIntervalFor (bass - root, q.intervals), q.intervals), bass);
    return s;
}

std::vector<std::string> chordTonesInKey (const Chord& c, int key)
{
    std::vector<std::string> out;
    int root = 0, qi = 0, bass = 0;
    const int k = mod12 (key);
    if (! analyseChord (c, root, qi, bass))
    {
        for (int i = 0; i < c.n; ++i) out.push_back (spellNote (c.notes[(size_t) i], k));
        return out;
    }
    const auto& q = chordQualities()[(size_t) qi];
    const int rootLetter = kKeyLetter[k] + kIntervalLetter[mod12 (root - k)];
    Chord sorted = c; sorted.sort();
    for (int i = 0; i < sorted.n; ++i)
    {
        const int pc = sorted.notes[(size_t) i];
        out.push_back (spell (rootLetter + toneLetterOffset (rawIntervalFor (pc - root, q.intervals), q.intervals), pc));
    }
    return out;
}

CustomBank defaultCustomBank()
{
    CustomBank b;
    for (int pc = 0; pc < 12; ++pc)
        b[(size_t) pc] = slotChord (BankScaleTriads, 0, 0, pc, b);
    return b;
}

} // namespace cq
