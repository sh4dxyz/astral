#include "Engine.h"

#include <algorithm>
#include <cmath>

namespace cq
{

//==============================================================================
// RPG melody patterns (original designs). S(tone, len, vel, oct, scl, chrom)
static PatternStep S (int tone, int len = 1, int vel = 100, int oct = 0, int scl = 0, int chrom = 0)
{
    PatternStep s;
    s.tone = tone; s.len = len; s.vel = vel; s.oct = oct; s.scl = scl; s.chrom = chrom;
    return s;
}

static PatternStep R (int len = 1)
{
    PatternStep s;
    s.rest = true; s.len = len;
    return s;
}

static const std::vector<std::vector<PatternStep>>& rpgPatterns()
{
    static const std::vector<std::vector<PatternStep>> p {
        // Harp Prelude: wide harp sweep up and down
        { S(0,1,105), S(1,1,80), S(2,1,82), S(3,1,85), S(4,1,88), S(5,1,90), S(6,1,92), S(7,1,100),
          S(8,1,105), S(7,1,90), S(6,1,86), S(5,1,84), S(4,1,82), S(3,1,80), S(2,1,78), S(1,1,76) },
        // Town Theme: bouncy, with a passing tone
        { S(0,1,110), S(2,1,90), S(1,1,92), S(2,1,90), S(3,2,105), S(2,1,90), S(1,1,92),
          S(0,1,88,0,1), S(1,1,95), S(2,2,100), S(1,1,90), S(0,2,100), R(1) },
        // Battle Run: driving runs with accents
        { S(0,1,118), S(1,1,85), S(2,1,88), S(3,1,90), S(2,1,112), S(1,1,85), S(0,1,85), S(1,1,88),
          S(0,1,118), S(0,1,85,0,-1), S(0,1,88), S(1,1,90), S(2,1,112), S(3,1,90), S(4,1,95), S(3,1,90) },
        // Fanfare: rising bugle call
        { S(0,1,100), S(1,1,100), S(2,1,100), S(3,3,120), S(2,1,95), S(3,1,100), S(4,4,122), R(4) },
        // Dungeon Crawl: slow and chromatic
        { S(0,2,100), S(0,1,80,0,0,1), S(0,1,90), S(1,2,95), R(1), S(2,1,85), S(2,2,90,0,0,1),
          S(0,2,95), S(0,4,110,-1) },
        // Overworld: wide heroic march
        { S(0,2,110), S(2,1,95), S(3,1,100), S(4,3,115), S(3,1,90), S(2,2,100), S(1,2,95), S(2,4,105) },
        // Crystal Cave: high sparkling broken thirds
        { S(0,1,92,1), S(2,1,72,1), S(1,1,90,1), S(3,1,72,1), S(2,1,92,1), S(4,1,72,1), S(3,1,90,1),
          S(5,1,74,1), S(4,1,92,1), S(2,1,72,1), S(3,1,90,1), S(1,1,72,1), S(2,1,90,1), S(0,1,72,1),
          S(1,1,88,1), R(1) },
        // Boss Battle: pedal bass ostinato
        { S(0,1,122,-1), S(0,1,90), S(0,1,112,-1), S(1,1,95), S(0,1,122,-1), S(2,1,95), S(0,1,112,-1),
          S(1,1,95,0,0,1), S(0,1,122,-1), S(0,1,90), S(0,1,112,-1), S(3,1,100), S(0,1,122,-1),
          S(2,1,100), S(1,1,95), S(0,1,90,0,0,1) },
        // Inn Lullaby: gentle 3/4 rocking
        { S(0,1,90), S(1,1,75), S(2,1,80), S(3,2,95), S(2,1,75), S(1,1,80), S(2,1,75), S(1,1,70), S(0,3,90) },
        // Airship: soaring leaps
        { S(0,1,110), S(3,1,90), S(1,1,95), S(4,1,90), S(2,1,95), S(5,1,90), S(3,1,100), S(6,1,95),
          S(5,1,100), S(2,1,85), S(4,1,95), S(1,1,85), S(3,1,95), S(0,1,85), S(2,2,100) },
    };
    return p;
}

const std::vector<PatternStep>& rpgPattern (int arpMode)
{
    static const std::vector<PatternStep> empty;
    const int idx = arpMode - kFirstRpgMode;
    const auto& all = rpgPatterns();
    if (idx < 0 || idx >= (int) all.size()) return empty;
    return all[(size_t) idx];
}

const char* arpModeFlavour (int arpMode)
{
    static const char* text[] = {
        "The mage climbs the chord, step by step.",
        "Notes tumble down like falling leaves.",
        "Up the tower stairs and back again.",
        "Down to the cellar, then back to the light.",
        "A wild mage casts notes at random!",
        "The mage follows the order you played.",
        "Two armies march toward the center.",
        "From the heart of the chord, outwards.",
        "The whole party strikes at once!",
        "A harp shimmers as the legend begins...",
        "Cobblestones, merchants and a cheerful tune.",
        "Enemies approach! Swords drawn, tempo up!",
        "Victory! The party gains 1200 EXP.",
        "Torchlight flickers in the cold corridors.",
        "The map unfolds. Adventure awaits!",
        "Crystals ring softly in the deep cave.",
        "A dark lord rises. This is the final fight!",
        "You rest at the inn. HP and MP restored.",
        "Above the clouds, the airship takes flight.",
    };
    return text[std::clamp (arpMode, 0, kNumArpModes - 1)];
}

//==============================================================================
static int toneAt (const std::vector<int>& held, int idx)
{
    const int n = (int) held.size();
    int q = idx >= 0 ? idx / n : -((-idx + n - 1) / n);
    int r = idx - q * n;
    return held[(size_t) r] + 12 * q;
}

static uint32_t nextRandom (uint32_t& s)
{
    s ^= s << 13; s ^= s >> 17; s ^= s << 5;
    return s;
}

struct StepResult
{
    std::vector<int> pitches; // empty = nothing to start (rest or hold)
    int len = 1;
    int velPct = 100;
    bool hold = false;
};

// Stateless step computation shared by the engine and the UI preview.
static void computeStep (int mode, const std::vector<int>& held, const std::vector<int>& asPlayed,
                         int octaves, int key, int scaleIndex, int step,
                         uint32_t& rng, int& lastRand, StepResult& r)
{
    r.pitches.clear();
    r.len = 1;
    r.velPct = 100;
    r.hold = false;
    if (held.empty()) return;
    octaves = std::max (1, octaves);

    if (mode >= kFirstRpgMode)
    {
        const auto& pat = rpgPattern (mode);
        int total = 0;
        for (const auto& s : pat) total += std::max (1, s.len);
        if (total == 0) return;
        const int cell = step % total;
        const int rep = step / total;
        int pos = 0;
        for (const auto& s : pat)
        {
            const int len = std::max (1, s.len);
            if (cell == pos)
            {
                r.len = len;
                if (s.rest) return;
                int pitch = toneAt (held, s.tone) + 12 * s.oct + 12 * (rep % octaves);
                pitch = scaleStep (pitch, s.scl, key, scaleIndex) + s.chrom;
                r.velPct = s.vel;
                r.pitches.push_back (pitch);
                return;
            }
            if (cell > pos && cell < pos + len) { r.hold = true; return; }
            pos += len;
        }
        return;
    }

    std::vector<int> full;
    for (int o = 0; o < octaves; ++o)
        for (int nt : held) full.push_back (nt + 12 * o);
    const int m = (int) full.size();

    switch (mode)
    {
        case 0: r.pitches.push_back (full[(size_t) (step % m)]); break;
        case 1: r.pitches.push_back (full[(size_t) (m - 1 - step % m)]); break;
        case 2: case 3:
        {
            std::vector<int> seq = full;
            if (mode == 3) std::reverse (seq.begin(), seq.end());
            for (int k = m - 2; k >= 1; --k) seq.push_back (seq[(size_t) k]);
            r.pitches.push_back (seq[(size_t) (step % (int) seq.size())]);
            break;
        }
        case 4:
        {
            int idx = (int) (nextRandom (rng) % (uint32_t) m);
            if (m > 1 && idx == lastRand) idx = (idx + 1 + (int) (nextRandom (rng) % (uint32_t) (m - 1))) % m;
            lastRand = idx;
            r.pitches.push_back (full[(size_t) idx]);
            break;
        }
        case 5:
        {
            std::vector<int> seq;
            for (int o = 0; o < octaves; ++o)
                for (int nt : asPlayed) seq.push_back (nt + 12 * o);
            if (seq.empty()) seq = full;
            r.pitches.push_back (seq[(size_t) (step % (int) seq.size())]);
            break;
        }
        case 6: case 7:
        {
            std::vector<int> seq;
            int lo = 0, hi = m - 1;
            while (lo <= hi)
            {
                seq.push_back (full[(size_t) lo]);
                if (lo != hi) seq.push_back (full[(size_t) hi]);
                ++lo; --hi;
            }
            if (mode == 7) std::reverse (seq.begin(), seq.end());
            r.pitches.push_back (seq[(size_t) (step % (int) seq.size())]);
            break;
        }
        case 8:
        default:
        {
            const int o = step % octaves;
            for (int nt : held) r.pitches.push_back (nt + 12 * o);
            break;
        }
    }
}

std::vector<int> previewArp (int arpMode, const std::vector<int>& chordNotes, int octaves,
                             int key, int scaleIndex, int maxSteps)
{
    std::vector<int> res;
    uint32_t rng = 0x9E3779B9u;
    int lastRand = -1;
    StepResult r;
    for (int s = 0; s < maxSteps; ++s)
    {
        computeStep (arpMode, chordNotes, chordNotes, octaves, key, scaleIndex, s, rng, lastRand, r);
        if (! r.pitches.empty()) res.push_back (r.pitches.back());
        else res.push_back (r.hold ? -2 : -1);
    }
    return res;
}

//==============================================================================
Engine::Engine()
{
    custom = defaultCustomBank();
    for (auto& a : learnedNotes) a.store (0);
}

void Engine::prepare (double sr)
{
    sampleRate = sr > 0 ? sr : 44100.0;
    reset();
}

void Engine::reset()
{
    for (auto& v : triggerNotes) v.clear();
    triggerActive.fill (false);
    triggerToArp.fill (false);
    outRef.fill (0);
    slotHeld.fill (0);
    pending.clear();
    lastChord.clear();
    learnHeld.fill (false);
    learnMax.clear();
    learnHeldCount = 0;
    arpRef.fill (0);
    arpVel.fill (0);
    arpOrder.fill (0);
    arpOutRef.fill (0);
    arpOffs.clear();
    arpRunning = false;
    arpStep = 0;
    internalPpq = 0.0;
    lastPpqEnd = -1.0;
    wasPlaying = false;
    sampleClock = 0;
    activeSlotMask.store (0);
    arpStepIndex.store (-1);
    heldNoteCount.store (0);
}

void Engine::outNoteOn (int time, int ch, int note, int vel, std::vector<MidiEvent>& out)
{
    if (note < 0 || note > 127) return;
    if (outRef[(size_t) note]++ == 0)
        out.push_back (MidiEvent::noteOn (time, ch, note, std::clamp (vel, 1, 127)));
}

void Engine::outNoteOff (int time, int ch, int note, std::vector<MidiEvent>& out)
{
    if (note < 0 || note > 127) return;
    if (outRef[(size_t) note] > 0 && --outRef[(size_t) note] == 0)
        out.push_back (MidiEvent::noteOff (time, ch, note));
}

void Engine::allOutNotesOff (int time, std::vector<MidiEvent>& out)
{
    for (int n = 0; n < 128; ++n)
        if (outRef[(size_t) n] > 0)
        {
            outRef[(size_t) n] = 0;
            out.push_back (MidiEvent::noteOff (time, arpChannel, n));
        }
    for (auto& v : triggerNotes) v.clear();
    triggerActive.fill (false);
    pending.clear();
    arpRef.fill (0);
    arpOffs.clear();
    arpRunning = false;
    slotHeld.fill (0);
}

//==============================================================================
void Engine::handleLearn (const MidiEvent& e)
{
    const int n = e.note();
    if (e.isNoteOn())
    {
        if (! learnHeld[(size_t) n]) { learnHeld[(size_t) n] = true; ++learnHeldCount; }
        std::vector<int> cur;
        for (int k = 0; k < 128; ++k) if (learnHeld[(size_t) k]) cur.push_back (k);
        if (cur.size() >= learnMax.size()) learnMax = cur;
    }
    else if (e.isNoteOff())
    {
        if (learnHeld[(size_t) n]) { learnHeld[(size_t) n] = false; --learnHeldCount; }
        if (learnHeldCount <= 0 && ! learnMax.empty())
        {
            const int slot = learnSlot.load();
            const int lowest = learnMax.front();
            const int base = lowest - lowest % 12;
            const int count = std::min ((int) learnMax.size(), kMaxChordNotes);
            for (int k = 0; k < count; ++k)
                learnedNotes[(size_t) k].store (learnMax[(size_t) k] - base);
            learnedCount.store (count);
            learnedForSlot.store (slot);
            learnedReady.store (true);
            learnSlot.store (-1);
            learnMax.clear();
            learnHeldCount = 0;
            learnHeld.fill (false);
        }
    }
}

void Engine::handleTrigger (const MidiEvent& e, int64_t absTime, const ParamValues& p, std::vector<MidiEvent>& out)
{
    const int t = e.note();
    const int ch = e.channel();
    if (triggerActive[(size_t) t])
        releaseTrigger (t, ch, e.time, p, out);

    std::vector<int> notes;
    if (p.b (ChordOn))
    {
        const Chord c = slotChord (p.i (Bank), p.i (Key), p.i (Scale), t % 12, custom);
        const int voicing = p.i (Voicing);
        if (voicing == 4) // Smooth: voice-lead from the previous chord
        {
            notes = voiceLead (renderChord (c, t, p.i (ChordOct), p.i (Inversion), 0), lastChord);
            lastChord = notes;
        }
        else
        {
            notes = renderChord (c, t, p.i (ChordOct), p.i (Inversion), voicing);
        }
    }
    else
    {
        notes.push_back (t);
    }

    triggerActive[(size_t) t] = true;
    triggerNotes[(size_t) t] = notes;
    triggerChannel[(size_t) t] = ch;
    triggerToArp[(size_t) t] = p.b (ArpOn);
    ++slotHeld[(size_t) (t % 12)];
    lastTrigger.store (t);

    if (triggerToArp[(size_t) t])
    {
        const double ppqNow = blockPpqStart + e.time * blockPpqPerSample;
        for (int n : notes) arpNoteOn (n, e.velocity(), ch, ppqNow);
        if (! arpRunning)
        {
            arpRunning = true;
            arpStep = 0;
            lastRandomIndex = -1;
            const double d = kRateBeats[std::clamp (p.i (Rate), 0, kNumRates - 1)];
            if (wasPlaying)
                arpNextBase = std::ceil ((ppqNow - 0.08 * d) / d) * d;
            else
                arpNextBase = ppqNow;
        }
        return;
    }

    const double strumMs = p[Strum];
    const int64_t strumSamples = (int64_t) (strumMs * 0.001 * sampleRate);
    for (size_t k = 0; k < notes.size(); ++k)
    {
        if (k == 0 || strumSamples <= 0)
            outNoteOn (e.time, ch, notes[k], e.velocity(), out);
        else
            pending.push_back ({ absTime + (int64_t) k * strumSamples,
                                 MidiEvent::noteOn (0, ch, notes[k], e.velocity()), t });
    }
}

void Engine::releaseTrigger (int t, int ch, int time, const ParamValues&, std::vector<MidiEvent>& out)
{
    if (! triggerActive[(size_t) t]) return;
    triggerActive[(size_t) t] = false;
    if (slotHeld[(size_t) (t % 12)] > 0) --slotHeld[(size_t) (t % 12)];

    auto notes = triggerNotes[(size_t) t];
    triggerNotes[(size_t) t].clear();

    if (triggerToArp[(size_t) t])
    {
        for (int n : notes) arpNoteOff (n);
        return;
    }

    // cancel strummed notes that have not been sent yet
    for (auto it = pending.begin(); it != pending.end();)
    {
        if (it->trigger == t)
        {
            auto f = std::find (notes.begin(), notes.end(), (int) it->ev.note());
            if (f != notes.end()) notes.erase (f);
            it = pending.erase (it);
        }
        else ++it;
    }
    for (int n : notes) outNoteOff (time, triggerChannel[(size_t) t] >= 0 ? triggerChannel[(size_t) t] : ch, n, out);
}

//==============================================================================
void Engine::arpNoteOn (int note, int vel, int ch, double)
{
    if (note < 0 || note > 127) return;
    ++arpRef[(size_t) note];
    arpVel[(size_t) note] = vel;
    arpOrder[(size_t) note] = ++arpOrderCounter;
    arpChannel = ch;
}

void Engine::arpNoteOff (int note)
{
    if (note < 0 || note > 127) return;
    if (arpRef[(size_t) note] > 0) --arpRef[(size_t) note];
    bool any = false;
    for (int k = 0; k < 128 && ! any; ++k) any = arpRef[(size_t) k] > 0;
    if (! any) { arpRunning = false; arpStepIndex.store (-1); }
}

std::vector<int> Engine::sortedHeld() const
{
    std::vector<int> h;
    for (int k = 0; k < 128; ++k)
        if (arpRef[(size_t) k] > 0) h.push_back (k);
    return h;
}

void Engine::stepNotes (int step, const ParamValues& p, std::vector<int>& pitches, int& lenSteps, int& velOut)
{
    const auto held = sortedHeld();
    pitches.clear();
    lenSteps = 1;
    velOut = 100;
    if (held.empty()) return;

    std::vector<int> asPlayed = held;
    std::sort (asPlayed.begin(), asPlayed.end(),
               [this] (int a, int b) { return arpOrder[(size_t) a] < arpOrder[(size_t) b]; });

    int velSum = 0;
    for (int n : held) velSum += arpVel[(size_t) n];
    const int baseVel = velSum / (int) held.size();

    StepResult r;
    computeStep (p.i (ArpMode), held, asPlayed, p.i (ArpOct), p.i (Key), p.i (Scale), step, rng, lastRandomIndex, r);
    pitches = r.pitches;
    lenSteps = r.len;
    velOut = std::clamp (baseVel * r.velPct / 100, 1, 127);
}

void Engine::arpAllOff (int time, std::vector<MidiEvent>& out)
{
    for (const auto& o : arpOffs) outNoteOff (time, o.ch, o.note, out);
    arpOffs.clear();
}

//==============================================================================
void Engine::process (const std::vector<MidiEvent>& in, std::vector<MidiEvent>& out,
                      int numSamples, const Transport& transport, const ParamValues& p)
{
    out.clear();

    const bool chordOn = p.b (ChordOn);
    const bool arpOn = p.b (ArpOn);
    if (arpOn != prevArpOn || chordOn != prevChordOn)
    {
        allOutNotesOff (0, out);
        prevArpOn = arpOn;
        prevChordOn = chordOn;
    }

    const double bpm = transport.bpm > 1.0 ? transport.bpm : 120.0;
    const double pps = bpm / 60.0 / sampleRate;
    const bool playing = transport.playing && transport.hasPpq;
    const double d = kRateBeats[std::clamp (p.i (Rate), 0, kNumRates - 1)];

    double ppq0 = playing ? transport.ppq : internalPpq;

    if (playing != wasPlaying)
    {
        arpAllOff (0, out);
        if (arpRunning)
            arpNextBase = playing ? std::ceil (ppq0 / d - 1e-9) * d : ppq0;
        wasPlaying = playing;
    }
    else if (playing && lastPpqEnd >= 0.0 && std::abs (ppq0 - lastPpqEnd) > 1e-3)
    {
        // loop / relocation
        arpAllOff (0, out);
        if (arpRunning)
            arpNextBase = std::ceil (ppq0 / d - 1e-9) * d;
    }

    blockPpqStart = ppq0;
    blockPpqPerSample = pps;

    const double swingOffset = std::clamp ((double) p[Swing], 0.0, 75.0) / 100.0 * d * 0.5;
    const double gate = std::clamp ((double) p[Gate], 5.0, 100.0) / 100.0;

    auto toSample = [&] (double ppq, int from, int to)
    {
        int s = (int) std::floor ((ppq - ppq0) / pps);
        return std::clamp (s, from, std::max (from, to - 1));
    };

    // Run the arpeggiator over samples [from, to).
    auto runArpSegment = [&] (int from, int to)
    {
        if (to <= from) return;
        const double segEnd = ppq0 + to * pps;
        const double segStart = ppq0 + from * pps;

        for (;;)
        {
            double stepTime = 1e300;
            if (arpRunning)
            {
                stepTime = arpNextBase + ((arpStep & 1) ? swingOffset : 0.0);
                if (stepTime < segStart) stepTime = segStart; // late: play now
            }

            // the earliest pending note-off
            size_t offIdx = arpOffs.size();
            double offTime = 1e300;
            for (size_t k = 0; k < arpOffs.size(); ++k)
                if (arpOffs[k].ppq < offTime) { offTime = arpOffs[k].ppq; offIdx = k; }

            const double next = std::min (stepTime, offTime);
            if (next >= segEnd) break;

            if (offIdx < arpOffs.size() && offTime <= stepTime)
            {
                const auto o = arpOffs[offIdx];
                arpOffs.erase (arpOffs.begin() + (long) offIdx);
                outNoteOff (toSample (o.ppq, from, to), o.ch, o.note, out);
                continue;
            }

            // play a step
            std::vector<int> pitches;
            int lenSteps = 1, vel = 100;
            stepNotes (arpStep, p, pitches, lenSteps, vel);
            const int sample = toSample (stepTime, from, to);
            const double dur = ((double) (lenSteps - 1) + gate) * d;
            for (int pitch : pitches)
            {
                if (pitch < 0 || pitch > 127) continue;
                // re-articulate a pitch that is still ringing
                for (size_t k = 0; k < arpOffs.size(); ++k)
                    if (arpOffs[k].note == pitch)
                    {
                        outNoteOff (sample, arpOffs[k].ch, pitch, out);
                        arpOffs.erase (arpOffs.begin() + (long) k);
                        break;
                    }
                outNoteOn (sample, arpChannel, pitch, vel, out);
                arpOffs.push_back ({ stepTime + dur, pitch, arpChannel });
            }
            arpStepIndex.store (arpStep);
            ++arpStep;
            arpNextBase += d;
        }
    };

    int cursor = 0;
    const int64_t blockStartAbs = sampleClock;

    for (const auto& e : in)
    {
        const int t = std::clamp (e.time, 0, std::max (0, numSamples - 1));
        runArpSegment (cursor, t);
        cursor = std::max (cursor, t);

        MidiEvent ev = e;
        ev.time = t;

        if ((ev.isNoteOn() || ev.isNoteOff()) && learnSlot.load() >= 0)
        {
            handleLearn (ev);
            continue;
        }

        if (ev.isNoteOn())
            handleTrigger (ev, blockStartAbs + t, p, out);
        else if (ev.isNoteOff())
            releaseTrigger (ev.note(), ev.channel(), t, p, out);
        else
            out.push_back (ev); // CC, pitch bend ... pass through
    }
    runArpSegment (cursor, numSamples);

    // strummed notes due in this block
    const int64_t blockEndAbs = blockStartAbs + numSamples;
    for (auto it = pending.begin(); it != pending.end();)
    {
        if (it->time < blockEndAbs)
        {
            const int t = (int) std::max<int64_t> (0, it->time - blockStartAbs);
            outNoteOn (t, it->ev.channel(), it->ev.note(), it->ev.velocity(), out);
            it = pending.erase (it);
        }
        else ++it;
    }

    std::stable_sort (out.begin(), out.end(), [] (const MidiEvent& a, const MidiEvent& b) { return a.time < b.time; });

    // UI status
    uint32_t mask = 0;
    for (int k = 0; k < 12; ++k) if (slotHeld[(size_t) k] > 0) mask |= 1u << k;
    activeSlotMask.store (mask);
    int held = 0;
    for (int k = 0; k < 128; ++k) if (outRef[(size_t) k] > 0) ++held;
    heldNoteCount.store (held);
    if (! arpRunning && arpOffs.empty()) arpStepIndex.store (-1);

    sampleClock += numSamples;
    const double ppqEnd = ppq0 + numSamples * pps;
    if (! playing) internalPpq = ppqEnd;
    lastPpqEnd = playing ? ppqEnd : -1.0;
}

} // namespace cq
