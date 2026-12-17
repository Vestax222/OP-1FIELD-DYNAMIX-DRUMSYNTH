#include "build_r6e_card.h"
#include "dsp.hpp"
using namespace binghi;
extern "C" const Op1fCard op1f_card_dynamixb2 OP1F_NAMED("op1f_card_dynamixb2");

namespace {
constexpr unsigned slots = 8;
unsigned groups[slots][5], monoStamp[slots][KitSize];
using KitEdits = unsigned short[KitSize][ControlCount];
volatile KitEdits padEdits[slots][2];
volatile unsigned kitBank[slots];
volatile unsigned groupNo[slots];
static int octave320[slots];
static unsigned kitFor(unsigned slot){
 unsigned g=groupNo[slot];
 return g<13 ? FirstBankAGroupKit+g : FirstBankBGroupKit+g-13;
}
static constexpr const char* dxNames[]={"A01-04","A05-08","A09-12","A13-16","A17-20","A21-24","A25-28","A29-32","A33-36","A37-40","A41-44","A45-48","A47-50","B01-04","B05-08","B09-12","B13-16","B17-20","B21-24","B25-28","B29-32","B33-36","B37-40","B41-44","B45-48","B47-50"};
volatile unsigned editVersion[slots];
unsigned keptVersion[slots];
bool pendingLoad[slots];
volatile unsigned lastPad[slots], lastVelocity[slots];
volatile unsigned shownSlot, shownFlags;
volatile unsigned bank[slots];
volatile bool editAll[slots];
volatile unsigned char fixedVelocity[slots][KitSize];
constexpr unsigned pageCount = 4;
constexpr unsigned mixPage = 3;
constexpr unsigned formerSettingsPage = 4;
constexpr unsigned clickBlue = 54;
constexpr unsigned redEncoder = 3;
constexpr unsigned clickRed = 54 + redEncoder;
constexpr unsigned clickWhite = clickRed - 1;
constexpr int pageLabelX[] = {14,80,182,250};
constexpr const char* pageNames[] = {"TONE", "BEND+NOISE", "CLICK", "MIX/EQ/DIST"};
struct FieldControl { int id; const char* name; int maximum; };
// Each column is a single encoder. Shift selects the lower faceplate label.
constexpr FieldControl pages[pageCount][2][4] = {
    {{{NotePitch,"PITCH",255},{NordWave,"WAVE",35},{ToneFreq,"FREQ",50},{Decay,"DECAY",50}},
     {{Pan,"PAN",18},{Spectra,"SPECTRA",99},{ToneDyn,"DYN FILTER",9},{ToneCurve,"MODE",6}}},
    {{{BendAmount,"TONE BEND",BendPanelLast},{NoiseDecay,"NOISE DECAY",50},{Cutoff,"NOISE FREQ",50},{Resonance,"NOISE RESONANCE",20}},
     {{BendTime,"TIME",50},{NoiseCurve,"MODE",5},{NoiseDyn,"DYN FILTER",18},{NoiseFilter,"FILT TYPE",7}}},
    {{{Transient,"CLICK LVL",50},{Level,"KEY LEVEL",50},{Attack,"KEY ATTACK",50},{Retrigger,"RETRIG",7}},
     {{ClickType,"CLICK TYPE",11},{Group,"MONO GROUP",4},{ReleaseTime,"KEY RELEASE",50},{RepeatRate,"RETRIG RATE",8}}},
    {{{NoiseLevel,"NOISE LVL",50},{EqGain,"EQ GAIN",18},{Drive,"DIST",50},{-1,"KEY VEL LOCK",127}},
     {{ToneLevel,"TONE LVL",50},{EqFrequency,"EQ FREQ",50},{DriveType,"TYPE",3},{-1,"EDIT ALL KEYS",1}}},
};

const FieldControl& encoderControl(unsigned page, unsigned knob, bool shift) {
    return pages[page][shift && (pages[page][1][knob].id >= 0 || (page==mixPage && knob==redEncoder))][knob];
}

constexpr int waveOrder[]={0,1,2,3,4,5,6,19,20,21,22,23,24,25,7,8,9,10,11,12,13,14,15,16,17,18,35,26,27,28,29,30,31,32,33,34};
constexpr int rateOrder[]={8,0,1,2,3,4,5,6,7};
constexpr int noiseFilterOrder[] = {0, 1, 4, 2, 5, 3, 6, 7};

bool isChoice(int control) {
    return control == NordWave || control == ClickType || control == NoiseFilter ||
        control == ToneCurve || control == NoiseCurve || control == DriveType ||
        control == Group || control == Retrigger || control == RepeatRate;
}

int fieldValue(const FieldControl& control, int raw) {
    switch (control.id) {
    case NordWave: for(int j=1;j<=35;j++)if(waveOrder[j]==raw)return j;return 1;
    case RepeatRate: for(int j=0;j<=8;j++)if(rateOrder[j]==raw)return j;return 1;
    case ClickType: return raw ? limit(raw - 2,0,11) : -1;
    case Spectra: return (raw*100)>>7;
    case NotePitch: return (raw & 127) * 2 + ((raw >> 7) & 1);
    case BendAmount:
        if (raw >= BendPanelBase) return raw - BendPanelBase;
        if (bendUnits(raw) <= 0) return limit(BendPanelZero + bendUnits(raw),0,BendPanelZero);
        return BendPanelNumeric + limit(bendUnits(raw),0,50);
    case NoiseDyn: return signedQuotient(raw * 18 + 63,127);
    case ToneDyn: return signedQuotient(raw * 9 + 63,127);
    case NoiseFilter:
        for (int i = 0; i <= 7; ++i) if (raw == noiseFilterOrder[i]) return i;
        return 0;
    default: break;
    }
    return isChoice(control.id) ? raw : signedQuotient(raw * control.maximum + 63, 127);
}

int storedFieldValue(const FieldControl& control, int position) {
    switch (control.id) {
    case NordWave: return waveOrder[position];
    case RepeatRate: return rateOrder[position];
    case ClickType: return position + 2;
    case Spectra: return (position*128+99)/100;
    case NotePitch: return position ? (position >> 1) + ((position & 1) << 7) : ExplicitPitchZero;
    case BendAmount: return BendPanelBase + position;
    case NoiseDyn: return signedQuotient(position * 127 + 9,18);
    case ToneDyn: return signedQuotient(position * 127 + 8,9);
    case NoiseFilter: return noiseFilterOrder[position];
    default: break;
    }
    return isChoice(control.id) ? position
        : signedQuotient(position * 127 + control.maximum / 2, control.maximum);
}

const char* choiceLabel(int control, int value) {
    constexpr const char* clicks[] = {"NOISE 1","NOISE 2","NOISE 3","PULSE 1","PULSE 2","PULSE 3","HP PULSE 1","HP PULSE 2","HP PULSE 3","CHIRP1","CHIRP2","CHIRP3"};
    constexpr const char* filters[] = {"OFF","LOW 12","LOW 24","BAND 6","BAND 12","HIGH 12","HIGH 24","HI CUT"};
    constexpr const char* toneModes[] = {"EXP 1","LINEAR","EXP 2","EXP 3","GATE","FAST","PUNCH","DYN"};
    constexpr const char* noiseModes[] = {"BLEND","LINEAR","EXP 1","EXP 2","EXP 3","GATE","DYN"};
    constexpr const char* distortions[] = {"OFF","DRUM","SAMPLE","RING"};
    constexpr const char* repeats[] = {"1/4","1/8","1/16","1/32","1/64","1/8T","1/16T","1/32T","SWING 1/8"};
    switch (control) {
    case BendAmount: {
        constexpr const char* fineBend[] = {
            "RISE 9","RISE 8","RISE 7","RISE 6","RISE 5","RISE 4","RISE 3","RISE 2","RISE 1","OFF","FALL 1","FALL 2","FALL 3","FALL 4","FALL 5","FALL 6","FALL 7","FALL 8","FALL 9"
        };
        return value < BendPanelNumeric ? fineBend[value] : value==BendPanelNumeric?"OFF":nullptr;
    }
    case NordWave: return waveOrder[value]==35?"HARMONIC 7":waveNames[waveOrder[value]];
    case ClickType: return clicks[value];
    case NoiseFilter: return filters[value];
    case ToneCurve: return toneModes[value];
    case NoiseCurve: return noiseModes[value];
    case DriveType: return distortions[value];
    case RepeatRate: return repeats[value];
    case Retrigger: return value ? nullptr : "OFF";
    default: return nullptr;
    }
}
bool pageReady;
constexpr char kitKey[] = "dynamix_panel_kit";
constexpr char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
constexpr unsigned legacyKitBytes = 3 + KitSize * (ControlCount + 1);
constexpr unsigned kitBytes = legacyKitBytes + 1;
constexpr unsigned kitChars = (kitBytes * 8 + 5) / 6;
static_assert(kitChars + 2 <= OP1F_VALUE_MOST, "BINGHI kit fits in one kept value");
char kitText[kitChars + 3];
unsigned char kitBytesBuffer[kitBytes];

int maxSetting(unsigned control) {
    switch (control) {
    case Group: return 4;
    case Algorithm: return 127;
    case NoiseFilter: return 7;
    case ClickType: return 13;
    case BendAmount: return BendPanelBase + BendPanelLast;
    case NoiseCurve: return 6;
    case ToneCurve: return 7;
    case ToneWave: return 4;
    case NordWave: return 35;
    case NotePitch: return ExplicitPitchZero;
    case DriveType: return 3;
    case MeasuredProfile: return 0;
    case PlayMode: return 2;
    case Retrigger: return 7;
    case RepeatRate: return 8;
    case MonoPad: return 1;
    default: return 127;
    }
}

void encodeKit(unsigned slot) {
    kitBytesBuffer[0] = 3;
    kitBytesBuffer[kitBytes-1]=groupNo[slot];
    for(unsigned i=0;i<24;i++)kitBytesBuffer[kitBytes-25+i]=fixedVelocity[slot][i];
    kitBytesBuffer[1] = static_cast<unsigned char>(bank[slot] | (editAll[slot] ? 128u : 0u));
    kitBytesBuffer[2] = static_cast<unsigned char>(lastPad[slot]);
    const auto& edits = padEdits[slot][kitBank[slot]];
    unsigned at = 3;
    for (unsigned pad = 0; pad < KitSize; ++pad) {
        for (unsigned control = 0; control < ControlCount; ++control) {
            if(control==MeasuredProfile)continue;
            const unsigned val = edits[pad][control];
            kitBytesBuffer[at++] = static_cast<unsigned char>(val);
            if (control == MeasuredProfile || control == NotePitch)
                kitBytesBuffer[at++] = static_cast<unsigned char>(val >> 8);
        }
    }
    unsigned bits = 0, acc = 0, out = 0;
    kitText[out++] = '"';
    for (unsigned i = 0; i < kitBytes; ++i) {
        acc = (acc << 8) | kitBytesBuffer[i];
        bits += 8;
        while (bits >= 6) {
            bits -= 6;
            kitText[out++] = digits[(acc >> bits) & 63u];
        }
    }
    if (bits) kitText[out++] = digits[(acc << (6 - bits)) & 63u];
    kitText[out++] = '"';
    kitText[out] = 0;
}

int decodeDigit(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    return c == '+' ? 62 : c == '/' ? 63 : -1;
}

bool decodeKit(unsigned slot, int size) {
    constexpr int legacyKitChars = (legacyKitBytes * 8 + 5) / 6;
    if ((size != kitChars + 2 && size != legacyKitChars + 2) ||
        kitText[0] != '"' || kitText[size - 1] != '"') return false;
    unsigned bits = 0, acc = 0, out = 0;
    for (int i = 1; i < size - 1; ++i) {
        const int digit = decodeDigit(kitText[i]);
        if (digit < 0) return false;
        acc = (acc << 6) | static_cast<unsigned>(digit);
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            kitBytesBuffer[out++] = static_cast<unsigned char>(acc >> bits);
        }
    }
    const bool extended = kitBytesBuffer[0] == 3;
    if (out != (extended ? kitBytes : legacyKitBytes) ||
        (!extended && kitBytesBuffer[0] != 1) || (kitBytesBuffer[1] & 127) > formerSettingsPage || kitBytesBuffer[2] >= KitSize)
        return false;
    unsigned at = 3;
    const unsigned back = kitBank[slot] ^ 1u;
    for (unsigned pad = 0; pad < KitSize; ++pad) {
        for (unsigned control = 0; control < ControlCount; ++control) {
            if(control==MeasuredProfile){padEdits[slot][back][pad][control]=0;continue;} unsigned val = kitBytesBuffer[at++];
            if (control == MeasuredProfile || (extended && control == NotePitch))
                val |= static_cast<unsigned>(kitBytesBuffer[at++]) << 8;
            if (!extended && control == NotePitch && val > 128) return false;
            if (val > 1u + static_cast<unsigned>(maxSetting(control))) return false;
            padEdits[slot][back][pad][control] = static_cast<unsigned short>(val);
        }
    }
    if(!extended || kitBytesBuffer[kitBytes-1]>=26)return false;
    for(unsigned i=0;i<24;i++)if(kitBytesBuffer[kitBytes-25+i]>127)return false;
    for(unsigned i=0;i<24;i++)fixedVelocity[slot][i]=kitBytesBuffer[kitBytes-25+i];
    groupNo[slot]=kitBytesBuffer[kitBytes-1];
    lastPad[slot] = kitBytesBuffer[2];
    const unsigned savedPage = kitBytesBuffer[1] & 127;
    bank[slot] = savedPage == formerSettingsPage ? mixPage : savedPage;
    editAll[slot] = (kitBytesBuffer[1] & 128) != 0;
    __asm__ __volatile__("" ::: "memory");
    kitBank[slot] = back;
    return true;
}

