#if defined(__x86_64__)
#include "game/audio/vehicle/windnoise_sound.h"
namespace nfs::audio { void WindNoiseSound::Update() { UpdateWindSound(*this); } }
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/vehicle/windnoise_sound.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
const volatile float& Constant(unsigned address) { return *reinterpret_cast<volatile float*>(address); }
unsigned short Compare(long double value, const volatile float& limit) {
    unsigned short status;
    asm volatile("fldt %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
        : "m"(value), "m"(limit) : "memory", "st");
    return status;
}
float Narrow(long double value) { volatile float rounded = static_cast<float>(value); return rounded; }
struct TurnedPosition { float ahead, across, mirroredAhead; int firstDirection; float scratch; };

// Only 4DB693..4DB739: eight angle words stay pending through trig callbacks.
// The first three coordinates narrow to float; the last returns wide in ST0.
__attribute__((naked, noinline)) long double Turn(WindNoiseSound*, void*, unsigned, TurnedPosition*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -12\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7, -16\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5, -20\n\t"
        "movl 20(%%esp), %%esi\n\tmovl 24(%%esp), %%edi\n\t"
        "movl 28(%%esp), %%ebx\n\tmovl 32(%%esp), %%ebp\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4578288) "\n\t"
        "fmuls 0x10(%%edi)\n\tpushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfstps 16(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\tfmuls 0x14(%%edi)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfsubrs 16(%%ebp)\n\t"
        "fmuls 0xfc(%%esi)\n\tfstps (%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578288) "\n\tfmuls 0x14(%%edi)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfstps 16(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\tfmuls 0x10(%%edi)\n\t"
        "movl $0xffff, %%eax\n\tsubl %%ebx, %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tfadds 16(%%ebp)\n\t"
        "movl %%eax, %%ebx\n\tfmuls 0xfc(%%esi)\n\tfstps 4(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578288) "\n\tfmuls 0x10(%%edi)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfstps 16(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\tfmuls 0x14(%%edi)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfsubrs 16(%%ebp)\n\t"
        "fmuls 0xfc(%%esi)\n\tfstps 8(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578288) "\n\tfmuls 0x14(%%edi)\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\tfstps 16(%%ebp)\n\t"
        "call " NFS_ASM_CODE(4578096) "\n\tfmuls 0x10(%%edi)\n\t"
        "movl 0x108(%%esi), %%eax\n\tmovl %%eax, 12(%%ebp)\n\t"
        "addl $32, %%esp\n\t.cfi_adjust_cfa_offset -32\n\t"
        "fadds 16(%%ebp)\n\tfmuls 0xfc(%%esi)\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
void StoreRoundedSum(volatile float& target, float value, const volatile float& origin) {
    asm volatile("flds %1\n\tfadds %2\n\tfstps %0" : "=m"(target)
        : "m"(value), "m"(origin) : "memory", "st");
}
void StoreWideSum(volatile float& target, long double value, const volatile float& origin) {
    asm volatile("fldt %1\n\tfadds %2\n\tfstps %0" : "=m"(target)
        : "m"(value), "m"(origin) : "memory", "st");
}
}
void WindNoiseSound::Update() {
    auto* const fields = static_cast<volatile WindNoiseSound*>(this);
    if (fields->enabled == 0) return;
    const unsigned now = CodeAt<unsigned()>(0x0045ce40u)();
    fields->elapsed = Narrow(CodeAt<long double(unsigned, unsigned)>(0x0045ce70u)(fields->stamp, now));
    fields->stamp = CodeAt<unsigned()>(0x0045ce40u)();
    if (*reinterpret_cast<void* volatile*>(NFS_AT(bss_00919650, 0x40)) == nullptr) return;
    void* const rig = Field<void*>(fields->source, 0x34);
    const float upward = Field<float>(rig, 0x58);
    const float across = Field<float>(rig, 0x54);
    const float ahead = Field<float>(rig, 0x50);
    long double reach = SquareRoot((static_cast<long double>(ahead) * ahead +
        static_cast<long double>(across) * across) + static_cast<long double>(upward) * upward);
    if ((Compare(reach, Constant(NFS_AT(sharedAudioAndMathFloat2))) & 0x0500) == 0x0100)
        reach = Constant(NFS_AT(sharedAudioAndMathFloat2));
    else if ((Compare(reach, Constant(NFS_AT(rdata_00897DD4))) & 0x4100) == 0)
        reach = Constant(NFS_AT(rdata_00898788));
    const long double share = reach * Constant(NFS_AT(sharedFloat0p025));
    const int distance = math::IntegerConversion::ToInt32(static_cast<long double>(Constant(NFS_AT(rdata_00898784))) * share);
    const long double spinTerm = static_cast<long double>(Constant(NFS_AT(rdata_00898780))) * share;
    fields->distance = distance;
    const int offset = math::IntegerConversion::ToInt32(spinTerm);
    const long double masterTerm = static_cast<long double>(Constant(NFS_AT(rdata_008969BC))) * share;
    const unsigned spin = 0x500u - static_cast<unsigned>(offset);
    const int master = math::IntegerConversion::ToInt32(masterTerm);
    const long double inverse = Constant(NFS_AT(sharedUnitAndBaseInterface)) - share;
    void* const limits = fields->compatibleSource;
    fields->master = master;
    const long double blendWide = inverse * Constant(NFS_AT(rdata_00897DCC));
    unsigned short status;
    // Native FST32 retains the wide operand for the following FCOMP32.
    asm volatile("fldt %2\n\tfsts %0\n\tfcomps %3\n\tfnstsw %%ax"
        : "=m"(fields->blend), "=a"(status)
        : "m"(blendWide), "m"(Field<float>(limits, 0xa0)) : "memory", "st");
    if ((status & 0x0500) == 0x0100)
        fields->blend = Narrow(static_cast<long double>(Field<float>(limits, 0xa0)) * Constant(NFS_AT(rdata_00897DE0)));
    TurnedPosition turned;
    const long double mirroredAcross = Turn(this, rig, spin, &turned);
    if (turned.firstDirection == 0) {
        StoreRoundedSum(fields->firstPosition[0], turned.ahead, Field<float>(rig, 0x40));
        StoreRoundedSum(fields->firstPosition[1], turned.across, Field<float>(rig, 0x44));
        Field<unsigned>(this, 0x98) = Field<unsigned>(rig, 0x48);
    } else {
        StoreRoundedSum(fields->secondPosition[0], turned.mirroredAhead, Field<float>(rig, 0x40));
        StoreWideSum(fields->secondPosition[1], mirroredAcross, Field<float>(rig, 0x44));
        Field<unsigned>(this, 0xa8) = Field<unsigned>(rig, 0x48);
    }
    // Two independent native branches write the same pair of position triples.
    if (fields->secondDirection == 0) {
        StoreRoundedSum(fields->firstPosition[0], turned.ahead, Field<float>(rig, 0x40));
        StoreRoundedSum(fields->firstPosition[1], turned.across, Field<float>(rig, 0x44));
        Field<unsigned>(this, 0x98) = Field<unsigned>(rig, 0x48);
    } else {
        StoreRoundedSum(fields->secondPosition[0], turned.mirroredAhead, Field<float>(rig, 0x40));
        StoreWideSum(fields->secondPosition[1], mirroredAcross, Field<float>(rig, 0x44));
        Field<unsigned>(this, 0xa8) = Field<unsigned>(rig, 0x48);
    }
}
}  // namespace nfs::audio

#endif
