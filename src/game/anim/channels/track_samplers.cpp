#include "game/anim/channels/track_samplers.h"
#include "game/anim/channels/keyframe_cursor.h"
#include "game/anim/channels/delta_accumulators.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* BlendFourAndNormalize(float amount, const void* first, const void* second,
                           void* output);
}

namespace nfs::anim {
namespace {
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }

struct TrackView {
    unsigned self;
    unsigned Track() const { return Word(self + offsetof(ScalarTrackSampler, track)); }
    unsigned CachedKey() const { return Word(self + offsetof(ScalarTrackSampler, cachedKey)); }
    void CachedKey(unsigned value) const { Store(self + offsetof(ScalarTrackSampler, cachedKey), value); }
    unsigned Values() const { return Word(self + offsetof(ScalarTrackSampler, values)); }
    void DropPinnedSelection() const {
        if (Word(self + offsetof(ScalarTrackSampler, pinnedSelection)) != 0) {
            CachedKey(0xffffffffu);
            Store(self + offsetof(ScalarTrackSampler, pinnedSelection), 0);
        }
    }
};
struct TrackDefinitionView {
    unsigned address;
    unsigned Header() const { return Word(address + 4u); }
    unsigned Times() const { return Word(address + 8u); }
    unsigned KeyCount() const { return Half(address + 0x0cu); }
    unsigned Slots() const { return address + 0x0eu; }
};

// These are actual native cells, including original argument reuse. The
// scalar original SC becomes an integer key; S4 becomes span then copy width.
struct ScalarFrame {
    unsigned savedEdi, savedEbp, savedEbx, savedEsi;
    unsigned keyCountOrPenultimate;
    unsigned previousTime;
    unsigned slotTable;
    unsigned returnAddress;
    unsigned timeSpanWidth;
    unsigned output;
    unsigned selectorPreviousKey;
};
static_assert(offsetof(ScalarFrame, savedEsi) == 0x0c);
static_assert(offsetof(ScalarFrame, timeSpanWidth) == 0x20);
static_assert(offsetof(ScalarFrame, selectorPreviousKey) == 0x28);

// Four-word SC is successively integer low key, binary32 low time, factor.
// Its S4 is successively time, integer span, and the late slot-table cursor.
struct FourWordFrame {
    unsigned savedEdi, savedEbp, savedEbx, savedEsi;
    unsigned widthWord;
    unsigned slotTable;
    unsigned keyCountPenultimateWidth;
    unsigned header;
    unsigned farEndpoint[4];
    unsigned returnAddress;
    unsigned timeSpanCursor;
    unsigned output;
    unsigned selectorTimeFactor;
};
static_assert(offsetof(FourWordFrame, farEndpoint) == 0x20);
static_assert(offsetof(FourWordFrame, timeSpanCursor) == 0x34);
static_assert(offsetof(FourWordFrame, selectorTimeFactor) == 0x3c);

bool OddStatus(unsigned short status, unsigned mask) {
    // JNP after TEST AH,mask: ordered equality for44h, strict less for05h.
    // Unordered sets two tested bits and therefore does not select copy.
    return __builtin_parity((status >> 8) & mask) != 0;
}

struct ScalarFrameView {
    volatile ScalarFrame* frame;
    unsigned address() const { return reinterpret_cast<unsigned>(frame); }
    void RoundPrevious(unsigned key) const {
        frame->selectorPreviousKey = key;
        asm volatile("fildl %[integer]\n\tfstps %[time]"
            : [time] "=m"(frame->previousTime)
            : [integer] "m"(frame->selectorPreviousKey) : "st", "memory");
    }
    bool EqualsPrevious() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tflds %[previous]\n\tfucompp\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(frame->timeSpanWidth), [previous] "m"(frame->previousTime)
            : "st", "st(1)", "memory");
        return OddStatus(status, 0x44);
    }
    bool PastPenultimate(unsigned key) const {
        frame->keyCountOrPenultimate = key;
        unsigned short status;
        asm volatile("fildl %[key]\n\tfcomps %[when]\n\tfnstsw %%ax"
            : "=a"(status)
            : [key] "m"(frame->keyCountOrPenultimate), [when] "m"(frame->timeSpanWidth)
            : "st", "memory");
        return OddStatus(status, 5);
    }
    bool BeforeZero() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tfcomps %[zero]\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(frame->timeSpanWidth),
              [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
            : "st", "memory");
        return OddStatus(status, 5);
    }
    struct InterpolationPacket { unsigned output, values, factor; };
    InterpolationPacket Interpolation(unsigned high, unsigned self) const {
        unsigned output, values;
        // The original outgoing factor cell F-4 is reserved by the entry.
        // Pin the wide numerator, original S4 span overwrite, late output/
        // values reads, FIDIV and sole FSTP32 in the native order.
        asm volatile(
            "flds %c[when](%[f])\n\t"
            "mov %c[low](%[f]),%%eax\n\t"
            "fsubs %c[previous](%[f])\n\t"
            "sub %%eax,%[span]\n\t"
            "mov %[span],%c[when](%[f])\n\t"
            "mov %c[out](%[f]),%%eax\n\t"
            "mov %c[val](%[self]),%%edx\n\t"
            "fidivl %c[when](%[f])\n\t"
            "fstps -4(%[f])"
            : "=&a"(output), "=&d"(values), [span] "+&r"(high)
            : [f] "r"(frame), [self] "r"(self),
              [when] "i"(offsetof(ScalarFrame, timeSpanWidth)),
              [low] "i"(offsetof(ScalarFrame, selectorPreviousKey)),
              [previous] "i"(offsetof(ScalarFrame, previousTime)),
              [out] "i"(offsetof(ScalarFrame, output)),
              [val] "i"(offsetof(ScalarTrackSampler, values))
            : "st", "memory");
        return {output, values, Word(address() - 4u)};
    }
};