void serviceStorage() {
    for (unsigned slot = 0; slot < slots; ++slot) {
        if (pendingLoad[slot]) {
            pendingLoad[slot] = false;
            const int size = op1f_value_get(&op1f_card_dynamixb2, OP1F_KEEP_DRUM, slot, kitKey, kitText, sizeof(kitText));
            if (!decodeKit(slot, size)) {
                const unsigned back = kitBank[slot] ^ 1u;
                for (unsigned pad = 0; pad < KitSize; ++pad)
                    for (unsigned control = 0; control < ControlCount; ++control)
                        padEdits[slot][back][pad][control] = 0;
                groupNo[slot]=0;
                for(unsigned i=0;i<24;i++)fixedVelocity[slot][i]=0;
                lastPad[slot] = 0;
                bank[slot] = 0;
                editAll[slot] = false;
                kitBank[slot] = back;
            }
            keptVersion[slot] = editVersion[slot];
            continue;
        }
        const unsigned current = editVersion[slot];
        if (current == keptVersion[slot]) continue;
        encodeKit(slot);
        if (op1f_value_set(&op1f_card_dynamixb2, OP1F_KEEP_DRUM, slot, kitKey, kitText) == 0)
            keptVersion[slot] = current;
    }
}

int value(unsigned slot, unsigned pad, unsigned control) {
    const unsigned kit = kitFor(slot);
    const bool melodic = melodicKit(kit);
    const unsigned stored = padEdits[slot][kitBank[slot]][melodic && editAll[slot] ? 0 : pad][control];
    if ((kit >= FirstBankAGroupKit && kit < FirstBankAGroupKit + NordPanelGroupCount) ||
        (kit >= FirstBankBGroupKit && kit < FirstBankBGroupKit + NordPanelGroupCount)) {
        const unsigned bank = kit >= FirstBankBGroupKit;
        const unsigned first = bank ? FirstBankBGroupKit : FirstBankAGroupKit;
        const unsigned index = nordPanelIndex(bank, kit - first + 1, pad);
        if (control == MeasuredProfile) return 0;
        if(!stored && control==ReleaseTime)return 64;
        if(!stored && control==Attack)return 0;
        return stored ? static_cast<int>(stored - 1) : nordPanelValue(index, control);
    }
    return stored ? int(stored-1) : nordPanelValue(pad,control);
}

