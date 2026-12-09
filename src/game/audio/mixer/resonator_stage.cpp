#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/mixer/resonator_stage.h"
#include "core/hook.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double CosineOfAngle(float);
long double RootOfOnePlus(float);
}

namespace nfs::audio {
namespace {
__attribute__((noipa, optimize("no-omit-frame-pointer")))
int PullSource(ResonatorState* state, volatile unsigned* incoming) {
    int answer;
    asm volatile("mov %[state],%%edx\n\tmovzbl 0x1a(%%edx),%%ecx\n\t"
                 "mov 8(%%edx),%%eax\n\tmov %[incoming],%%edx\n\t"
                 "push %%ecx\n\tpush 8(%%edx)\n\tpush 12(%%edx)\n\t"
                 "push 4(%%edx)\n\tpush %%eax\n\tcall *(%%eax)\n\tadd $20,%%esp"
                 : "=a"(answer)
                 : [state] "m"(state), [incoming] "m"(incoming)
                 : "ecx", "edx", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}
} // namespace

int ResonatorStage::Initialize(ResonatorState* state) {
    auto& node = *static_cast<volatile ResonatorState*>(state);
    node.unk_34 = 0.0f;
    node.source = nullptr;
    node.previousWord = 0;
    node.unk_0c = 0;
    node.unk_10 = 0;
    node.unk_14 = 0;
    node.olderWord = 0;
    node.active = 0;
    node.releaseEntry = 0;
    node.pullEntry = reinterpret_cast<unsigned>(&Pull);
    return 0;
}

// The physical parameter word holds centre then rounded pole^2. The same
// pending float argument is reused for both series calls. FST preserves wide
// pole/tap values for their squares, while each callback sees its F32 packet.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ResonatorStage::ConfigureIncoming(volatile unsigned* incoming) {
    struct CoefficientScratch {
        float gain;
        int width;
        int rate;
    } scratch;
    asm volatile("mov %[incoming],%%edi\n\tmov 4(%%edi),%%eax\n\tfildl 12(%%eax)\n\t"
                 "mov (%%eax),%%ecx\n\tmov 8(%%eax),%%edx\n\tsar $8,%%ecx\n\t"
                 "fmuls %[scale]\n\tmov %%ecx,4(%%edi)\n\tmov 4(%%eax),%%ecx\n\t"
                 "mov (%%edi),%%esi\n\tfstps %[gain]\n\tfildl 4(%%edi)\n\tsar $8,%%edx\n\t"
                 "mov %%edx,%[width]\n\tsar $8,%%ecx\n\tfsts 0x20(%%esi)\n\tmov %%ecx,%[rate]\n\t"
                 "fildl %[width]\n\tpush %%ecx\n\tmov %%ecx,0x1c(%%esi)\n\tfsts 0x24(%%esi)\n\t"
                 "fmuls %[pi]\n\tfildl %[rate]\n\tfxch %%st(1)\n\tfdiv %%st(1),%%st\n\t"
                 "fsubrs %[one]\n\tfsts 0x28(%%esi)\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\t"
                 "fstps 4(%%edi)\n\tfstp %%st(0)\n\tfld %%st(1)\n\tfmuls %[turn]\n\t"
                 "fdiv %%st(1),%%st\n\tfstps (%%esp)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
                 "call %P[cosine]\n\tflds 0x28(%%esi)\n\tfadd %%st(0),%%st\n\tflds 4(%%edi)\n\t"
                 "fadds %[one]\n\tfdivrp %%st,%%st(1)\n\tfmulp %%st,%%st(1)\n\t"
                 "fsts 0x2c(%%esi)\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\tfchs\n\t"
                 "fstps (%%esp)\n\tfstp %%st(0)\n\tcall %P[bell]\n\tfld1\n\tadd $4,%%esp\n\t"
                 "fsubs 4(%%edi)\n\tfmulp %%st,%%st(1)\n\tfmuls %[gain]\n\tfstps 0x30(%%esi)"
                 : [gain] "=m"(scratch.gain), [width] "=m"(scratch.width), [rate] "=m"(scratch.rate)
                 : [incoming] "m"(incoming), [cosine] "i"(&::nfs::math::CosineOfAngle),
                   [bell] "i"(&::nfs::math::RootOfOnePlus),
                   [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatOne256th))),
                   [pi] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_00894214))),
                   [turn] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_00894218))),
                   [one] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface)))
                 : "eax", "ecx", "edx", "esi", "edi", "cc", "memory",
                   "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

int ResonatorStage::PullIncoming(volatile unsigned* incoming) {
    auto* const state = reinterpret_cast<ResonatorState*>(incoming[0]);
    int used;
    if (static_cast<volatile ResonatorState*>(state)->source != nullptr) {
        used = PullSource(state, incoming);
        if (used <= 0) return used;
    } else {
        used = __builtin_bit_cast(int, incoming[1]);
    }
    auto* const output = reinterpret_cast<float*>(incoming[3]);
    const auto* const input = reinterpret_cast<const float*>(incoming[2]);
    Process(state, used, input, output);
    return used;
}

void __attribute__((naked)) ResonatorStage::Configure(ResonatorState*, const int*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&ConfigureIncoming));
}
int __attribute__((naked)) ResonatorStage::Pull(ResonatorState*, int, const float*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&PullIncoming));
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00824ba9, nfs::audio::ResonatorStage::Pull);
NFS_DIAGNOSTIC_CODE(0x00824ba9, nfs::audio::ResonatorStage::Pull);
NFS_BIND_CODE(0x00824bef, nfs::audio::ResonatorStage::Initialize);
NFS_DIAGNOSTIC_CODE(0x00824bef, nfs::audio::ResonatorStage::Initialize);
NFS_BIND_CODE(0x00824c1f, nfs::audio::ResonatorStage::Configure);
NFS_DIAGNOSTIC_CODE(0x00824c1f, nfs::audio::ResonatorStage::Configure);

#endif