struct FourWordFrameView {
    volatile FourWordFrame* frame;
    unsigned address() const { return reinterpret_cast<unsigned>(frame); }
    void Width(unsigned width) const {
        *reinterpret_cast<volatile unsigned short*>(&frame->widthWord) = width;
    }
    unsigned Width() const { return Half(address() + offsetof(FourWordFrame, widthWord)); }
    void RoundPrevious(unsigned key) const {
        frame->selectorTimeFactor = key;
        asm volatile("fildl %[reuse]\n\tfstps %[reuse]"
            : [reuse] "+m"(frame->selectorTimeFactor) : : "st", "memory");
    }
    bool EqualsPrevious() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tflds %[previous]\n\tfucompp\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(frame->timeSpanCursor), [previous] "m"(frame->selectorTimeFactor)
            : "st", "st(1)", "memory");
        return OddStatus(status, 0x44);
    }
    bool PastPenultimate(unsigned key) const {
        frame->keyCountPenultimateWidth = key;
        unsigned short status;
        asm volatile("fildl %[key]\n\tfcomps %[when]\n\tfnstsw %%ax"
            : "=a"(status)
            : [key] "m"(frame->keyCountPenultimateWidth), [when] "m"(frame->timeSpanCursor)
            : "st", "memory");
        return OddStatus(status, 5);
    }
    bool BeforeZero() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tfcomps %[zero]\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(frame->timeSpanCursor),
              [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
            : "st", "memory");
        return OddStatus(status, 5);
    }
    unsigned Interpolation(unsigned high, unsigned previous) const {
        unsigned width;
        // SC already contains the rounded previous time; the integer low
        // key is held separately, as native ECX. No extra FP narrowing.
        asm volatile(
            "flds %c[when](%[f])\n\t"
            "fsubs %c[factor](%[f])\n\t"
            "sub %[low],%[span]\n\t"
            "mov %[span],%c[when](%[f])\n\t"
            "movzwl %c[width](%[f]),%%eax\n\t"
            "fidivl %c[when](%[f])\n\t"
            "mov %%eax,%c[trip](%[f])\n\t"
            "fstps %c[factor](%[f])"
            : "=&a"(width), [span] "+&r"(high)
            : [f] "r"(frame), [low] "r"(previous),
              [when] "i"(offsetof(FourWordFrame, timeSpanCursor)),
              [factor] "i"(offsetof(FourWordFrame, selectorTimeFactor)),
              [width] "i"(offsetof(FourWordFrame, widthWord)),
              [trip] "i"(offsetof(FourWordFrame, keyCountPenultimateWidth))
            : "st", "memory");
        return width;
    }
};