constexpr int toneModeOrder[] = {0,2,3,1,6,4,5};
constexpr int noiseModeOrder[] = {0,2,3,4,1,5};

int decayModeCount(bool tone) {
    return tone ? sizeof(toneModeOrder)/sizeof(toneModeOrder[0])
                : sizeof(noiseModeOrder)/sizeof(noiseModeOrder[0]);
}

int decayModePosition(unsigned slot, unsigned pad, int control) {
    const bool tone = control == ToneCurve;
    const int mode = value(slot,pad,control);
    const int soft = value(slot,pad,tone ? ToneSoft : NoiseSoft);
    const int count = decayModeCount(tone);
    if (mode == (tone ? 7 : 6))
        return count + signedQuotient(soft * 50 + 63,127);
    const int* order = tone ? toneModeOrder : noiseModeOrder;
    for (int i = 0; i < count; ++i) if (mode == order[i]) return i;
    return 0;
}

unsigned profilePitch(unsigned){return 0;}


int pitchPosition(unsigned slot, unsigned pad) {
    const int raw = value(slot,pad,NotePitch);
    if (melodicKit(kitFor(slot)))
        return limit(((raw & 127) + static_cast<int>(pad)) * 2 + ((raw >> 7) & 1),0,255);
    if(raw==ExplicitPitchZero)return 0;
    if (raw) return (raw & 127) * 2 + ((raw >> 7) & 1);
    const unsigned profile = value(slot,pad,MeasuredProfile);
    if (value(slot,pad,NordWave)) return 0;
    const unsigned root = profilePitch(profile);
    if (!root) return profile ? 114 : 0;
    unsigned low = 0, high = 255;
    while (low < high) {
        const unsigned mid = (low + high) / 2;
        if (notePitchStep((mid >> 1) + ((mid & 1) << 7)) < root) low = mid + 1;
        else high = mid;
    }
    const auto step = [](unsigned halfNote) { return notePitchStep((halfNote >> 1) + ((halfNote & 1) << 7)); };
    if (low && root < step(low) && step(low) - root > root - step(low - 1)) --low;
    return low;
}

bool usesFittedVoice(unsigned slot, unsigned pad) {
    return value(slot,pad,MeasuredProfile) && !value(slot,pad,NordWave);
}

int toneFrequencyPosition(unsigned slot, unsigned pad, const FieldControl& control) {
    const int raw = value(slot,pad,control.id);
    // Older fitted patches store zero for an open filter.
    return usesFittedVoice(slot,pad) && !raw ? control.maximum : fieldValue(control,raw);
}

int panelValue(unsigned slot, unsigned pad, const FieldControl& control) {
    if (control.id == ToneFreq) return toneFrequencyPosition(slot,pad,control);
    if (control.id == Transient && value(slot,pad,ClickType) < 2) return 0;
    return fieldValue(control,value(slot,pad,control.id));
}

bool controlAvailable(unsigned slot, unsigned pad, int control) {
    switch (control) {
    case Spectra: {
        const int wave = value(slot,pad,NordWave);
        return wave != 1 && wave != 7; // A1 and t1 have no Spectra parameter.
    }
    case ToneFreq:
    case ToneDyn:
        return value(slot,pad,NordWave) != 1;
    default:
        return control >= 0;
    }
}

// A fitted half-life is separate from the editable decay knob.
static inline int fittedHalfLife(unsigned,unsigned,bool){return 0;}


void paintDot(void* canvas, int x, int y, int size, unsigned colour) {
    const int inset = size >= 6 ? 2 : 1;
    if (size <= 2) {
        op1f_paint_box(canvas, x, y, size, size, colour);
        return;
    }
    op1f_paint_box(canvas, x + inset, y, size - inset * 2, size, colour);
    op1f_paint_box(canvas, x, y + inset, size, size - inset * 2, colour);
    if (size >= 6)
        op1f_paint_box(canvas, x + 1, y + 1, size - 2, size - 2, colour);
}

constexpr int parameterTextScale = 1;

void printPan(void* canvas, int x, int y, int step, unsigned colour) {
    constexpr const char* panNames[] = {
        "LEFT 9","LEFT 8","LEFT 7","LEFT 6","LEFT 5","LEFT 4","LEFT 3","LEFT 2","LEFT 1",
        "CENTER",
        "RIGHT 1","RIGHT 2","RIGHT 3","RIGHT 4","RIGHT 5","RIGHT 6","RIGHT 7","RIGHT 8","RIGHT 9"
    };
    op1f_paint_text(canvas, x, y, panNames[step], colour, parameterTextScale);
}

void printValue(void* canvas, int x, int y, int value, unsigned colour, int half = -1) {
    char text[9], reversed[5];
    unsigned length = 0, count = 0;
    if (value < 0) { text[length++] = '-'; value = -value; }
    do {
        const int next = quotient(value,10);
        reversed[count++] = '0' + value - next * 10;
        value = next;
    } while (value && count < sizeof(reversed));
    while (count) text[length++] = reversed[--count];
    if (half >= 0) {
        text[length++] = '.';
        text[length++] = half ? '5' : '0';
    }
    text[length] = 0;
    op1f_paint_text(canvas, x, y, text, colour, parameterTextScale);
}
}

