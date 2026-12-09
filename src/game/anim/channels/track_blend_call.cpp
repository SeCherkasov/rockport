#include "game/anim/channels/track_blend_call.h"
#include <cstddef>
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/anim/channels/weighted_morph_accumulator.h"
namespace nfs::anim {
namespace {
struct BlendCall { void* descriptor; void* target; unsigned eaxSeed; unsigned words[9]; };
static_assert(offsetof(BlendCall, words) == 12);
static_assert(sizeof(BlendCall) == 48);
__attribute__((naked,noipa)) unsigned CallBlend(const BlendCall*) {
    asm volatile(
        "mov 4(%esp),%edx\n\tmov (%edx),%ecx\n\t"
        "pushl 44(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 40(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 36(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 32(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 28(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 24(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 20(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 16(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov 8(%edx),%eax\n\tmov 4(%edx),%edx\n\tcall *%edx\n\t"
        ".cfi_adjust_cfa_offset -36\n\tret");
}
unsigned Word(float value) { unsigned word; __builtin_memcpy(&word,&value,4); return word; }
}
unsigned BlendQuantisedTrack(void* descriptor, unsigned first, int total,
    int from, int to, const void* saved, void* output, int width,
    const unsigned short* indices, float weight, unsigned eaxSeed) {
    const BlendCall call{descriptor,reinterpret_cast<void*>(&QuantisedChannelAccumulator::Accumulate),eaxSeed,
        {first,static_cast<unsigned>(total),static_cast<unsigned>(from),static_cast<unsigned>(to),
         reinterpret_cast<unsigned>(saved),reinterpret_cast<unsigned>(output),static_cast<unsigned>(width),
         reinterpret_cast<unsigned>(indices),Word(weight)}};
    return CallBlend(&call);
}
unsigned BlendSelectedTrack(void* descriptor, int from, int to,
    const void* saved, void* output, int width, const unsigned short* indices,
    float weight, int count, const unsigned short* selected, unsigned eaxSeed) {
    const BlendCall call{descriptor,reinterpret_cast<void*>(&WeightedMorphAccumulator::Accumulate),eaxSeed,
        {static_cast<unsigned>(from),static_cast<unsigned>(to),reinterpret_cast<unsigned>(saved),
         reinterpret_cast<unsigned>(output),static_cast<unsigned>(width),reinterpret_cast<unsigned>(indices),
         Word(weight),static_cast<unsigned>(count),reinterpret_cast<unsigned>(selected)}};
    return CallBlend(&call);
}
}
