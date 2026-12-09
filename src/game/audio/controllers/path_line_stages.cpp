#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/legacy/cpathline.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
typedef float AliasFloat __attribute__((may_alias));
struct __attribute__((may_alias)) PathState {
    unsigned char unk_00[0x1c];
    volatile unsigned firstBits;
    unsigned char unk_20[0x4c];
    volatile unsigned count;
    unsigned unk_70;
    volatile unsigned currentBits;
    volatile unsigned char pending;
};
static_assert(offsetof(PathState, count) == 0x6c);
static_assert(offsetof(PathState, currentBits) == 0x74);
static_assert(offsetof(PathState, pending) == 0x78);
volatile AliasFloat& FloatAt(unsigned base, unsigned offset) {
    return *reinterpret_cast<volatile AliasFloat*>(base + offset);
}
volatile cPathLine::Word& WordAt(unsigned base, unsigned offset) {
    return *reinterpret_cast<volatile cPathLine::Word*>(base + offset);
}
void StoreInputFloat(volatile AliasFloat& destination, volatile cPathLine::Word& source) {
    // FLD/FSTP retains native x87 status and signaling-NaN handling.
    asm volatile("flds %1; fstps %0" : "=m"(destination) : "m"(source) : "st", "memory");
}
void StoreDuration(volatile AliasFloat& destination, volatile cPathLine::Word& millis) {
    const auto& scale = *reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p001));
    asm volatile("fildl %1; fmuls %2; fstps %0"
                 : "=m"(destination) : "m"(millis), "m"(scale) : "st", "memory");
}
bool NeedsMinimum(volatile AliasFloat& duration) {
    const auto& zero = *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
    unsigned char clamp;
    unsigned status;
    asm volatile("flds %2; fcomps %3; fnstsw %%ax; testb $0x41, %%ah; setnp %0"
                 : "=qm"(clamp), "=a"(status) : "m"(duration), "m"(zero) : "st", "cc", "memory");
    return clamp != 0;
}
} // namespace

__attribute__((noipa, force_align_arg_pointer)) int cPathLine::AddStageIncoming(void* self, volatile Word* input) {
    auto* const state = static_cast<PathState*>(self);
    const unsigned base = reinterpret_cast<unsigned>(self);
    const unsigned initialCount = state->count;
    if (initialCount == 5u) return -1;
    StoreDuration(FloatAt(base, 4u + initialCount * 4u), input[2]);
    const unsigned durationOffset = 4u + state->count * 4u;
    if (NeedsMinimum(FloatAt(base, durationOffset))) WordAt(base, durationOffset) = 0x3c23d70au;
    const unsigned secondOffset = 0x34u + state->count * 4u;
    StoreInputFloat(FloatAt(base, secondOffset), input[1]);
    const unsigned firstOffset = 0x1cu + state->count * 4u;
    StoreInputFloat(FloatAt(base, firstOffset), input[0]);
    const unsigned tagOffset = 0x54u + state->count * 4u;
    WordAt(base, tagOffset) = input[3];
    const unsigned markerOffset = 0x4cu + state->count;
    *reinterpret_cast<volatile unsigned char*>(base + markerOffset) = 0;
    const unsigned finalCount = state->count;
    state->pending = 0;
    if (finalCount == 0) state->currentBits = state->firstBits;
    const unsigned answer = finalCount + 1u;
    state->count = answer;
    return __builtin_bit_cast(int, answer);
}
__attribute__((naked, noipa)) int NFS_THISCALL cPathLine::AddStage(void*, float, float, int, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "call %c0\n\tpop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "add $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
                 : : "i"(&cPathLine::AddStageIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x004b0040, nfs::audio::cPathLine::AddStage);
NFS_DIAGNOSTIC_CODE(0x004b0040, nfs::audio::cPathLine::AddStage);

#endif
