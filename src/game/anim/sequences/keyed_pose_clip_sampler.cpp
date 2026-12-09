#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/anim/sequences/keyed_pose_clip_sampler.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* BlendFourAndNormalize(float, const void*, const void*, void*);
}
namespace nfs::anim {
namespace {
unsigned Word(unsigned p) { return *reinterpret_cast<volatile unsigned*>(p); }
unsigned Half(unsigned p) { return *reinterpret_cast<volatile unsigned short*>(p); }
unsigned Byte(unsigned p) { return *reinterpret_cast<volatile unsigned char*>(p); }
void Store(unsigned p, unsigned value) { *reinterpret_cast<volatile unsigned*>(p) = value; }
void* Pointer(unsigned p) { return reinterpret_cast<void*>(p); }
float Float(unsigned bits) { float result; __builtin_memcpy(&result, &bits, 4); return result; }

// These are original caller cells, not a clone of the native private frame.
// Each contextual accessor intentionally aliases its earlier argument role.
class Arguments {
    volatile unsigned* words_;
public:
    explicit Arguments(volatile unsigned* words) : words_(words) {}
    volatile unsigned& TimeOrFraction() { return words_[0]; }
    unsigned Sets() { return words_[1]; }
    unsigned Slots() { return words_[1]; }
    void PublishSlots(unsigned p) { words_[1] = p; }
    unsigned Output() { return words_[2]; }
    unsigned OutputScratch() { return words_[2]; }
    volatile unsigned& OutputScratchCell() { return words_[2]; }
    void OutputScratch(unsigned value) { words_[2] = value; }
};
class Descriptor {
    unsigned p_;
public:
    explicit Descriptor(unsigned p) : p_(p) {}
    unsigned Count() const { return Half(p_ + 4); }
    unsigned SetNumber() const { return Byte(p_ + 6); }
    unsigned Blocks() const { return Word(p_ + 8); }
    unsigned Times() const { return Word(p_ + 12); }
};
struct KeySelection { unsigned index; bool interpolate; long double fraction; };

// FILD/FCOMP/FNSTSW keep native unordered/parity decisions and the late
// original binary32 time read. No C++ floating-to-integer conversion occurs.
unsigned CompareKey(unsigned key, volatile unsigned& time) {
    unsigned status;
    asm volatile("fildl %[key]\n\tfcomps %[time]\n\tfnstsw %%ax"
        : "=a"(status) : [key] "m"(key), [time] "m"(time) : "st", "memory");
    return status;
}
KeySelection SelectKey(KeyedPoseClipSampler& sampler, Descriptor descriptor,
                       int wanted, Arguments& arguments) {
    const unsigned times = descriptor.Times();
    if ((CompareKey(Half(times), arguments.TimeOrFraction()) & 0x100u) == 0)
        return {0, false, 0.0L};
    const unsigned count = descriptor.Count();
    const unsigned lastStatus = CompareKey(Half(times + count * 2u - 2u),
                                            arguments.TimeOrFraction()) & 0x4100u;
    if (lastStatus == 0x100u || lastStatus == 0x4000u)
        return {count - 1u, false, 0.0L};
    unsigned index = sampler.cachedKey;
    unsigned cursor = times + index * 2u;
    if (static_cast<int>(Half(cursor)) <= wanted) {
        const unsigned limit = count - 1u;
        cursor += 2u;
        while (static_cast<int>(index) < static_cast<int>(limit)) {
            if (static_cast<int>(Half(cursor)) > wanted) break;
            ++index;
            cursor += 2u;
        }
    } else {
        while (static_cast<int>(index) > 0) {
            if (static_cast<int>(Half(cursor)) <= wanted) break;
            --index;
            cursor -= 2u;
        }
    }
    if (descriptor.Count() == 0) return {index, false, 0.0L};
    const unsigned earlyKey = Half(times + index * 2u);
    float early;
    unsigned status;
    asm volatile("fildl %[key]\n\tfsts %[early]\n\tflds %[time]\n\t"
                 "fucompp\n\tfnstsw %%ax"
        : "=a"(status), [early] "=m"(early)
        : [key] "m"(earlyKey), [time] "m"(arguments.TimeOrFraction())
        : "st", "st(1)", "memory");
    // TEST AH,44 / JNP selects equality only, not unordered.
    if ((status & 0x4400u) == 0x4000u) return {index, false, 0.0L};
    const unsigned nextKey = Half(times + index * 2u + 2u);
    long double fraction;
    asm volatile("flds %[time]\n\tmovl %[next],%[time]\n\tfsubs %[early]\n\t"
                 "fildl %[time]\n\tfsubs %[early]\n\t.byte 0xde,0xf9"
        : "=t"(fraction), [time] "+m"(arguments.TimeOrFraction())
        : [next] "r"(nextKey), [early] "m"(early)
        : "st(1)", "memory");
    return {index, true, fraction};
}
struct TrackBlock {
    unsigned data;
    unsigned rotations;
    unsigned positions;
    unsigned blockCursor;
    unsigned firstBlock;
};
TrackBlock SelectBlock(KeyedPoseClipSampler& sampler, Descriptor descriptor,
                       const KeySelection& key, Arguments& arguments) {
    const unsigned sets = arguments.Sets();
    sampler.cachedKey = static_cast<unsigned short>(key.index);
    const unsigned setNumber = descriptor.SetNumber();
    const unsigned blocks = descriptor.Blocks();
    const unsigned firstBlock = Byte(blocks + key.index);
    const unsigned set = Word(sets + 8u + setNumber * 4u);
    const unsigned rotations = Byte(set + 9u);
    const unsigned positions = Byte(set + 10u);
    const unsigned slots = Word(set + 4u);
    // This second set-pointer read is separate in the native body.
    const unsigned data = Word(Word(sets + 8u + setNumber * 4u));
    arguments.PublishSlots(slots);
    return {data, rotations, positions, blocks + key.index, firstBlock};
}
void EaseFraction(long double fraction, Arguments& arguments) {
    const float& three = *reinterpret_cast<const float*>(NFS_AT(sharedFloat3));
    asm volatile("fldt %[fraction]\n\tfld %%st(0)\n\tfadd %%st(1),%%st\n\t"
                 "fsubrs %[three]\n\tfmul %%st(1),%%st\n\tfmul %%st(1),%%st\n\t"
                 "fstps %[time]\n\tfstp %%st(0)"
        : [time] "=m"(arguments.TimeOrFraction())
        : [fraction] "m"(fraction), [three] "m"(three)
        : "st", "st(1)", "memory");
}
// Prefix order differs in the native four-record head and scalar remainder.
// Pin the slot read within that first x87 coordinate, before any output store.
__attribute__((noipa)) void InterpolatePosition(unsigned first, unsigned second, unsigned output,
                         unsigned slots, unsigned order, Arguments& arguments) {
    unsigned slot;
#define POSITION_ARITH \
    "fmuls %[amount]\n\tfadds (%[early])\n\tfstps (%[out],%[slot],4)\n\t" \
    "flds 4(%[late])\n\tfsubs 4(%[early])\n\tfmuls %[amount]\n\t" \
    "fadds 4(%[early])\n\tfstps 4(%[out],%[slot],4)\n\t" \
    "flds 8(%[late])\n\tfsubs 8(%[early])\n\tfmuls %[amount]\n\t" \
    "fadds 8(%[early])\n\tfstps 8(%[out],%[slot],4)"
#define POSITION(PREFIX) asm volatile(PREFIX POSITION_ARITH \
    : [slot] "=&r"(slot) \
    : [late] "r"(second), [early] "r"(first), [out] "r"(output), \
      [slots] "g"(slots), [cursor] "m"(arguments.OutputScratchCell()), \
      [amount] "m"(arguments.TimeOrFraction()) : "st", "memory")
    if (order == 1u) {
        POSITION("flds (%[late])\n\tmovl %[slots],%[slot]\n\tmovzwl (%[slot]),%[slot]\n\tfsubs (%[early])\n\t");
    } else if (order == 2u) {
        POSITION("flds (%[late])\n\tmovl %[cursor],%[slot]\n\tfsubs (%[early])\n\t"
                 "movzwl (%[slot]),%[slot]\n\t");
    } else {
        POSITION("movl %[slots],%[slot]\n\tmovzwl (%[slot]),%[slot]\n\tflds (%[late])\n\tfsubs (%[early])\n\t");
    }
#undef POSITION
#undef POSITION_ARITH
}

unsigned Interpolate(const TrackBlock& block, const KeySelection& key,
                      Arguments& arguments) {
    const unsigned nextBlock = Byte(block.blockCursor + 1u);
    const unsigned recordWords = (block.rotations + block.positions) * 4u;
    unsigned firstEnd = (block.firstBlock + 1u) * recordWords - 4u;
    unsigned secondEnd = (nextBlock + 1u) * recordWords - 4u;
    unsigned reply = block.positions - 1u;
    const unsigned output = arguments.Output();
    EaseFraction(key.fraction, arguments);
    unsigned remaining = block.positions;
    if (block.positions >= 4u) {
        const unsigned groups = block.positions >> 2;
        arguments.OutputScratch(groups);
        unsigned slots = arguments.Slots() + (block.positions - 1u + block.rotations) * 2u;
        for (unsigned group = 0; group != groups; ++group) {
            for (unsigned item = 0; item != 4u; ++item) {
                InterpolatePosition(block.data + firstEnd * 4u,
                                    block.data + secondEnd * 4u, output, slots,
                                    item == 0 ? 1u : 0u, arguments);
                slots -= 2u;
                firstEnd -= 4u;
                secondEnd -= 4u;
            }
        }
        remaining -= groups * 4u;
        reply = remaining - 1u;
    }
    if (remaining != 0) {
        arguments.OutputScratch(arguments.Slots() + (remaining - 1u + block.rotations) * 2u);
        do {
            firstEnd -= 4u;
            InterpolatePosition(block.data + (firstEnd + 4u) * 4u,
                                block.data + secondEnd * 4u, output, 0, 2u, arguments);
            secondEnd -= 4u;
            reply = block.data + firstEnd * 4u + 8u;
            arguments.OutputScratch(arguments.OutputScratch() - 2u);
        } while (--remaining != 0);
    }
    // Native rotations follow positions, last first. Each callback can change
    // original S4 and S8, so neither factor nor slot table is loop-invariant.
    for (unsigned rotation = block.rotations; rotation != 0;) {
        --rotation;
        const unsigned slot = Half(arguments.Slots() + rotation * 2u);
        const unsigned amount = arguments.TimeOrFraction();
        void* const result = math::BlendFourAndNormalize(Float(amount),
            Pointer(block.data + firstEnd * 4u), Pointer(block.data + secondEnd * 4u),
            Pointer(output + slot * 4u));
        reply = reinterpret_cast<unsigned>(result);
        firstEnd -= 4u;
        secondEnd -= 4u;
    }
    return (reply & 0xffffff00u) | 1u;
}
void CopyPosition(unsigned first, unsigned output, unsigned slot) {
    for (unsigned axis = 0; axis != 3u; ++axis)
        Store(output + slot * 4u + axis * 4u, Word(first + axis * 4u));
}
unsigned Copy(const TrackBlock& block, Arguments& arguments) {
    const unsigned output = arguments.Output();
    unsigned end = (block.firstBlock + 1u) * (block.rotations + block.positions) * 4u - 4u;
    unsigned remaining = block.positions;
    if (block.positions >= 4u) {
        const unsigned groups = block.positions >> 2;
        arguments.TimeOrFraction() = groups;
        unsigned slots = arguments.Slots() + (block.positions - 1u + block.rotations) * 2u;
        unsigned counter;
        const unsigned afterGroups = end - groups * 16u;
        do {
            for (unsigned item = 0; item != 4; ++item) {
                const unsigned slot = Half(slots);
                CopyPosition(block.data + end * 4u, output, slot);
                end -= 4u;
                slots -= 2u;
            }
            counter = arguments.TimeOrFraction() - 1u;
            arguments.TimeOrFraction() = counter;
        } while (counter != 0);
        end = afterGroups;
        remaining -= groups * 4u;
    }
    if (remaining != 0) {
        arguments.TimeOrFraction() = arguments.Slots() + (remaining - 1u + block.rotations) * 2u;
        arguments.OutputScratch(remaining);
        const unsigned afterPositions = end - remaining * 4u;
        unsigned counter;
        do {
            const unsigned slot = Half(arguments.TimeOrFraction());
            CopyPosition(block.data + end * 4u, output, slot);
            end -= 4u;
            const unsigned nextSlots = arguments.TimeOrFraction() - 2u;
            const unsigned nextCount = arguments.OutputScratch() - 1u;
            arguments.TimeOrFraction() = nextSlots;
            arguments.OutputScratch(nextCount);
            counter = nextCount;
        } while (counter != 0);
        end = afterPositions;
    }
    remaining = block.rotations;
    arguments.OutputScratch(block.rotations);
    if (block.rotations >= 4u) {
        arguments.TimeOrFraction() = arguments.Slots() + (block.rotations - 1u) * 2u - 4u;
        const unsigned groups = block.rotations >> 2;
        arguments.OutputScratch(groups);
        unsigned counter;
        do {
            for (unsigned item = 0; item != 4u; ++item) {
                // Native preloads word0 before rereading S4 for the first
                // three records; the fourth reads its slot before word0.
                unsigned lead = 0;
                if (item != 3u) lead = Word(block.data + end * 4u);
                const unsigned slots = arguments.TimeOrFraction() + 4u - item * 2u;
                const unsigned slot = Half(slots);
                if (item == 3u) lead = Word(block.data + end * 4u);
                Store(output + slot * 4u, lead);
                for (unsigned axis = 1; axis != 4u; ++axis)
                    Store(output + slot * 4u + axis * 4u, Word(block.data + end * 4u + axis * 4u));
                end -= 4u;
            }
            const unsigned nextSlots = arguments.TimeOrFraction() - 8u;
            const unsigned nextCount = arguments.OutputScratch() - 1u;
            arguments.TimeOrFraction() = nextSlots;
            arguments.OutputScratch(nextCount);
            counter = nextCount;
        } while (counter != 0);
        remaining -= groups * 4u;
    }
    for (unsigned rotation = remaining; rotation != 0;) {
        --rotation;
        const unsigned lead = Word(block.data + end * 4u);
        const unsigned slot = Half(arguments.Slots() + rotation * 2u);
        Store(output + slot * 4u, lead);
        for (unsigned axis = 1; axis != 4u; ++axis)
            Store(output + slot * 4u + axis * 4u, Word(block.data + end * 4u + axis * 4u));
        end -= 4u;
    }
    return (output & 0xffffff00u) | 1u;
}
} // namespace
unsigned KeyedPoseClipSampler::Run(KeyedPoseClipSampler* self, unsigned descriptor,
                                    int wanted, volatile unsigned* originalArguments) {
    Arguments arguments(originalArguments);
    const Descriptor clip(descriptor);
    const KeySelection key = SelectKey(*self, clip, wanted, arguments);
    const TrackBlock block = SelectBlock(*self, clip, key, arguments);
    return key.interpolate ? Interpolate(block, key, arguments) : Copy(block, arguments);
}
} // namespace nfs::anim
