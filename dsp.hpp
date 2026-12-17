#pragma once
namespace binghi {
constexpr unsigned KitSize=24, FirstBankAGroupKit=0,FirstBankBGroupKit=13,NordPanelGroupCount=13;
constexpr bool melodicKit(unsigned){return false;}
enum PlayKind {OneShot,Gate,Loop};
constexpr unsigned repeatsPerBeat[]={2,4,8,16,3,6,12};
enum Control {
    Tone, Decay, Metal, Noise, Attack, Group, Pan, Level,
    Cutoff, Edge, Transient, Sweep, VelLevel, VelCutoff, VelDecay, VelTransient,
    MetalDecay, NoiseDecay, StickDecay, NoiseColor, Inharmonicity, VelNoise, VelMetal, TailShape,
    VelSweep, VelWash, VelRing, Algorithm, NoiseFilter, Resonance, ClickType, NoiseCurve, ToneWave, BendAmount, BendTime, VelBend, ToneCurve,
    ToneLevel, NoiseLevel, EqFrequency, EqGain, DriveType, Drive, VelocityCurve,
    ToneFreq, ToneDyn, ToneEnvTime, NoiseDyn, NoiseEnvTime, ToneSoft, NoiseSoft, Punch,
    NordWave, Spectra, NotePitch, MeasuredProfile,
    PlayMode, Retrigger, RepeatRate, ReleaseTime, MonoPad,
    ControlCount
};
static inline int limit(int value, int lower, int upper) {
    return value < lower ? lower : value > upper ? upper : value;
}

static inline unsigned quotient(unsigned numerator, unsigned divisor) {
    unsigned result = 0;
    unsigned remainder = 0;
    for (unsigned bit = 1u << 26; bit; bit >>= 1) {
        remainder = (remainder << 1) | ((numerator & bit) != 0);
        if (remainder >= divisor) { remainder -= divisor; result |= bit; }
    }
    return result;
}

static inline int signedQuotient(int numerator, unsigned divisor) {
    const unsigned magnitude = static_cast<unsigned>(numerator < 0 ? -numerator : numerator);
    const int result = static_cast<int>(quotient(magnitude, divisor));
    return numerator < 0 ? -result : result;
}
constexpr unsigned pitchSteps[] = {
    398127u, 421801u, 446882u, 473455u, 501608u, 531436u, 563036u, 596516u,
    631987u, 669567u, 709381u, 751563u, 796254u, 843601u, 893765u, 946911u,
    1003217u, 1062871u, 1126073u, 1193033u, 1263974u, 1339134u, 1418763u, 1503127u,
    1592507u, 1687203u, 1787529u, 1893821u, 2006434u, 2125742u, 2252146u, 2386065u,
    2527948u, 2678268u, 2837526u, 3006254u, 3185015u, 3374406u, 3575058u, 3787642u,
    4012867u, 4251485u, 4504291u, 4772130u, 5055896u, 5356535u, 5675051u, 6012507u,
    6370030u, 6748811u, 7150117u, 7575285u, 8025735u, 8502970u, 9008582u, 9544261u,
    10111792u, 10713070u, 11350103u, 12025015u, 12740059u, 13497623u, 14300233u, 15150569u,
    16051469u, 17005939u, 18017165u, 19088521u, 20223584u, 21426141u, 22700205u, 24050030u,
    25480119u, 26995246u, 28600467u, 30301139u, 32102938u, 34011878u, 36034330u, 38177043u,
    40447168u, 42852281u, 45400411u, 48100060u, 50960238u, 53990491u, 57200933u, 60602278u,
    64205876u, 68023757u, 72068660u, 76354085u, 80894335u, 85704563u, 90800821u, 96200119u,
    101920476u, 107980983u, 114401866u, 121204555u, 128411753u, 136047513u, 144137319u, 152708170u,
    161788671u, 171409126u, 181601643u, 192400238u, 203840952u, 215961966u, 228803732u, 242409110u,
    256823506u, 272095026u, 288274639u, 305416341u, 323577341u, 342818251u, 363203285u, 384800477u,
    407681904u, 431923931u, 457607465u, 484818220u, 513647012u, 544190053u, 576549277u, 610832681u,
};
constexpr const char* waveNames[] = {
    nullptr, "SINE", "TRIANGLE", "SAW", "SQUARE", "HP SQUARE", "PULSE",
    "T-BRIDGE 1", "T-BRIDGE 2", "FM1", "FM2", "FM3", "FM4",
    "HARMONIC 1", "HARMONIC 2", "HARMONIC 3", "HARMONIC 4", "HARMONIC 5", "HARMONIC 6",
    "DRUM1", "DRUM2", "DRUM3", "DRUM4", "DRUM5", "DRUM6", "DRUM7",
    "PERC1", "PERC2", "PERC3", "PERC4", "CYMBAL 1", "CYMBAL 2", "CYMBAL 3", "RING1", "RING2",
};
constexpr int BendPanelBase = 128;
constexpr int BendPanelZero = 9;
constexpr int BendPanelNumeric = 19;
constexpr int BendPanelLast = BendPanelNumeric + 50;

static inline int bendUnits(int stored) {
    if (stored < BendPanelBase) return stored ? stored - 64 : 0;
    const int position = stored - BendPanelBase;
    return position < BendPanelNumeric ? position - BendPanelZero : position - BendPanelNumeric;
}
constexpr unsigned ExplicitPitchZero = 256;

static inline unsigned notePitchStep(unsigned setting) {
    // Keep saved whole notes at 0–127, with the half steps at 128–255.
    const unsigned step = pitchSteps[setting & 127];
    return setting < 128 || setting == ExplicitPitchZero ? step : step + (((step + 4096u) >> 13) * 240u);
}
#include "nord-panel-bank.hpp"
inline unsigned nordPanelIndex(unsigned bank,unsigned group,unsigned key){
 return bank*300+(group==13?276:24*(group-1))+key;
}
inline int nordPanelValue(unsigned idx,unsigned control){
 for(unsigned i=0;i<27;i++)if(control==nordPanelFields[i])return nordPanelValues[idx][i];
 return control==ReleaseTime?64:0;
}
}
