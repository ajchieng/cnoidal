// Part of Cnoidal. Licensed under the GNU Affero General Public License, version 3 (LICENSE),
// with the additional terms under its section 7 that NOTICE.md sets out.

// Cnoidal engine - the parameter model.
// One table describes every parameter: its stable string id (used by hosts and presets), range,
// mapping curve, display unit and whether it can be automated / modulated. The plug-in layer,
// the engine, the UI and the preset tools all read this table, so they cannot drift apart.
#pragma once

#include "Common.h"
#include <string>
#include <vector>

namespace cno
{

enum class PType : uint8_t { Float, Int, Choice, Bool };
enum class PMap  : uint8_t { Linear, Pow2, Pow3, Pow4, Exp, BiPow3 };   // BiPow3: a range centred on 0, finer near it (min = -max)
enum class PUnit : uint8_t { None, Percent, BiPercent, Db, Hz, Seconds, Ms, Semis, Cents, Octaves, Pan, Ratio, Degrees, Voices, Note, PerSecond, Times };

enum PFlags : uint32_t
{
    kAuto      = 1u << 0,   // exposed to the host for automation
    kModVoice  = 1u << 1,   // modulation destination, evaluated per voice
    kModGlobal = 1u << 2,   // modulation destination, evaluated once per block (effects, master)
    kSmooth    = 1u << 3,   // base value glides to new settings instead of jumping
};

struct ParamInfo
{
    std::string id, name, label, group;
    PType type = PType::Float;
    PMap  map  = PMap::Linear;
    PUnit unit = PUnit::None;
    float min = 0.0f, max = 1.0f, def = 0.0f;
    uint32_t flags = 0;
    std::vector<std::string> choices;
    float logRange = 0.0f;                           // log (max / min), cached for PMap::Exp

    // The release this parameter first shipped in: 1 for everything in 1.0 and 1.1, 2 for 1.2.
    // It is the "version hint" given to the host. Audio Unit hosts (Logic, GarageBand) know a
    // parameter by its place in the list, and the list is sorted by this number first, so a
    // parameter added later must carry a higher number than every parameter before it, or
    // automation saved with an older release lands on the wrong control. Never lower one, and
    // never reuse 1: kParamRelease is the number for whatever is being added now.
    // Hosts save automation as 0..1 across the range, so a choice added to a parameter that has
    // shipped, or an Int's range widened, moves what saved automation plays for it as well: make
    // a new parameter instead.
    int since = 1;

    bool isDiscrete() const noexcept    { return type != PType::Float; }
    bool isModulatable() const noexcept { return (flags & (kModVoice | kModGlobal)) != 0; }
    int  numSteps() const noexcept      { return isDiscrete() ? (int) std::lround (max - min) : 0; }

    float toValue (float norm) const noexcept;      // 0..1 -> real value
    float toNorm (float value) const noexcept;      // real value -> 0..1
    float defNorm() const noexcept { return toNorm (def); }

