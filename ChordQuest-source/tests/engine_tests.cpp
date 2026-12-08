// Chord Quest - engine tests (no framework needed). Build: see CMakeLists.txt (target ChordQuestTests).
#include "../Source/core/Engine.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>

using namespace cq;

static int failures = 0;
#define CHECK(cond) do { if (! (cond)) { std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); ++failures; } } while (0)

struct Sim
{
    Engine e;
    ParamValues p = ParamValues::defaults();
    Transport tr;
    double sr = 48000.0;
    int block = 512;
    std::vector<MidiEvent> log; // absolute times
    long long clock = 0;

    Sim() { e.prepare (sr); tr.bpm = 120.0; }

    void run (int samples, std::vector<MidiEvent> in = {})
    {
        int done = 0;
        while (done < samples)
        {
            const int n = std::min (block, samples - done);
            std::vector<MidiEvent> blockIn, out;
            for (auto& ev : in)
                if (ev.time >= done && ev.time < done + n) { auto c = ev; c.time -= done; blockIn.push_back (c); }
            Transport t = tr;
            if (t.playing) t.ppq = (double) clock / sr * tr.bpm / 60.0;
            t.hasPpq = t.playing;
            e.process (blockIn, out, n, t, p);
            for (auto& o : out) { auto c = o; c.time += (int) (clock - 0); log.push_back (c); }
            for (auto& o : log) (void) o;
            clock += n;
            done += n;
        }
    }

    // fix: times above are block-relative + clock offset
    std::vector<int> onNotes() const
    {
        std::vector<int> v;
        for (auto& m : log) if (m.isNoteOn()) v.push_back (m.note());
        return v;
    }
    bool balanced() const
    {
        std::map<int, int> c;
        for (auto& m : log) { if (m.isNoteOn()) ++c[m.note()]; else if (m.isNoteOff()) --c[m.note()]; }
        for (auto& kv : c) if (kv.second != 0) return false;
        return true;
    }
};

static std::string join (const std::vector<int>& v)
{
    std::string s;
    for (int x : v) s += std::to_string (x) + " ";
    return s;
}