unsigned ScatterScalar(TrackView track, ScalarFrameView actual, unsigned width,
                        unsigned slots) {
    const unsigned output = actual.frame->output;
    unsigned index = 0;
    actual.frame->timeSpanWidth = width;
    if (Signed(width) >= 4) {
        const unsigned stop = width - 3u;
        unsigned cursor = slots + 4u;
        do {
            // Match the native unrolled read order. For the fourth item its
            // values publication precedes its slot ID; the others reverse it.
            unsigned id = Half(cursor - 4u);
            unsigned values = track.Values();
            Store(output + id * 4u, Word(values + index * 4u));
            id = Half(cursor - 2u);
            values = track.Values();
            Store(output + id * 4u, Word(values + index * 4u + 4u));
            id = Half(cursor);
            values = track.Values();
            Store(output + id * 4u, Word(values + index * 4u + 8u));
            values = track.Values();
            id = Half(cursor + 2u);
            const unsigned value = Word(values + index * 4u + 12u);
            index += 4u;
            cursor += 8u;
            Store(output + id * 4u, value);
        } while (Signed(index) < Signed(stop));
        slots = actual.frame->slotTable;
        width = actual.frame->timeSpanWidth;
    }
    while (Signed(index) < Signed(width)) {
        const unsigned values = track.Values();
        const unsigned id = Half(slots + index * 2u);
        const unsigned value = Word(values + index * 4u);
        ++index;
        Store(output + id * 4u, value);
    }
    return index;
}