static constexpr short fallMeasured[]={15568,16278,16975,17658,18324,18974,19605,20218,20812,21309,21792,22259,22711,23149,23571,23979,24371,24750,25114,25464,25800,26123,26433,26730,27014,27287,27548,27798,28037,28265,28483,28692,28891,29081,29262,29435,29599,29756,29906,30048,30184,30313,30436,30553,30665,30771,30872,30967,31059,31145,31228,31306,31380,31421,31461,31500,31538,31574,31610,31644,31677,31710,31741,31772,31802,31830,31858,31886,31912,31937,31962,31986,32010,32032,32054,32076,32096,32116,32136,32155,32173,32191,32208,32225,32241,32257,32272,32287,32302,32316,32329,32342,32355,32368,32380,32391,32403,32414,32424,32435,32445,32454,32464,32473,32482,32490,32499,32507,32515,32522,32530,32537,32544,32551,32557,32564,32570,32576,32582,32588,32593,32599,32604,32609,32614,32618,32623,32627};
#include "b321.inc"
#ifdef TRAIN
static int cal[44][6];
static int model[36][8];
static int env320[44][7];
#else
#include "cal.inc"
#include "models.inc"
#include "env.inc"
#endif
struct Section {
 int x1,x2,y1,y2;
 int tick(int x,const short *b){
  int y=limit((x*b[0]+x1*b[1]+x2*b[2]+y1*b[3]+y2*b[4]+8192)>>14,-16384,16383);
  x2=x1;x1=x;y2=y1;y1=y;return y;
 }
};
// Shared coefficients only. The voice has no access to the identity of the preset.
static int rateAt(int raw,int soft,int force,int release){
 int x=limit(raw*128-soft*(127-force),0,127*128);
 int n=x>>7,f=x&127;
 int rate=fall[n]+(((fall[limit(n+1,0,127)]-fall[n])*f+64)>>7);
 if(x<(12<<7))rate+=((12<<7)-x)*2;
 return limit((rate*(release<64?256+(64-release)*8:256-(release-64)*3)+128)>>8,1,16000);
}
static unsigned interval320(unsigned beat,int rate,unsigned number){
 if(rate==8)return beat;
 if(rate==7)return (number&1)?quotient(beat*2,3):beat-quotient(beat*2,3);
 return quotient(beat,repeatsPerBeat[limit(rate,0,6)]);
}
struct B2 {
 unsigned pending,prior,vel,pad,stamp,group,age,rng,phase,inc,beat,next;
 int shift,filtered,nextVelocity,secondWet;
 int clickSmooth,retention,oct,attackInc,attackGain,tilt,spread; unsigned repeatNumber;
 int left,right,tone,noise,click,tl,nl,eq,bend,env,stop,held,repeats,memTone,p[ControlCount];
 Section first,second;
 void strike(){
  age=eq=stop=0;env=32767;first=second=Section{};
  int force=vel;
  int wave=limit(p[NordWave],1,35);
  auto m=model[wave];auto nf=model[limit(p[NoiseFilter],0,7)];
  int gain=(wave>=30&&wave<=32)?36:wave>=33?64:wave>=19&&wave<=25?152:128;
  int driveV=(force*(192+force/2)+128)>>8;
  int excite=(driveV*3+response[(limit(wave,1,34)-1)*128+force])>>2;
  tone=limit((((p[ToneLevel]*excite*gain)>>7)*(256+m[0]))>>8,0,30000);
  noise=limit((p[NoiseLevel]*driveV*(256+nf[1]))>>8,0,30000);
  int ct=limit(p[ClickType]-2,0,11);
  int cv=(force*(128+force)+128)>>8;
  click=p[ClickType]<2?0:limit((p[Transient]*cv*((ct<3?295:438)+model[ct][6]))>>8,0,30000);
  tl=rateAt(p[Decay],p[ToneCurve]==7?p[ToneSoft]:0,force,p[ReleaseTime]);
  nl=rateAt(p[NoiseDecay],p[NoiseCurve]==6?p[NoiseSoft]:0,force,p[ReleaseTime]);
  // Shared wave and noise-filter response, evaluated only on a strike.
  auto tc=cal[wave];auto nc=cal[36+limit(p[NoiseFilter],0,7)];
  int tg=256+((tc[0]*(p[ToneFreq]-64)+tc[1]*(force-80)+tc[2]*(p[Spectra]-64))>>6);
  int ng=256+((nc[0]*(p[Cutoff]-64)+nc[1]*(force-80)+nc[2]*(p[Resonance]-64))>>6);
  tone=limit((tone*limit(tg,48,512))>>8,0,30000);noise=limit((noise*limit(ng,48,512))>>8,0,30000);
  attackGain=p[Attack]?0:32768;
  attackInc=p[Attack]?limit(quotient(32768,8+p[Attack]*p[Attack]/2),1,32768):0;
  // Taper shared color corrections at the ends so the whole knob remains useful.
  shift=((nf[2]+((nc[3]*(p[Cutoff]-64)+nc[4]*(p[Resonance]-64)+nc[5]*(force-80))>>6))*p[Cutoff]*(127-p[Cutoff]))>>12;
  tilt=(limit(m[3],-30,30)*p[ToneFreq]*(127-p[ToneFreq]))>>12;
  spread=(m[7]*p[Spectra]*(127-p[Spectra]))>>12;
  int b=bendUnits(p[BendAmount]);
  // Fine downwards and steep positive sweeps are different regions of the panel.
  // Continuous depth over numeric bend settings 9..50, including 21->22.
  int depth=b<=0?b*106:b<=9?66*b:b<=15?594+108*(b-9):b<=20?1242+295*(b-15):2717+109*(b-20);
  depth=(depth*(256+tc[3]))>>8;
  int time=limit(p[BendTime],0,127);
  retention=fallMeasured[time];
  if(time>110)retention+=(time-110)*7;
  tl=limit(tl*(256+m[4])>>8,1,16000);
  nl=limit(nl*(256+nf[5])>>8,1,16000);
  tl=limit((tl*(256+((tc[4]*(p[Decay]-64)+tc[5]*(force-80))>>6)))>>8,1,16000);
  phase=0;inc=(notePitchStep(limit(p[NotePitch]==ExplicitPitchZero?0:p[NotePitch],0,255))>>14)*2731;
  if(oct>0)inc=limit(int(inc),0,0x3fffffff>>oct)<<oct;
  if(oct<0)inc>>=-oct;
  memTone=clickSmooth=filtered=0;secondWet=-1;
  bend=limit((depth*force)>>7,-960,6000);
 }
};
static_assert(sizeof(B2)<=2120,"state");
extern "C" void binghi_reset(unsigned, unsigned, void*) OP1F_NAMED("binghi_reset");
extern "C" void binghi_reset(unsigned, unsigned, void* state) {
 auto& v=*static_cast<B2*>(state);
 v.pending=v.left=v.right=v.tone=v.noise=v.click=v.held=v.repeats=0;
}

