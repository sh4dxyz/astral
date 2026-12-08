// Chord Quest - parameter table shared by the plugin wrapper, the engine and the UI.
#pragma once

#include <array>
#include <cmath>

namespace cq
{

enum class ParamType { Bool, Choice, Int, Float };

enum P : int
{
    ChordOn = 0,
    ArpOn,
    Bank,
    Key,
    Scale,
    Voicing,
    Inversion,
    ChordOct,
    Strum,
    ArpMode,
    Rate,
    ArpOct,
    Gate,
    Swing,
    NumParams
};

struct ParamInfo
{
    const char* id;
    const char* name;
    ParamType type;
    float minValue, maxValue, defaultValue;
    const char* const* choices; // Choice only
    int numChoices;             // Choice only
    const char* unit;
};

// Choice lists (UI strings are kept short: they are drawn with a 5x7 pixel font).
extern const char* const kBankNames[];
extern const int kNumBanks;
extern const char* const kKeyNames[];
extern const char* const kScaleNames[];
extern const int kNumScales;
extern const char* const kVoicingNames[];
extern const int kNumVoicings;
extern const char* const kArpModeNames[];
extern const int kNumArpModes;
extern const int kFirstRpgMode;
extern const char* const kRateNames[];
extern const int kNumRates;
extern const double kRateBeats[];

const ParamInfo& paramInfo (int index);

// Plain values (not normalised), indexed by P.
struct ParamValues
{
    std::array<float, NumParams> v {};

    float operator[] (int i) const { return v[(size_t) i]; }
    float& operator[] (int i) { return v[(size_t) i]; }
    int i (int idx) const { return (int) std::lround (v[(size_t) idx]); }
    bool b (int idx) const { return v[(size_t) idx] >= 0.5f; }

    static ParamValues defaults();
};

// Bank indices
enum BankIndex : int
{
    BankScaleTriads = 0,
    BankScaleSevenths,
    BankScaleNinths,
    BankHeroic,
    BankMysticForest,
    BankTavern,
    BankSorrow,
    BankFinalDungeon,
    BankRoyalCastle,
    BankDesertRuins,
    BankIceKingdom,
    BankHauntedManor,
    BankSkyTemple,
    BankLoFiInn,
    BankCustom
};

} // namespace cq
