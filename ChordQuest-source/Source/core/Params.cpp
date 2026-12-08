#include "Params.h"

namespace cq
{

const char* const kBankNames[] = { "Scale Triads", "Scale 7ths", "Scale 9ths",
                                   "Heroic", "Mystic Forest", "Tavern", "Sorrow", "Final Dungeon",
                                   "Royal Castle", "Desert Ruins", "Ice Kingdom", "Haunted Manor",
                                   "Sky Temple", "Lo-Fi Inn", "Custom" };
const int kNumBanks = 15;

const char* const kKeyNames[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };

const char* const kScaleNames[] = { "Major", "Minor", "Dorian", "Phrygian", "Lydian",
                                    "Mixolydian", "Harm.Minor", "Melo.Minor" };
const int kNumScales = 8;

const char* const kVoicingNames[] = { "Close", "Open", "Drop 2", "Wide", "Smooth" };
const int kNumVoicings = 5;

const char* const kArpModeNames[] = {
    // classic
    "Up", "Down", "Up & Down", "Down & Up", "Random", "As Played", "Converge", "Diverge", "Chord",
    // RPG melodies
    "Harp Prelude", "Town Theme", "Battle Run", "Fanfare", "Dungeon Crawl",
    "Overworld", "Crystal Cave", "Boss Battle", "Inn Lullaby", "Airship"
};
const int kNumArpModes = 19;
const int kFirstRpgMode = 9;

const char* const kRateNames[] = { "1/4", "1/4T", "1/8", "1/8T", "1/16", "1/16T", "1/32" };
const int kNumRates = 7;
const double kRateBeats[] = { 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };

static const ParamInfo kParams[NumParams] = {
    { "chordOn",   "Chords On",     ParamType::Bool,   0, 1, 1, nullptr, 0, "" },
    { "arpOn",     "Arp On",        ParamType::Bool,   0, 1, 0, nullptr, 0, "" },
    { "bank",      "Chord Bank",    ParamType::Choice, 0, 14, 3, kBankNames, 15, "" },
    { "key",       "Key",           ParamType::Choice, 0, 11, 0, kKeyNames, 12, "" },
    { "scale",     "Scale",         ParamType::Choice, 0, 7, 0, kScaleNames, 8, "" },
    { "voicing",   "Voicing",       ParamType::Choice, 0, 4, 0, kVoicingNames, 5, "" },
    { "inversion", "Inversion",     ParamType::Int,   -3, 3, 0, nullptr, 0, "" },
    { "chordOct",  "Chord Octave",  ParamType::Int,   -2, 2, 0, nullptr, 0, "" },
    { "strum",     "Strum",         ParamType::Float,  0, 100, 0, nullptr, 0, "ms" },
    { "arpMode",   "Arp Mode",      ParamType::Choice, 0, 18, 9, kArpModeNames, 19, "" },
    { "rate",      "Arp Rate",      ParamType::Choice, 0, 6, 4, kRateNames, 7, "" },
    { "arpOct",    "Arp Octaves",   ParamType::Int,    1, 4, 1, nullptr, 0, "" },
    { "gate",      "Arp Gate",      ParamType::Float,  5, 100, 80, nullptr, 0, "%" },
    { "swing",     "Arp Swing",     ParamType::Float,  0, 75, 0, nullptr, 0, "%" },
};

const ParamInfo& paramInfo (int index) { return kParams[index]; }

ParamValues ParamValues::defaults()
{
    ParamValues p;
    for (int k = 0; k < NumParams; ++k)
        p.v[(size_t) k] = kParams[k].defaultValue;
    return p;
}

} // namespace cq