static constexpr unsigned char map50[]={0,0,3,3,5,5,5,8,8,10,10,10,13,13,15,15,15,18,18,18,20,20,23,23,23,25,25,28,28,28,30,30,33,33,33,36,36,38,38,38,41,41,43,43,43,46,46,48,48,48,51,51,51,53,53,56,56,56,58,58,61,61,61,64,64,66,66,66,69,69,71,71,71,74,74,76,76,76,79,79,79,81,81,84,84,84,86,86,89,89,89,91,91,94,94,94,97,97,99,99,99,102,102,104,104,104,107,107,109,109,109,112,112,112,114,114,117,117,117,119,119,122,122,122,124,124,127,127};
static constexpr unsigned char map18[]={0,0,0,0,7,7,7,7,7,7,7,14,14,14,14,14,14,14,21,21,21,21,21,21,21,28,28,28,28,28,28,28,35,35,35,35,35,35,35,42,42,42,42,42,42,42,49,49,49,49,49,49,49,56,56,56,56,56,56,56,64,64,64,64,64,64,64,64,71,71,71,71,71,71,71,78,78,78,78,78,78,78,85,85,85,85,85,85,85,92,92,92,92,92,92,92,99,99,99,99,99,99,99,106,106,106,106,106,106,106,113,113,113,113,113,113,113,120,120,120,120,120,120,120,127,127,127,127};
static constexpr unsigned char map9[]={0,0,0,0,0,0,0,0,15,15,15,15,15,15,15,15,15,15,15,15,15,15,29,29,29,29,29,29,29,29,29,29,29,29,29,29,43,43,43,43,43,43,43,43,43,43,43,43,43,43,57,57,57,57,57,57,57,57,57,57,57,57,57,57,71,71,71,71,71,71,71,71,71,71,71,71,71,71,85,85,85,85,85,85,85,85,85,85,85,85,85,85,99,99,99,99,99,99,99,99,99,99,99,99,99,99,113,113,113,113,113,113,113,113,113,113,113,113,113,113,127,127,127,127,127,127,127,127};
static constexpr unsigned char map20[]={0,0,0,0,6,6,6,6,6,6,13,13,13,13,13,13,19,19,19,19,19,19,19,25,25,25,25,25,25,32,32,32,32,32,32,38,38,38,38,38,38,38,44,44,44,44,44,44,51,51,51,51,51,51,57,57,57,57,57,57,57,64,64,64,64,64,64,70,70,70,70,70,70,70,76,76,76,76,76,76,83,83,83,83,83,83,89,89,89,89,89,89,89,95,95,95,95,95,95,102,102,102,102,102,102,108,108,108,108,108,108,108,114,114,114,114,114,114,121,121,121,121,121,121,127,127,127,127};
static constexpr unsigned char map99[]={0,0,2,3,4,4,6,7,8,9,9,11,12,13,13,15,16,17,18,18,20,21,22,22,24,25,26,27,27,29,30,31,32,32,34,35,36,36,38,39,40,41,41,43,44,45,45,47,48,49,50,50,52,53,54,54,56,57,58,59,59,61,62,63,64,64,66,67,68,68,70,71,72,73,73,75,76,77,77,79,80,81,82,82,84,85,86,86,88,89,90,91,91,93,94,95,96,96,98,99,100,100,102,103,104,105,105,107,108,109,109,111,112,113,114,114,116,117,118,118,120,121,122,123,123,125,126,127};
static void canonical320(int *p){
 p[Pan]=map18[p[Pan]&127];
 p[EqGain]=map18[p[EqGain]&127];
 p[NoiseDyn]=map18[p[NoiseDyn]&127];
 p[ToneDyn]=map9[p[ToneDyn]&127];
 p[Resonance]=map20[p[Resonance]&127];
 p[Spectra]=map99[p[Spectra]&127];
 p[ToneFreq]=map50[p[ToneFreq]&127];
 p[Decay]=map50[p[Decay]&127];
 p[ToneSoft]=map50[p[ToneSoft]&127];
 p[NoiseSoft]=map50[p[NoiseSoft]&127];
 p[BendTime]=map50[p[BendTime]&127];
 p[NoiseDecay]=map50[p[NoiseDecay]&127];
 p[Cutoff]=map50[p[Cutoff]&127];
 p[Transient]=map50[p[Transient]&127];
 p[Level]=map50[p[Level]&127];
 p[Attack]=map50[p[Attack]&127];
 p[ReleaseTime]=map50[p[ReleaseTime]&127];
 p[NoiseLevel]=map50[p[NoiseLevel]&127];
 p[ToneLevel]=map50[p[ToneLevel]&127];
 p[EqFrequency]=map50[p[EqFrequency]&127];
 p[Drive]=map50[p[Drive]&127];
 if(p[ClickType]<2){p[Transient]=0;p[ClickType]=2;}
 if(p[NordWave]==1){p[ToneFreq]=127;p[ToneDyn]=0;}
 if(p[NordWave]==1||p[NordWave]==7)p[Spectra]=0;
}
static inline int bodyGain320(int modelIndex,int block){
 auto y=env320[modelIndex];
 if(block>=252)return 256+y[6];
 int i=block<4?0:block<12?1:block<28?2:block<60?3:block<124?4:5;
 int f=block+4-(4<<i);
 return 256+y[i]+(((y[i+1]-y[i])*f)>>(i+2));
}
static void runVoice(const Op1fDrumVoiceBlock* block) {
 auto& v=*static_cast<B2*>(block->state);
 unsigned slot=block->slot;
 int* p=v.p;
 int oldFade=limit(v.stop,0,6);
 if(block->frames!=128){for(unsigned i=0;i<2*block->frames;i++)block->out[i]=0;return;}
 if((block->events&OP1F_VOICE_FRESH)&&!(block->events&OP1F_VOICE_BEGINS))binghi_reset(0,0,&v);
 if(block->events&OP1F_VOICE_BEGINS){
  v.held=v.repeats=0;v.pending=1; v.prior=block->step;v.nextVelocity=limit(block->velocity>>24,1,127);
 // Use the pitch-settling block to finish the actual old waveform.
 if(!(v.tone|v.noise|v.click)){
  v.left=v.right=0;
  for(unsigned i=0;i<256;i++)block->out[i]=0;
  return;
 }
 v.stop=1;
 }else if(v.pending){
 v.pending=0;
 unsigned pad=block->key;
 {
 v.pad=lastPad[slot]=pad;
 v.vel=v.nextVelocity;
 if(fixedVelocity[slot][pad])v.vel=fixedVelocity[slot][pad];
 lastVelocity[slot]=v.vel;
 unsigned g=groupNo[slot],idx=nordPanelIndex(g>=13,g%13+1,pad);
 for(unsigned i=0;i<ControlCount;i++)p[i]=0;
 p[Attack]=0;p[ReleaseTime]=64;p[PlayMode]=OneShot;p[MonoPad]=0;
 for(unsigned i=0;i<sizeof(nordPanelFields)/sizeof(*nordPanelFields);i++)p[nordPanelFields[i]]=nordPanelValues[idx][i];
 auto& edits=padEdits[slot][kitBank[slot]][pad];
 for(unsigned i=0;i<ControlCount;i++)if(edits[i])p[i]=edits[i]-1;
 canonical320(p);
 v.oct=octave320[slot];
 v.stamp=++monoStamp[slot][pad];
 p[Group]=limit(p[Group],0,4);v.group=++groups[slot][p[Group]];
 v.held=1;v.repeats=p[Retrigger];v.beat=block->period?(block->period>>12)*3:44100;
 v.repeatNumber=1;v.next=v.repeats?interval320(v.beat,p[RepeatRate],1):0;
 v.rng=0x4915341u;
 v.strike();
 }}
 if(block->events&OP1F_VOICE_CUT){v.stop=1;v.held=v.repeats=0;}
 if(v.held&&(block->events&OP1F_VOICE_ENDS)){
  v.held=0;if(p[PlayMode]!=OneShot){v.stop=2;v.repeats=0;}
 }
 if(v.repeats&&v.age*2>=v.next){
  unsigned late=v.age*2-v.next;--v.repeats;v.strike();v.next=interval320(v.beat,p[RepeatRate],++v.repeatNumber)-late;
 }
 if(!(v.tone|v.noise|v.click)){
  if(v.held&&p[PlayMode]==Loop)v.strike();
  else{
   if(v.repeats)v.age+=64;
   v.left=v.right=0;
   for(unsigned i=0;i<256;i++)block->out[i]=0;
   return;
  }
 }
 if((p[MonoPad]&&v.stamp!=monoStamp[slot][v.pad])||(p[Group]&&v.group!=groups[slot][p[Group]])){
  // A new hit may choke a bass voice near a waveform peak.
  // Keep the oscillator running through a four-block raised cosine.
  if(v.stop!=1 && v.stop<3)v.stop=v.age?3:1;
  v.held=v.repeats=0;
 }
 if(v.stop==1 && !v.age){
  v.tone=v.noise=v.click=v.left=v.right=0;
  for(unsigned i=0;i<256;i++)block->out[i]=0;
  return;
 }
 int t=v.tone,h=v.noise,c=v.click;
 int dyn=(int(v.vel)*v.env)>>15;
 int cut=limit(p[Cutoff]+v.shift+((p[NoiseDyn]-64)*dyn>>6),0,127);
 int mode=limit(p[NoiseFilter],0,7);
 auto coeff=filterBank+5*((limit(mode-1,0,6)*128+cut)*9+limit((p[Resonance]+8)>>4,0,8));
 int rel=v.stop==2?fall[limit(p[ReleaseTime],0,127)]:0;
 int tl=limit(v.tl+rel+((v.tl*(7-p[ToneCurve]))>>4),1,32767);
 int nl=limit(v.nl+rel+((v.nl*(6-p[NoiseCurve]))>>4),1,32767);
 int dt=v.stop==1?0:limit((t*tl>>15)+1,0,t);
 int dh=v.stop==1?0:limit((h*nl>>15)+1,0,h);
 int b=v.bend;v.bend=b*v.retention>>15;
 unsigned step=v.inc+(v.inc>>10)*b;
 unsigned slope=(v.inc>>16)*(v.bend-b);
 int pan=limit(p[Pan],0,127),gain=limit(p[Level],0,127);
 // Quadratic pan compensation keeps hard pans below Q1.31 and restores center gain.
 int gl=((127-pan)*gain*(128+pan))>>5,gr=(pan*gain*(255-pan))>>5;
 int drive=limit(p[Drive],0,127),eg=p[EqGain]-64,ec=128+limit(p[EqFrequency],0,127)*104;
 auto ck=attack+limit(p[ClickType]-2,0,11)*1024;
 int l=v.left,r=v.right;
 int bright=limit(p[ToneFreq]+v.tilt+(((127-p[ToneFreq]-v.tilt)*p[ToneDyn]*dyn)>>14),0,127);
 int sp=limit(p[Spectra]+v.spread,0,127);
 int wi=limit(p[NordWave],1,35)-1; unsigned phaseBits=bits321[wi]; auto table=spectral+offset321[wi]+2*(sp>>5);
 int sw=sp&31, early=v.env>>7,mem=v.memTone;
 unsigned q=v.phase;
 int alpha=limit(256+bright*bright,256,16384);
 int* buf=block->out+192;
 if(t){
  int w0=(32-sw)*early,w1=(32-sw)*(256-early);
  int w2=sw*early,w3=sw*(256-early);
  // Interpolate the amount of smoothing with pitch, protecting the sub-bass range.
  int smooth=limit(int(v.inc>>5)-12400,3072,32768);
  int filtered=v.filtered;
  int level=t,loss=dt;
  if(v.age<128 && v.inc<1200000u){
   level=v.age?t>>1:0;
   loss=level-(v.age?t-dt:(t-dt)>>1);
  }
  int start=limit((level*bodyGain320(p[NordWave],v.age>>6))>>8,0,32000);
  loss=start-limit(((level-loss)*bodyGain320(p[NordWave],(v.age>>6)+1))>>8,0,32000);
  level=start;
  for(int i=0;i<64;i++){
   auto a=table+10*(q>>phaseBits);
   int x=(a[0]*w0+a[1]*w1+a[2]*w2+a[3]*w3)>>13;
   filtered+=((x-filtered)*smooth)>>15;
   x=filtered;
   mem+=(x-mem)*alpha>>14;
   int body=(mem*3+x)>>2;
   buf[i]=body*(level-((loss*i)>>6))>>14;
   q+=step;step+=slope;
  }
  v.filtered=filtered;
 }else for(int i=0;i<64;i++)buf[i]=0;
 if(h){
  int target=mode>=4&&mode<=6?limit((cut-26)*32,0,256):0;
  int wet=v.secondWet<0?target:v.secondWet, delta=target-wet;
  v.secondWet=target;
  bool running=target||wet;
  int mix=wet*64;
  int level=limit(h*bodyGain320(36+mode,v.age>>6)>>8,0,32000);
  int loss=level-limit((h-dh)*bodyGain320(36+mode,(v.age>>6)+1)>>8,0,32000);
  for(int i=0;i<64;i++){
   v.rng=v.rng*1664525u+1013904223u;
   int x=int(v.rng)>>18;
   if(mode)x=v.first.tick(x,coeff);
   if(running){
    int z=v.second.tick(x,coeff);
    mix+=delta;
    x+=((z-x)*mix)>>14;
   }
   if(mode==7)x=x*2;
   buf[i]+=limit(x,-32768,32767)*(level-((loss*i)>>6))>>14;
  }
  if(!running)v.second=Section{};
 }
 if(c){
  for(int i=0;i<64;i++){
   int pos=int(v.age)+i-32;
   int sample=pos<0?0:ck[pos];
   if(pos>=0&&pos<8)sample=(sample*pos)>>3;
   v.clickSmooth+=((sample-v.clickSmooth)*(96+int(v.vel)))>>8;
   sample=v.clickSmooth;
   int click=sample*c>>14;
    if(v.age==960)click=click*(63-i)>>6;
    buf[i]+=click;}
 }
 int attackGain=v.attackGain;
 bool finish=v.stop==1 || (t==dt && h==dh && (!c || v.age>=960)) || (v.repeats && (v.age+64)*2>=v.next);
 static constexpr unsigned short shape[]={32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32743,32671,32552,32388,32182,31933,31644,31317,30953,30553,30120,29654,29158,28633,28080,27501,26898,26272,25624,24958,24273,23571,22855,22125,21383,20631,19871,19103,18330,17553,16774,15994,15215,14438,13665,12897,12137,11385,10643,9913,9197,8495,7810,7144,6496,5870,5267,4688,4135,3610,3114,2648,2215,1815,1451,1124,835,586,380,216,97,25,0,0,88,368,808,1408,2144,3024,4016,5120,6312,7600,8952,10368,11824,13328,14848,16384,17912,19440,20936,22400,23808,25168,26448,27648,28744,29744,30616,31360,31952,32400,32672,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768,32768};
 static constexpr unsigned short choke[]={32768,32767,32763,32757,32748,32737,32723,32707,32688,32667,32644,32618,32589,32558,32525,32489,32451,32410,32367,32321,32273,32223,32170,32115,32057,31997,31935,31870,31803,31733,31662,31588,31511,31432,31352,31268,31183,31095,31005,30913,30819,30722,30623,30522,30419,30314,30207,30097,29986,29872,29757,29639,29519,29398,29274,29148,29021,28892,28760,28627,28492,28355,28216,28076,27934,27789,27644,27496,27347,27196,27044,26890,26734,26577,26418,26258,26096,25932,25768,25602,25434,25265,25095,24923,24750,24576,24401,24224,24046,23867,23687,23506,23323,23140,22956,22770,22584,22397,22208,22019,21829,21639,21447,21255,21061,20868,20673,20478,20282,20086,19889,19692,19494,19295,19096,18897,18698,18498,18297,18097,17896,17695,17493,17292,17090,16889,16687,16485,16283,16081,15879,15678,15476,15275,15073,14872,14671,14471,14270,14070,13871,13672,13473,13274,13076,12879,12682,12486,12290,12095,11900,11707,11513,11321,11129,10939,10749,10560,10371,10184,9998,9812,9628,9445,9262,9081,8901,8722,8544,8367,8192,8018,7845,7673,7503,7334,7166,7000,6836,6672,6510,6350,6191,6034,5878,5724,5572,5421,5272,5124,4979,4834,4692,4552,4413,4276,4141,4008,3876,3747,3620,3494,3370,3249,3129,3011,2896,2782,2671,2561,2454,2349,2246,2145,2046,1949,1855,1763,1673,1585,1500,1416,1336,1257,1180,1106,1035,965,898,833,771,711,653,598,545,495,447,401,358,317,279,243,210,179,150,124,101,80,61,45,31,20,11,5,1,0};
 static constexpr unsigned short finishFade[]={32768,32746,32682,32574,32423,32231,31996,31721,31405,31050,30656,30225,29758,29256,28720,28153,27555,26928,26274,25594,24891,24167,23423,22661,21884,21094,20292,19481,18663,17840,17014,16188,15363,14542,13727,12919,12122,11337,10565,9810,9072,8353,7656,6981,6331,5707,5110,4541,4002,3494,3018,2575,2165,1790,1450,1144,875,642,445,284,159,70,18,0,27934,27772,27575,27343,27076,26776,26443,26079,25684,25261,24809,24331,23829,23302,22753,22184,21596,20991,20371,19736,19089,18432,17766,17093,16416,15734,15051,14368,13687,13009,12336,11669,11010,10361,9723,9098,8486,7889,7308,6745,6200,5674,5168,4684,4221,3781,3364,2971,2602,2257,1937,1642,1372,1126,906,711,540,393,270,171,95,42,10,0,16283,16071,15840,15590,15323,15039,14739,14424,14095,13754,13402,13038,12666,12285,11897,11503,11103,10700,10295,9887,9479,9071,8665,8261,7860,7463,7072,6686,6308,5936,5573,5219,4874,4540,4215,3902,3601,3311,3033,2768,2515,2275,2048,1834,1633,1445,1269,1107,957,819,693,580,478,387,307,237,177,127,86,54,29,13,3,0,4692,4549,4402,4252,4100,3946,3790,3634,3477,3321,3165,3010,2857,2706,2557,2411,2268,2128,1992,1860,1732,1609,1490,1376,1266,1162,1063,969,880,796,718,644,576,512,453,399,349,304,263,226,192,163,136,113,93,76,61,48,37,28,21,16,11,8,5,3,2,1,0,0,0,0,0,0};
 int part=oldFade>=3?oldFade-3:0;
 auto edge=finish?finishFade+64*part:v.stop>=3?choke+64*(v.stop-3):shape+(v.age?0:128);
 int type=p[DriveType],eq=v.eq;
 int bits=(drive>>4)+1;
 for(int i=0;i<64;i++){
  int y=limit(buf[i],-65535,65535);
  eq+=ec*(y-eq)>>14;y+=(y-eq)*eg>>6;
  if(drive && type){
   y+=y*drive>>5;
   if(type==2)y=(y>>bits)*(1<<bits);
   else if(type==3)y=(y>>3)*sine[(v.age+i)*31&2047]>>11;
  }
  y=limit(y,-32768,32767);
  if(attackGain<32768){
   y=y*attackGain>>15;attackGain=limit(attackGain+v.attackInc,0,32768);
  }
  y=limit(y+(y>>2),-32768,32767);
  y=(y*edge[i])>>15;
  int L=y*gl,R=y*gr;
  block->out[4*i]=(l>>1)+(L>>1);block->out[4*i+1]=(r>>1)+(R>>1);
  block->out[4*i+2]=l=L;block->out[4*i+3]=r=R;
 }
 v.eq=eq;v.attackGain=attackGain;
 v.phase=q;v.memTone=mem;
 v.left=l;v.right=r;v.age+=64;v.tone-=dt;v.noise-=dh;
 if(v.stop>=3 && ++v.stop==7)v.stop=1;
 if(v.stop==1)v.tone=v.noise=0;
 if(v.age>=1024||v.stop==1)v.click=0;
 v.env=v.env*32100>>15;
}
struct Track {unsigned age,weight;};
static Track tracked[8][8];
static unsigned serial[8];
extern "C" unsigned binghi_render(const Op1fDrumVoiceBlock*) OP1F_NAMED("binghi_render");
extern "C" unsigned binghi_render(const Op1fDrumVoiceBlock* b){
 if(!b||!b->out)return 0;
 if(b->bytes<sizeof(*b)||!b->state||b->frames!=128||b->key>=24||b->voice>=8||b->slot>=8){
  for(unsigned i=0;i<b->frames*2;i++)b->out[i]=0;
  return 0;
 }
 auto &v=*static_cast<B2*>(b->state);
 auto row=tracked[b->slot];auto& self=row[b->voice];
 if(b->events&OP1F_VOICE_BEGINS){
  self.age=0;unsigned count=0,least=~0u,pick=0;
  for(unsigned i=0;i<8;i++)if(row[i].age){
   ++count;if(row[i].weight<least){pick=i;least=row[i].weight;}
  }
  if(count>=6)row[pick].age=0;
  self.age=++serial[b->slot];self.weight=~0u;
 }else if(!self.age){v.stop=1;v.pending=v.held=v.repeats=0;}
 runVoice(b);
 bool active=v.pending||v.tone||v.noise||v.click||v.repeats||(v.held&&v.p[PlayMode]==Loop);
 if(!active)self.age=0;
 self.weight=(v.pending||v.age<640?1000000u:0u)+v.tone+v.noise+v.click;
 return active||v.left||v.right;
}
extern "C" void binghi_shown(unsigned, unsigned) OP1F_NAMED("binghi_shown");
extern "C" void binghi_shown(unsigned slot, unsigned flags) {
    shownSlot = slot - OP1F_PLACE_DRUM;
    shownFlags = flags;
}

