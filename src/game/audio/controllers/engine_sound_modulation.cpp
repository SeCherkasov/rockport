#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::UpdateOscillators(const volatile unsigned& word) { UpdateEngineSoundOscillators(*this, word); }
void EngineSoundController::UpdateCompression(const volatile unsigned& word) { UpdateEngineSoundCompression(*this, word); }
void EngineSoundController::UpdateFilter() { UpdateEngineSoundFilter(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/curves/gain_curve.h"
#include "game/audio/legacy/cpathline.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/controllers/engine_sound_detail.h"
namespace nfs::math {
long double SineOfPackedAngle(unsigned short);
unsigned RandomBelow_45d9a0(unsigned, unsigned*);
long double RandomScaledFrom_45d9e0(float, unsigned*);
}
namespace nfs::audio {
int Lookup_4e4120(int);
using namespace enginedetail;
namespace {
int ClampPeriod(int value) { return value <= 1 ? 1 : value > 10000 ? 10000 : value; }
// Native4B41xx: the sine argument remains pending through phase publication,
// Sine and the integer-depth multiplication. EBP keeps memory operands stable.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PublishOscillator(unsigned short* phase, float* value, unsigned angle, int depth) {
    asm volatile("pushl %[angle]\n\tmovw %[low],(%%edi)\n\tcall %P[sine]\n\t"
                 "fimull %[depth]\n\taddl $4,%%esp\n\tfstps (%%esi)"
        : : "D"(phase), "S"(value), [angle] "m"(angle), [low] "r"(static_cast<unsigned short>(angle)),
            [depth] "m"(depth), [sine] "i"(&math::SineOfPackedAngle)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void StepOscillator(const volatile unsigned& word, int period, int depth,
                    unsigned short& phase, float& value) {
    const long double turns = Wide(FromBits(word)) /
        (static_cast<long double>(period) * NFS_OBJ(earlySharedFloat0p001)) * NFS_OBJ(rdata_00896C5C, .field_00);
    const int step = math::IntegerConversion::ToInt32(turns);
    const unsigned short moved = static_cast<unsigned short>(phase - static_cast<unsigned short>(step));
    PublishOscillator(&phase, &value, static_cast<unsigned>(moved) % 65535u, depth);
}
// Native4B3F23..55: all four native cdecl words survive both lookups; the
// returned signed integer is FILD before their common cleanup. _ftol has ST0 ABI.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int SampleFilter(float fraction) {
    int answer;
    int integerCell;
    asm volatile("flds %[fraction]\n\tfmuls %[indexScale]\n\tpushl $1\n\t"
                 "call " NFS_ASM_TRUNCATE_X87 "\n\tpushl %%eax\n\tpushl $6\n\t"
                 "call %P[curve]\n\tpushl %%eax\n\tcall %P[lookup]\n\t"
                 "movl %%eax,%[cell]\n\tfildl %[cell]\n\taddl $16,%%esp\n\t"
                 "fmuls %[normalise]\n\tfmuls %[span]\n\tfadds %[offset]\n\t"
                 "call " NFS_ASM_TRUNCATE_X87
        : "=a"(answer), [cell] "=m"(integerCell)
        : [fraction] "m"(fraction), [indexScale] "m"(NFS_OBJ(rdata_00896C4C)),
          [normalise] "m"(NFS_OBJ(sharedSigned16NormalizationScale)), [span] "m"(NFS_OBJ(rdata_00896C48)),
          [offset] "m"(NFS_OBJ(rdata_00896444)), [curve] "i"(&SampleGainCurve),
          [lookup] "i"(&Lookup_4e4120)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
}
void EngineSoundController::UpdateOscillators(const volatile unsigned& elapsedWord) {
    auto* self = this; Hold(self);
    void* block = self->settings;
    int rpmPeriod = 0, rpmDepth = 0, torquePeriod = 0, torqueDepth = 0, filterPeriod = 0, filterDepth = 0;
    if (block != nullptr && At<int>(block, 0x38) != 0) {
        filterDepth = At<int>(block, 0x40); filterPeriod = At<int>(block, 0x44);
        torqueDepth = At<int>(block, 0x48); torquePeriod = At<int>(block, 0x4c);
        rpmDepth = At<int>(block, 0x50); rpmPeriod = At<int>(block, 0x54);
    } else {
        self->filterLfo = 0; self->filterPhase = 0x4097;
        self->rpmLfo = 0; self->rpmPhase = 0x4097;
        self->torqueLfo = 0; self->torquePhase = 0x4097;
    }
    rpmPeriod = ClampPeriod(rpmPeriod); torquePeriod = ClampPeriod(torquePeriod); filterPeriod = ClampPeriod(filterPeriod);
    if (rpmDepth) StepOscillator(elapsedWord, rpmPeriod, rpmDepth, self->rpmPhase, self->rpmLfo);
    if (torqueDepth) StepOscillator(elapsedWord, torquePeriod, torqueDepth, self->torquePhase, self->torqueLfo);
    if (filterDepth) StepOscillator(elapsedWord, filterPeriod, filterDepth, self->filterPhase, self->filterLfo);
}
void EngineSoundController::UpdateFilter() {
    void* source = At<void*>(sound, 0x0c);
    const long double wide = (static_cast<long double>(At<int>(source, 4)) * NFS_OBJ(earlySharedFloat0p01) -
                              NFS_OBJ(rdata_00896C54)) * NFS_OBJ(rdata_00896C50);
    volatile float fractionCell = wide;
    asm volatile("" : "+m"(fractionCell) : : "memory");
    float fraction;
    if (!(wide > NFS_OBJ(sharedFloatZero))) fraction = NFS_OBJ(sharedFloatZero);
    else {
        fraction = fractionCell;
        if (NFS_OBJ(sharedUnitAndBaseInterface, .unity) < fraction) fraction = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    const int sampled = SampleFilter(fraction);
    At<volatile int>(this, 0x134) = sampled;
    At<volatile int>(this, 0x134) = sampled <= 0 ? 0 : sampled > 0x7fff ? 0x7fff : sampled;
}
// Native4B3FA1: the incoming word is held before clearing output. Random's
// two-word packet survives the floating random call, FADD and common ADD16.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void EngineSoundController::UpdateCompression(const volatile unsigned& elapsedWord) {
    unsigned roundedLevel;
    const volatile unsigned* incoming = &elapsedWord;
    void* line = &compression;
    asm volatile("movl %[word],%%ecx\n\tmovl (%%ecx),%%ecx\n\tmovl 12(%%esi),%%eax\n\t"
                 "pushl %%ecx\n\tmovl %%edi,%%ecx\n\tmovl $0,4(%%eax)\n\tcall %P[step]\n\t"
                 "cmpb $0,334(%%esi)\n\tje 1f\n\tpushl %[seed]\n\tpushl $100\n\tcall %P[random]\n\t"
                 "movl %%eax,%%ebx\n\tpushl %[seed]\n\tpushl $0x42c80000\n\taddl $25,%%ebx\n\t"
                 "call %P[randomf]\n\tfadds %[offset]\n\taddl $16,%%esp\n\tmovl %%edi,%%ecx\n\t"
                 "fstps %[level]\n\tcall %P[clear]\n\tpushl $5\n\tpushl %%ebx\n\tpushl %[level]\n\t"
                 "pushl $0\n\tmovl %%edi,%%ecx\n\tcall %P[add]\n\tpushl $5\n\tpushl %%ebx\n\t"
                 "pushl $0\n\tpushl %[level]\n\tmovl %%edi,%%ecx\n\tcall %P[add]\n\t"
                 "movl 12(%%esi),%%edx\n\tmovb $0,334(%%esi)\n\tmovl $0x7fff,4(%%edx)\n1:"
        : [level] "=m"(roundedLevel)
        : "S"(this), "D"(line), [word] "m"(incoming), [seed] "i"(NFS_AT_INT(bss_00911FE0)),
          [offset] "m"(NFS_OBJ(rdata_00896454, .field_00)), [step] "i"(&cPathLine::Update),
          [random] "i"(&math::RandomBelow_45d9a0), [randomf] "i"(&math::RandomScaledFrom_45d9e0),
          [clear] "i"(&cPathLine::ClearStages), [add] "i"(&cPathLine::AddStage)
        : "eax", "ebx", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace nfs::audio

#endif