    std::string format (float value) const;         // "1.20 kHz", "-6.0 dB", "Ping Pong" ...
    // A decimal comma is read as a point ("2,5k"). typed: text a person typed, where anything after
    // the number must be a unit this parameter knows ("440 bananas", "2,5 kHz" with the comma read
    // as the end of the number, are refused rather than taken as 440 or 2); otherwise, as from a
    // file, what follows the number is read only as far as it is understood.
    bool parse (const std::string& text, float& valueOut, bool typed = false) const;
};

// A decimal number at the start of `s`: a sign, digits with a point among them or not, and an
// exponent ("1e3"), read with a point in any locale (strtod reads with the locale's mark, which a
// host may have made a comma). Returns the end of the number, or `s` itself if there is none.
const char* readDecimal (const char* s, double& out) noexcept;

// --------------------------------------------------------------------------------------------
constexpr int kParamRelease = 2;                  // see ParamInfo::since: raise it with the first parameter added after a release

// Per-module parameter offsets
namespace OscP { enum : int {
    On, Type, Level, Pan, Octave, Semi, Fine, Coarse, Pos, WarpMode, Warp, XmodMode, XmodSrc, Xmod,
    UniVoices, UniDetune, UniBlend, UniWidth, Phase, PhaseRand, FilterBal, KeyTrack,
    SmpLoop, SmpLoopStart, SmpLoopEnd, SmpXfade, SmpReverse, SmpRoot,
    GrnSize, GrnDensity, GrnSpray, GrnPitchRand, GrnSpeed, GrnShape, GrnWidth, GrnReverse,
    Direct,
    Count }; }

namespace FltP { enum : int { On, Type, Cutoff, Res, Drive, Morph, KeyTrack, Mix, Level, Pan, Count }; }
namespace EnvP { enum : int { Delay, Attack, Hold, Decay, Sustain, Release, AtkCurve, DecCurve, RelCurve, Count }; }
namespace LfoP { enum : int { Type, Sync, Rate, Div, Mode, Phase, Delay, Fade, Smooth, Count }; }
namespace SeqP { enum : int { Steps, Sync, Rate, Div, Mode, Dir, Glide, Swing, Start, Count }; }

// Global parameter ids. Module blocks follow at the *Base ids.
namespace pid { enum : int {
    MasterVolume, MasterTune, Transpose, PolyVoices, VoiceMode, GlideTime, GlideLegato, BendUp, BendDown,
    VelSens, AmpLevel, VoicePan, LimiterOn, Oversample, MpeOn, MpeBend, FilterRouting,
    Macro1, Macro2, Macro3, Macro4, Macro5, Macro6, Macro7, Macro8,
    SubOn, SubShape, SubOctave, SubLevel, SubPan, SubFilterBal, SubDirect,
    NoiseOn, NoiseType, NoiseLevel, NoisePan, NoiseColor, NoiseWidth, NoiseFilterBal, NoiseDirect,
    ArpOn, ArpMode, ArpOctaves, ArpRate, ArpGate, ArpSwing, ArpHold,
    DistOn, DistType, DistDrive, DistTone, DistMix, DistLevel,
    CompOn, CompThresh, CompRatio, CompAttack, CompRelease, CompMakeup, CompMix,
    MbOn, MbDepth, MbTime, MbUp, MbDown, MbLow, MbMid, MbHigh, MbOut,
    ChorusOn, ChorusRate, ChorusDepth, ChorusDelay, ChorusFb, ChorusMix,
    FlangerOn, FlangerRate, FlangerDepth, FlangerFb, FlangerStereo, FlangerMix,
    PhaserOn, PhaserRate, PhaserDepth, PhaserFreq, PhaserFb, PhaserStereo, PhaserMix,
    DelayOn, DelaySync, DelayTime, DelayDiv, DelayFb, DelayMode, DelayLowCut, DelayHighCut, DelayMix,
    ReverbOn, ReverbSize, ReverbDecay, ReverbPredelay, ReverbDamp, ReverbLowCut, ReverbHighCut, ReverbMod, ReverbMix,
    EqOn, EqLowFreq, EqLowGain, EqMidFreq, EqMidGain, EqMidQ, EqHighFreq, EqHighGain,
    FxfOn, FxfType, FxfCutoff, FxfRes, FxfDrive, FxfMorph, FxfMix,
    HyperOn, HyperRate, HyperDetune, HyperVoices, HyperDimension, HyperMix,

    OscBase,
    FilterBase = OscBase + kNumOscs * OscP::Count,
    EnvBase    = FilterBase + kNumFilters * FltP::Count,
    LfoBase    = EnvBase + kNumEnvs * EnvP::Count,
    SeqBase    = LfoBase + kNumLfos * LfoP::Count,