static bool picking[slots];
static int cursor320[slots];
static void resetKey320(unsigned slot,unsigned key){
 fixedVelocity[slot][key]=0;
 for(auto& val:padEdits[slot][kitBank[slot]][key])val=0;
}
static void load320(unsigned slot,int g){
 if(g!=int(groupNo[slot])){
  unsigned back=kitBank[slot]^1u;
  for(unsigned key=0;key<24;key++){
   for(auto& val:padEdits[slot][back][key])val=0;
   fixedVelocity[slot][key]=0;
  }
  kitBank[slot]=back;groupNo[slot]=g;editAll[slot]=false;
  ++editVersion[slot];
 }
 picking[slot]=false;
}
extern "C" int binghi_input(const Op1fInput*) OP1F_NAMED("binghi_input");
extern "C" int binghi_input(const Op1fInput* input) {
    const unsigned slot = shownSlot;
    if (!input->mine || input->mode != 1 || slot >= slots || !(shownFlags & OP1F_SHOWN_UP)) return 0;
    bool down=input->what==OP1F_DOWN||input->what==OP1F_DOWN_SHIFT;
    bool shifted=input->shift||input->what==OP1F_DOWN_SHIFT;
    int key=input->key;
    if(picking[slot]){
        if(input->what==OP1F_TURN){cursor320[slot]=limit(cursor320[slot]+input->turn/1024,0,25);return 1;}
        if(down && (key==55 || key==57)){load320(slot,cursor320[slot]);return 1;}
        if(down && (key==54 || key==56)){picking[slot]=false;return 1;}
        if(down && (key==36||key==37)){cursor320[slot]=limit(cursor320[slot]+(key==36?-1:1),0,25);return 1;}
    }
    if(down && !shifted && (key==36||key==37)){
        octave320[slot]=limit(octave320[slot]+(key==36?-1:1),-3,3);return 1;
    }
    if(down && ((key==55&&!shifted)||(shifted&&((key>=45&&key<=47)||(key>=16&&key<=20))))){
        picking[slot]=true;cursor320[slot]=groupNo[slot];return 1;
    }
    if(down && shifted && (key==54||key==55)){
        int g=int(groupNo[slot])+(key==55?1:-1);
        load320(slot,g<0?25:g>25?0:g);return 1;
    }
    if(down && key==54){
        if(editAll[slot])for(unsigned i=0;i<24;i++)resetKey320(slot,i);
        else resetKey320(slot,lastPad[slot]);
        ++editVersion[slot];return 1;
    }
    if ((input->key == clickRed || input->key == clickWhite) && input->what != OP1F_TURN) {
        if (input->what == OP1F_DOWN || input->what == OP1F_DOWN_SHIFT) {
            bank[slot] = (bank[slot] + (input->key == clickRed ? 1u : pageCount - 1u)) % pageCount;
            ++editVersion[slot];
        }
        return 1;
    }
    if (input->what != OP1F_TURN || input->key >= 4) return 0;
    if (bank[slot] == mixPage && input->key == redEncoder) {
        if (input->turn / 1024) {
            if(!input->shift){
                auto& key=fixedVelocity[slot][lastPad[slot]];
                key=limit(static_cast<int>(key)+input->turn/1024,0,127);
            }else editAll[slot] = input->turn > 0;
            ++editVersion[slot];
        }
        return 1;
    }
    const unsigned pad = lastPad[slot];
    const auto& control = encoderControl(bank[slot],input->key,input->shift != 0);
    if (!controlAvailable(slot,pad,control.id)) return 1;
    const int steps = input->turn / 1024;
    if (!steps) return 1;
    const bool decayMode = control.id == ToneCurve || control.id == NoiseCurve;
    const bool tone = control.id == ToneCurve;
    const unsigned first = editAll[slot] ? 0 : pad;
    const unsigned last = editAll[slot] ? KitSize : pad + 1;
    
    const int modeCount = decayModeCount(tone);
    const bool melodic = melodicKit(kitFor(slot));
    const int sharedPitch = control.id == NotePitch && melodic ? pitchPosition(slot,0) : -1;
    for (unsigned key = first; key < last; ++key) {
        if (!controlAvailable(slot,key,control.id)) continue;
        auto& edits = padEdits[slot][kitBank[slot]][key];
        if (decayMode) {
            const int position = limit(decayModePosition(slot,key,control.id) + steps,0,modeCount + 50);
            const int* order = tone ? toneModeOrder : noiseModeOrder;
            edits[control.id] = static_cast<unsigned short>(1 + (position < modeCount ? order[position] : tone ? 7 : 6));
            edits[tone ? ToneSoft : NoiseSoft] = static_cast<unsigned short>(1 +
                (position < modeCount ? 0 : signedQuotient((position - modeCount) * 127 + 25,50)));
            continue;
        }
        if (control.id == NotePitch) {
            const int effective = melodic && editAll[slot] ? sharedPitch : pitchPosition(slot,key);
            const int offset = melodic && !editAll[slot] ? static_cast<int>(key) * 2 : 0;
            const int target = limit(effective + steps - offset,0,255);
            edits[NotePitch] = static_cast<unsigned short>(1 + storedFieldValue(control, target));
            continue;
        }
        const bool fittedVoice = usesFittedVoice(slot,key);
        if (control.id == NordWave && fittedVoice) {
            // Preserve the displayed pitch and open filter when replacing a fitted voice.
            constexpr FieldControl pitch = {NotePitch,"PITCH",255};
            edits[NotePitch] = static_cast<unsigned short>(1 + storedFieldValue(pitch,pitchPosition(slot,key)));
            if (!value(slot,key,ToneFreq)) edits[ToneFreq] = 128;
        }
        const bool fittedFrequency = control.id == ToneFreq && fittedVoice;
        const int position = panelValue(slot,key,control);
        const int stepped = limit(position +
            (isChoice(control.id) ? (steps > 0 ? 1 : -1) : steps),
            control.id == NordWave ? 1 : 0, control.maximum);
        const int stored = storedFieldValue(control,stepped);
        const int raw = fittedFrequency ? limit(stored,1,127) : stored;
        const bool mutedClick = value(slot,key,ClickType) < 2;
        if (control.id == ClickType && mutedClick) edits[Transient] = 1;
        if (control.id == Transient && mutedClick) edits[ClickType] = 3;
        edits[control.id] = static_cast<unsigned short>(1 + raw);
    }
    ++editVersion[slot];
    return 1;
}