unsigned ScatterFourWords(TrackView track, FourWordFrameView actual) {
    const unsigned width = actual.Width();
    unsigned word = 0;
    if (Signed(width) > 0) {
        unsigned cursor = actual.frame->slotTable;
        do {
            const unsigned id = Half(cursor);
            const unsigned values = track.Values();
            const unsigned output = actual.frame->output;
            const unsigned source = values + word * 4u;
            const unsigned target = output + id * 4u;
            Store(target, Word(source));
            Store(target + 4u, Word(source + 4u));
            Store(target + 8u, Word(source + 8u));
            const unsigned last = Word(source + 12u);
            word += 4u;
            cursor += 2u;
            Store(target + 12u, last);
        } while (Signed(word) < Signed(width));
    }
    return word;
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned ScalarTrackSampler::Prepare(unsigned self, const volatile unsigned* time) {
    TrackView{self}.DropPinnedSelection();
    return *time;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned ScalarTrackSampler::Run(unsigned frame, unsigned self, unsigned capturedTime) {
    const TrackView sampler{self};
    const ScalarFrameView actual{reinterpret_cast<volatile ScalarFrame*>(frame)};
    const unsigned index = KeyframeCursor::Find(Pointer(self), Float(capturedTime));
    const unsigned header = TrackDefinitionView{sampler.Track()}.Header();
    const unsigned previous = sampler.CachedKey();
    const unsigned values = sampler.Values();
    const unsigned advanceWidth = Half(header);
    QuantisedRangeAccumulator::Accumulate(Pointer(header), 0, Signed(advanceWidth),
        Signed(previous), Signed(index), Pointer(values), Pointer(values));
    const TrackDefinitionView definition{sampler.Track()};
    sampler.CachedKey(index);
    const unsigned count = definition.KeyCount();
    const unsigned times = definition.Times();
    actual.frame->keyCountOrPenultimate = count;
    const unsigned shape = definition.Header();
    const unsigned width = Half(shape);
    const unsigned slots = definition.Slots();
    actual.frame->slotTable = slots;
    actual.RoundPrevious(index == 0 ? 0u : Half(times + index * 2u - 2u));

    bool copy = actual.EqualsPrevious();
    if (!copy) {
        const unsigned keyCount = actual.frame->keyCountOrPenultimate;
        if (index == keyCount - 1u) {
            const unsigned rereadCount = actual.frame->keyCountOrPenultimate;
            copy = actual.PastPenultimate(Half(times + rereadCount * 2u - 4u));
        }
        if (!copy && index == 0) copy = actual.BeforeZero();
    }
    if (copy) return ScatterScalar(sampler, actual, width, slots);

    const unsigned high = Half(times + index * 2u);
    const auto packet = actual.Interpolation(high, self);
    const TrackInterpolationPacket call{shape, width, index, packet.values,
                                         packet.output, slots, packet.factor};
    return Interpolate(&call);
}

__attribute__((noipa, force_align_arg_pointer))
void FourWordTrackSampler::Prepare(unsigned self) {
    TrackView{self}.DropPinnedSelection();
}

__attribute__((noipa, force_align_arg_pointer))
unsigned FourWordTrackSampler::Run(unsigned frame, unsigned self) {
    const TrackView sampler{self};
    const FourWordFrameView actual{reinterpret_cast<volatile FourWordFrame*>(frame)};
    const TrackDefinitionView definition{sampler.Track()};
    const unsigned count = definition.KeyCount();
    const unsigned times = definition.Times();
    actual.frame->keyCountPenultimateWidth = count;
    const unsigned header = definition.Header();
    const unsigned width = Half(header);
    actual.frame->header = header;
    const unsigned time = actual.frame->timeSpanCursor;
    actual.Width(width);
    const unsigned slots = definition.Slots();
    actual.frame->slotTable = slots;
    const unsigned index = KeyframeCursor::Find(Pointer(self), Float(time));
    const unsigned currentHeader = definition.Header();
    const unsigned previous = sampler.CachedKey();
    const unsigned values = sampler.Values();
    const unsigned advanceWidth = Half(currentHeader);
    QuantisedRangeAccumulator::Accumulate(Pointer(currentHeader), 0, Signed(advanceWidth),
        Signed(previous), Signed(index), Pointer(values), Pointer(values));
    sampler.CachedKey(index);
    const unsigned low = index == 0 ? 0u : Half(times + index * 2u - 2u);
    actual.RoundPrevious(low);

    bool copy = actual.EqualsPrevious();
    if (!copy) {
        const unsigned keyCount = actual.frame->keyCountPenultimateWidth;
        if (index == keyCount - 1u)
            copy = actual.PastPenultimate(Half(times + keyCount * 2u - 4u));
        if (!copy && index == 0) copy = actual.BeforeZero();
    }
    if (copy) return ScatterFourWords(sampler, actual);

    const unsigned high = Half(times + index * 2u);
    unsigned reply = actual.Interpolation(high, low);
    unsigned word = 0;
    if (Signed(reply) > 0) {
        actual.frame->timeSpanCursor = actual.frame->slotTable;
        do {
            const unsigned valuesNow = sampler.Values();
            void* const endpoint = const_cast<unsigned*>(actual.frame->farEndpoint);
            const unsigned heldHeader = actual.frame->header;
            QuantisedRangeAccumulator::Accumulate(Pointer(heldHeader), word, 4,
                Signed(index), Signed(index + 1u), Pointer(valuesNow + word * 4u), endpoint);
            const unsigned cursor = actual.frame->timeSpanCursor;
            const unsigned id = Half(cursor);
            const unsigned output = actual.frame->output;
            const unsigned target = output + id * 4u;
            const unsigned seed = sampler.Values();
            const unsigned factor = actual.frame->selectorTimeFactor;
            math::BlendFourAndNormalize(Float(factor), Pointer(seed + word * 4u),
                                        endpoint, Pointer(target));
            const unsigned nextCursor = actual.frame->timeSpanCursor + 2u;
            reply = actual.frame->keyCountPenultimateWidth;
            word += 4u;
            actual.frame->timeSpanCursor = nextCursor;
        } while (Signed(word) < Signed(reply));
    }
    return reply;
}
}  // namespace nfs::anim