    // The effects that came with the rack (1.2), after everything earlier, so no id before them moves.
    // Each effect's settings are one run, its switch first (see fxOnParam and fxParamCount).
    StereoOn   = SeqBase + kNumSeqs * SeqP::Count, StereoWidth, StereoMono, StereoPan, StereoOut,
    TremOn, TremSync, TremRate, TremDiv, TremDepth, TremShape, TremStereo,
    RotOn, RotSpeed, RotAccel, RotBalance, RotDepth, RotDrive, RotMix,
    TapeOn, TapeWow, TapeFlutter, TapeSat, TapeHiss, TapeAge, TapeMix,
    LofiOn, LofiRate, LofiBits, LofiJitter, LofiCrackle, LofiTone, LofiMix,
    TransOn, TransAttack, TransSustain, TransSpeed, TransOut, TransMix,
    ShiftOn, ShiftMode, ShiftFreq, ShiftFb, ShiftStereo, ShiftMix,
    PitchOn, PitchSemis, PitchFine, PitchGrain, PitchFb, PitchTone, PitchMix,
    VowelOn, VowelVowel, VowelShift, VowelRes, VowelRate, VowelDepth, VowelFollow, VowelMix,
    GrainOn, GrainSync, GrainTime, GrainDiv, GrainSize, GrainDensity, GrainPitch, GrainSpray, GrainFb, GrainFreeze, GrainMix,
    StutOn, StutDiv, StutChance, StutRepeats, StutDecay, StutPitch, StutMix,
    ResoOn, ResoFollow, ResoNote, ResoChord, ResoDecay, ResoBright, ResoMix,
    SpecOn, SpecBlur, SpecFreeze, SpecTilt, SpecShift, SpecMix,

    Count
}; }

constexpr int kNumParams = pid::Count;

constexpr int oscParam (int osc, int p) noexcept    { return pid::OscBase + osc * OscP::Count + p; }
constexpr int filterParam (int f, int p) noexcept   { return pid::FilterBase + f * FltP::Count + p; }
constexpr int envParam (int e, int p) noexcept      { return pid::EnvBase + e * EnvP::Count + p; }
constexpr int lfoParam (int l, int p) noexcept      { return pid::LfoBase + l * LfoP::Count + p; }
constexpr int seqParam (int s, int p) noexcept      { return pid::SeqBase + s * SeqP::Count + p; }

// Choice lists that the engine switches on
namespace OscType   { enum : int { Wavetable, Sample, Granular, Count }; }
namespace WarpMode  { enum : int { None, Sync, SyncSmooth, BendPlus, BendMinus, BendBoth, Pwm, Asym, Mirror, Flip, Quantize, Count }; }
namespace XmodMode  { enum : int { Off, FM, AM, RM, Count }; }
namespace XmodSrc   { enum : int { OscA, OscB, OscC, Sub, Noise, Count }; }
namespace VoiceMode { enum : int { Poly, Mono, Legato, Count }; }
namespace SubShape  { enum : int { Sine, Triangle, Saw, Square, Pulse, Count }; }
namespace NoiseType { enum : int { White, Pink, Brown, Blue, Crackle, Digital, Count }; }
namespace LoopMode  { enum : int { OneShot, Forward, PingPong, Count }; }
namespace LfoType   { enum : int { Shape, SampleHold, SmoothRandom, Count }; }
namespace LfoMode   { enum : int { Free, Trigger, OneShot, Count }; }
namespace ArpMode   { enum : int { Up, Down, UpDown, DownUp, Random, Played, Chord, Count }; }
namespace DelayMode { enum : int { Stereo, PingPong, Wide, Count }; }
namespace RotSpeed   { enum : int { Slow, Fast, Count }; }
namespace ShiftMode  { enum : int { Shift, Ring, Count }; }
namespace ResoFollow { enum : int { Keys, Fixed, Count }; }
namespace ResoChord  { enum : int { Unison, Octave, Fifth, Major, Minor, Sus, Count }; }
namespace DistType  { enum : int { SoftClip, HardClip, Tube, Tape, Fold, SineFold, Rectify, Bitcrush, Downsample, Count }; }
namespace FilterType { enum : int {
    LP12, LP24, HP12, HP24, BP12, BP24, Notch, Peak, Morph12, Morph24,
    LadderLP12, LadderLP24, LadderBP12, LadderHP24,
    CombPlus, CombMinus, Formant, Phaser, Count }; }

// --------------------------------------------------------------------------------------------
const std::vector<ParamInfo>& paramTable();                   // size == kNumParams
inline const ParamInfo& paramInfo (int id)                    { return paramTable()[(size_t) id]; }
int findParam (const std::string& stringId);                  // -1 if unknown

// A full set of real-valued parameter settings.
struct ParamValues
{
    float v[kNumParams];
    ParamValues();                                            // defaults
    float  operator[] (int id) const noexcept { return v[id]; }
    float& operator[] (int id) noexcept       { return v[id]; }
};

} // namespace cno