extern "C" void binghi_changed(unsigned, unsigned, unsigned) OP1F_NAMED("binghi_changed");
extern "C" void binghi_changed(unsigned where, unsigned slot, unsigned how) {
    if (where == OP1F_KEEP_DRUM && slot < slots &&
        (how == OP1F_KEPT_LOADED || how == OP1F_KEPT_START || how == OP1F_KEPT_DROPPED))
        pendingLoad[slot] = true;
}

extern "C" void binghi_frame(const Op1fFrame*) OP1F_NAMED("binghi_frame");
extern "C" void binghi_frame(const Op1fFrame* frame) {
    if (!frame->disk) serviceStorage();
    if (!pageReady) pageReady = op1f_page_stand_in(&op1f_card_dynamixb2, 0, nullptr);
    const unsigned slot = shownSlot;
    if (frame->page != &op1f_card_dynamixb2 || !frame->canvas || slot >= slots || !(shownFlags & OP1F_SHOWN_UP)) return;
    const unsigned pad = lastPad[slot];
    const unsigned page = bank[slot];
    const bool shift = frame->shift != 0;
    constexpr unsigned background = OP1F_COLOUR(0, 0, 0);
    constexpr unsigned foreground = OP1F_COLOUR(255, 255, 255);
    constexpr unsigned dim = OP1F_COLOUR(94, 99, 106);
    constexpr unsigned encoderColours[] = {
        OP1F_COLOUR(119, 181, 240), OP1F_COLOUR(219, 172, 104),
        OP1F_COLOUR(199, 205, 211), OP1F_COLOUR(239, 100, 89)
    };

    op1f_paint_box(frame->canvas, 0, 0, 480, 224, background);
    if(picking[slot]){
        op1f_paint_text(frame->canvas,12,12,"DYNAMIX   SELECT KIT",foreground,1);
        for(int i=0;i<26;i++){
            int x=12+(i/7)*116,y=40+(i%7)*21;
            if(cursor320[slot]==i)op1f_paint_box(frame->canvas,x-4,y-4,106,17,OP1F_COLOUR(43,83,104));
            op1f_paint_text(frame->canvas,x,y,dxNames[i],i==cursor320[slot]?foreground:dim,1);
        }
        op1f_paint_text(frame->canvas,12,199,"PRESS GOLD: LOAD + RESET     BLUE: CANCEL",foreground,1);
        return;
    }
    for (unsigned i = 0; i < pageCount; ++i) {
        const int x = pageLabelX[i];
        const bool current = i == page;
        paintDot(frame->canvas, x, 20, 6, current ? foreground : dim);
        if (!current) paintDot(frame->canvas, x + 1, 21, 4, background);
        op1f_paint_text(frame->canvas, x + 11, 19, pageNames[i], current ? foreground : dim, 1);
    }
    op1f_paint_text(frame->canvas,411,15,dxNames[groupNo[slot]],foreground,1);
    op1f_paint_text(frame->canvas,14,40,"GOLD: KITS",encoderColours[1],1);
    if(octave320[slot]){op1f_paint_text(frame->canvas,116,40,"OCT",dim,1);printValue(frame->canvas,144,40,octave320[slot],foreground);}
    if (editAll[slot])
        op1f_paint_text(frame->canvas, 220, 40, "EDIT ALL KEYS ON", OP1F_COLOUR(255,73,73), 1);
    if (shift) op1f_paint_text(frame->canvas, 411, 40, "SHIFT", encoderColours[0], 1);

    for (unsigned i = 0; i < 4; ++i) {
        const auto& main = pages[page][0][i];
        const auto& lower = pages[page][1][i];
        const auto& control = encoderControl(page,i,shift);
        const int column = 16 + static_cast<int>(i) * 116;
        const unsigned colour = encoderColours[i];
        const bool editKeysControl = page == mixPage && i == redEncoder;
        const bool available = editKeysControl || controlAvailable(slot,pad,control.id);
        op1f_paint_text(frame->canvas, column, 88, main.name, &control == &main && available ? colour : dim, parameterTextScale);
        op1f_paint_text(frame->canvas, column, 106, lower.name, &control == &lower && available ? colour : dim, parameterTextScale);
        if (editKeysControl) {
            unsigned n=fixedVelocity[slot][pad];
            char digits178[]={char('0'+n/100),char('0'+n/10%10),char('0'+n%10),0};
            const char* text=!shift?(n?digits178+(n>=100?0:n>=10?1:2):"OFF"):(editAll[slot]?"ON":"OFF");
            op1f_paint_text(frame->canvas,column,158,text,colour,parameterTextScale);
            int extent=shift?(editAll[slot]?96:0):n?1+signedQuotient((n-1)*95,126):0;
            op1f_paint_box(frame->canvas,column,194,96,3,dim);
            if(extent)op1f_paint_box(frame->canvas,column,194,extent,3,colour);
        }
        if (control.id < 0) continue;
        if (!available) {
            op1f_paint_text(frame->canvas,column,158,"--",dim,parameterTextScale);
            continue;
        }
        if (control.id == ToneCurve || control.id == NoiseCurve) {
            const bool tone = control.id == ToneCurve;
            constexpr const char* toneNames[] = {"EXP1","EXP2","EXP3","LIN","PUNCH","GATE","FAST"};
            constexpr const char* noiseNames[] = {"BLEND","EXP1","EXP2","EXP3","LIN","GATE"};
            const int position = decayModePosition(slot,pad,control.id);
            const int count = decayModeCount(tone);
            if (!position && usesFittedVoice(slot,pad))
                op1f_paint_text(frame->canvas,column,158,"--",dim,parameterTextScale);
            else if (position < count)
                op1f_paint_text(frame->canvas,column,158,(tone ? toneNames : noiseNames)[position],colour,parameterTextScale);
            else printValue(frame->canvas,column,158,position - count,colour);
            const int extent = signedQuotient(position * 96, count + 50);
            op1f_paint_box(frame->canvas, column, 194, 96, 3, dim);
            if (extent) op1f_paint_box(frame->canvas, column, 194, extent, 3, colour);
            continue;
        }
        const int raw = value(slot, pad, control.id);
        const int shown = control.id == NotePitch ? pitchPosition(slot,pad)
            : panelValue(slot,pad,control);
        if (shown < 0) {
            op1f_paint_text(frame->canvas,column,158,"--",colour,parameterTextScale);
            continue;
        }
        const char* label = choiceLabel(control.id, shown);
        if (label) op1f_paint_text(frame->canvas, column, 158, label, colour, parameterTextScale);
        else if (control.id == Retrigger) printValue(frame->canvas, column, 158, raw + 1, colour);
        else if (control.id == NotePitch)
            printValue(frame->canvas, column, 158, shown >> 1, colour, shown & 1);
        else if (control.id == BendAmount)
            printValue(frame->canvas,column,158,shown - BendPanelNumeric,colour);
        else if (control.id == EqGain)
            printValue(frame->canvas, column, 158, shown - control.maximum / 2, colour);
        else if (control.id == NoiseDyn)
            printValue(frame->canvas, column, 158, shown - 9, colour);
        else if (control.id == Pan)
            printPan(frame->canvas, column, 158, shown, colour);
        else printValue(frame->canvas, column, 158, shown, colour);
        const int extent = signedQuotient(shown * 96, control.maximum);
        op1f_paint_box(frame->canvas, column, 194, 96, 3, dim);
        if (extent) op1f_paint_box(frame->canvas, column, 194, extent, 3, colour);
    }
}