int main()
{
    // 1. Chord mode, Heroic bank: C5 -> Cadd9
    {
        Sim s;
        s.run (4800, { MidiEvent::noteOn (10, 0, 60, 100), MidiEvent::noteOff (3000, 0, 60) });
        CHECK (join (s.onNotes()) == "60 64 67 74 ");
        CHECK (s.balanced());
    }
    // 2. Scale triads: D -> Dm, B -> Bdim
    {
        Sim s;
        s.p[Bank] = BankScaleTriads;
        s.run (4800, { MidiEvent::noteOn (0, 0, 62, 100), MidiEvent::noteOff (100, 0, 62),
                       MidiEvent::noteOn (200, 0, 71, 100), MidiEvent::noteOff (300, 0, 71) });
        CHECK (join (s.onNotes()) == "62 65 69 71 74 77 ");
        CHECK (s.balanced());
    }
    // 3. Key changes the sound: Heroic in D, white key D = degree ii = Em7
    {
        Sim s;
        s.p[Key] = 2;
        s.run (2000, { MidiEvent::noteOn (0, 0, 62, 100), MidiEvent::noteOff (1000, 0, 62) });
        CHECK (join (s.onNotes()) == "64 67 71 74 ");
    }
    // 3b. Key + scale: white keys follow the degrees of the chosen key/scale
    {
        const auto cb = defaultCustomBank();
        CHECK (chordName (slotChord (BankScaleTriads, 2, 0, 0, cb)) == "D");      // key D: C key = I = D
        CHECK (chordName (slotChord (BankScaleTriads, 9, 1, 0, cb)) == "Am");     // A minor: C key = i = Am
        CHECK (chordName (slotChord (BankScaleTriads, 0, 1, 4, cb)) == "Eb");     // C minor: E key = III = Eb
        CHECK (chordName (slotChord (BankScaleTriads, 0, 0, 4, cb)) == "Em");     // C major: E key = iii = Em
        CHECK (! (slotChord (BankHeroic, 0, 0, 2, cb) == slotChord (BankHeroic, 5, 0, 2, cb)));
        CHECK (! (slotChord (BankHeroic, 0, 0, 9, cb) == slotChord (BankHeroic, 0, 1, 9, cb)));
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 0, 2, cb) == "ii");
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 0, 10, cb) == "bVII");
    }
    // 4. Arp Up, 1/16 at 120 BPM, transport stopped: 6000 samples per step
    {
        Sim s;
        s.p[ArpOn] = 1; s.p[ArpMode] = 0; s.p[Bank] = BankScaleTriads;
        s.run (48000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (47000, 0, 60) });
        CHECK (join (s.onNotes()) == "60 64 67 60 64 67 60 64 ");
        CHECK (s.balanced());
        int lastOn = -1; bool spacingOk = true;
        for (auto& m : s.log) if (m.isNoteOn()) { if (lastOn >= 0 && std::abs ((m.time - lastOn) - 6000) > 1) spacingOk = false; lastOn = m.time; }
        CHECK (spacingOk);
    }
    // 5. Arp follows the DAW tempo: 1/8 at 150 BPM playing -> step = 0.2 s = 9600 samples
    {
        Sim s;
        s.tr.playing = true; s.tr.bpm = 150.0;
        s.p[ArpOn] = 1; s.p[ArpMode] = 0; s.p[Rate] = 2; s.p[Bank] = BankScaleTriads;
        s.run (48000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (47900, 0, 60) });
        std::vector<int> times;
        for (auto& m : s.log) if (m.isNoteOn()) times.push_back (m.time);
        CHECK (times.size() == 5);
        bool ok = true;
        for (size_t k = 0; k < times.size(); ++k) if (std::abs (times[k] - (int) (k * 9600)) > 1) ok = false;
        CHECK (ok);
        CHECK (s.balanced());
    }
    // 6. RPG pattern produces notes and stays balanced
    for (int mode = kFirstRpgMode; mode < kNumArpModes; ++mode)
    {
        Sim s;
        s.p[ArpOn] = 1; s.p[ArpMode] = (float) mode; s.p[ArpOct] = 2; s.p[Swing] = 30;
        s.run (96000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (90000, 0, 60) });
        CHECK (! s.onNotes().empty());
        CHECK (s.balanced());
    }
    // 7. Strum delays the upper notes
    {
        Sim s;
        s.p[Strum] = 50; // 2400 samples
        s.run (20000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (15000, 0, 60) });
        std::vector<int> times;
        for (auto& m : s.log) if (m.isNoteOn()) times.push_back (m.time);
        CHECK (times.size() == 4);
        if (times.size() == 4) CHECK (std::abs (times[3] - 7200) <= 512);
        CHECK (s.balanced());
    }
    // 8. Releasing before the strum finished cancels the pending notes
    {
        Sim s;
        s.p[Strum] = 100;
        s.run (20000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (1000, 0, 60) });
        CHECK (s.onNotes().size() == 1);
        CHECK (s.balanced());
    }
    // 9. Learn a chord on slot E
    {
        Sim s;
        s.e.learnSlot.store (4);
        s.run (4000, { MidiEvent::noteOn (0, 0, 52, 100), MidiEvent::noteOn (10, 0, 56, 100),
                       MidiEvent::noteOn (20, 0, 59, 100), MidiEvent::noteOff (1000, 0, 52),
                       MidiEvent::noteOff (1001, 0, 56), MidiEvent::noteOff (1002, 0, 59) });
        CHECK (s.onNotes().empty());
        CHECK (s.e.learnedReady.load());
        CHECK (s.e.learnedCount.load() == 3);
        CHECK (s.e.learnedNotes[0].load() == 4 && s.e.learnedNotes[1].load() == 8 && s.e.learnedNotes[2].load() == 11);
        CHECK (s.e.learnSlot.load() == -1);
    }
    // 10. Overlapping triggers sharing a note do not cut each other
    {
        Sim s;
        s.p[Bank] = BankScaleTriads;
        // C (C E G) and E (E G B) share E and G
        s.run (8000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOn (100, 0, 64, 100),
                       MidiEvent::noteOff (2000, 0, 60), MidiEvent::noteOff (6000, 0, 64) });
        CHECK (s.balanced());
        // after C is released, E and G must still be sounding until 6000
        bool earlyOff = false;
        for (auto& m : s.log) if (m.isNoteOff() && (m.note() == 64 || m.note() == 67) && m.time < 6000) earlyOff = true;
        CHECK (! earlyOff);
    }
    // 11. Chord names
    {
        CHECK (chordName (slotChord (BankHeroic, 0, 0, 0, defaultCustomBank())) == "Cadd9");
        CHECK (chordName (slotChord (BankHeroic, 0, 0, 6, defaultCustomBank())) == "D/F#");
        CHECK (chordName (slotChord (BankSorrow, 0, 1, 7, defaultCustomBank())) == "Gm7");
        CHECK (chordName (slotChord (BankScaleSevenths, 0, 0, 11, defaultCustomBank())) == "Bm7b5");
        CHECK (noteName (60) == "C5");
        // every preset / scale chord must have a proper name (shown in the UI)
        for (int b = 0; b < BankCustom; ++b)
            for (int key = 0; key < 12; ++key)
                for (int pc = 0; pc < 12; ++pc)
                {
                    const auto n = chordName (slotChord (b, key, (key + b) % kNumScales, pc, defaultCustomBank()));
                    if (n.empty() || n.back() == '?') { std::printf ("  unnamed: bank %d key %d pc %d -> %s\n", b, key, pc, n.c_str()); ++failures; }
                }
        CHECK (chordName (slotChord (BankLoFiInn, 0, 0, 7, defaultCustomBank())) == "G9");
        CHECK (chordName (slotChord (BankScaleNinths, 0, 0, 2, defaultCustomBank())) == "Dm9");
    }

    // 12. Key-aware spelling and roman numerals (what a musician expects to read)
    {
        const auto cb = defaultCustomBank();
        auto tones = [] (const Chord& c, int key) { std::string s; for (auto& t : chordTonesInKey (c, key)) s += t + " "; return s; };
        CHECK (chordNameInKey (slotChord (BankScaleTriads, 4, 0, 0, cb), 4) == "E");
        CHECK (tones (slotChord (BankScaleTriads, 4, 0, 0, cb), 4) == "E G# B ");
        CHECK (chordNameInKey (slotChord (BankScaleTriads, 8, 0, 0, cb), 8) == "Ab");
        CHECK (tones (slotChord (BankScaleTriads, 8, 0, 0, cb), 8) == "Ab C Eb ");
        CHECK (chordNameInKey (slotChord (BankScaleTriads, 6, 0, 4, cb), 6) == "A#m");   // F# major: iii = A#m
        CHECK (chordNameInKey (slotChord (BankScaleTriads, 5, 0, 2, cb), 5) == "Gm");    // F major: ii
        CHECK (chordNameInKey (slotChord (BankScaleTriads, 5, 0, 10, cb), 5) == "Eb");   // F major: bVII
        CHECK (chordNameInKey (slotChord (BankHeroic, 0, 0, 6, cb), 0) == "D/F#");
        CHECK (slotDegreeLabel (BankHeroic, 0, 0, 6, cb) == "II6");
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 0, 11, cb) == "viio");
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 1, 0, cb) == "i");
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 1, 4, cb) == "bIII");
        CHECK (slotDegreeLabel (BankScaleTriads, 0, 6, 7, cb) == "V");                   // harmonic minor: major V
        int dim7 = 0;
        for (size_t qi = 0; qi < chordQualities().size(); ++qi) if (std::string (chordQualities()[qi].name) == "dim7") dim7 = (int) qi;
        CHECK (tones (makeChord (1, dim7), 2) == "C# E G Bb ");
    }
    // 13. Smooth voicing keeps common tones: C then F -> C F A instead of F A C
    {
        Sim s;
        s.p[Bank] = BankScaleTriads; s.p[Voicing] = 4;
        s.run (6000, { MidiEvent::noteOn (0, 0, 60, 100), MidiEvent::noteOff (1000, 0, 60),
                       MidiEvent::noteOn (2000, 0, 65, 100), MidiEvent::noteOff (3000, 0, 65) });
        CHECK (join (s.onNotes()) == "60 64 67 60 65 69 ");
        CHECK (s.balanced());
    }

    std::printf (failures == 0 ? "All engine tests passed\n" : "%d failure(s)\n", failures);
    return failures == 0 ? 0 : 1;
}
