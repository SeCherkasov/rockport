#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/streams/time_stretch_block_processor.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Sample = float __attribute__((may_alias));
using Word = unsigned __attribute__((may_alias));
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
volatile Sample& AtSample(unsigned address) {
    return *reinterpret_cast<volatile Sample*>(address);
}
unsigned Argument(volatile unsigned* arguments, unsigned index) {
    return *reinterpret_cast<volatile Word*>(Address(arguments) + index * 4u);
}

// Each left sample is consumed before the right sample, and both before the
// F32 publication. The two buffers, destination and borrowed words may alias.
__attribute__((always_inline)) inline void Blend(long double weight,
    unsigned leftAddress, unsigned rightAddress, unsigned destination) {
    long double left = (1.0L - weight) * AtSample(leftAddress);
    asm volatile("" : "+t"(left) : : "memory");
    const long double right = weight * AtSample(rightAddress);
    AtSample(destination) = static_cast<float>(left + right);
}
} // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned TimeStretchBlockProcessor::CrossfadeIncoming(int shift,
                                                     volatile unsigned* arguments) {
    // EAX captures count before FILD rereads its actual caller word. This same
    // held count bounds both loops and remains the result when neither runs.
    const unsigned count = Argument(arguments, 3);
    const bool positive = shift > 0;
    const unsigned distance = positive ? static_cast<unsigned>(shift)
                                      : 0u - static_cast<unsigned>(shift);
    long double weight = positive ? 1.0L : 0.0L;
    const int divisor = Signed(Argument(arguments, 3));
    const float numerator = AtSample(positive ? NFS_AT(earlySharedFloatNegativeOne)
                                            : NFS_AT(sharedUnitAndBaseInterface));
    long double step = static_cast<long double>(numerator) /
                       static_cast<long double>(divisor);
    // Native divides even when neither phase emits a sample.
    asm volatile("" : "+t"(step) : : "memory");

    // First phase overlaps samples within the first block. Native captures
    // the left-source displacement once, but reloads the right-source base
    // for every sample, including when an output store aliases that word.
    unsigned ahead = distance;
    if (Signed(ahead) < Signed(count)) {
        unsigned destination = Argument(arguments, 2);
        const unsigned displacement = Argument(arguments, 0) - destination;
        do {
            const unsigned first = Argument(arguments, 0);
            Blend(weight, displacement + destination, first + ahead * 4u,
                  destination);
            ++ahead;
            destination += 4u;
            weight += step;
            // The last iteration also performs the native wide addition.
            asm volatile("" : "+t"(weight) : : "memory");
        } while (Signed(ahead) < Signed(count));
    }

    // Tail phase joins the end of the first block to the next block. Reload
    // both bases after the first phase; next is reread before every sample.
    unsigned result = count;
    if (Signed(distance) > 0) {
        const unsigned output = Argument(arguments, 2);
        const unsigned first = Argument(arguments, 0);
        unsigned destination = output + (count - distance) * 4u;
        const unsigned displacement = first - output;
        unsigned index = 0;
        do {
            const unsigned next = Argument(arguments, 1);
            Blend(weight, destination + displacement, next + index * 4u,
                  destination);
            ++index;
            destination += 4u;
            weight += step;
            // The last iteration also performs the native wide addition.
            asm volatile("" : "+t"(weight) : : "memory");
        } while (Signed(index) < Signed(distance));
        result = destination;
    }
    return result;
}

// Transport only: keep the actual four caller words available to the owner.
// The helper realigns its private frame; no copied packet can hide aliasing.
__attribute__((naked, noipa))
unsigned NFS_REGPARM3 TimeStretchBlockProcessor::CrossfadeOverlap(unsigned,
    unsigned, int, const float*, const float*, float*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i"(&CrossfadeIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00825382, nfs::audio::TimeStretchBlockProcessor::CrossfadeOverlap);
NFS_DIAGNOSTIC_CODE(0x00825382, nfs::audio::TimeStretchBlockProcessor::CrossfadeOverlap);
