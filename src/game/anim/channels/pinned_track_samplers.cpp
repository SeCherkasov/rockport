#include "game/anim/channels/track_samplers.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/channels/keyframe_cursor.h"
#include "game/anim/channels/delta_accumulators.h"
#include "core/original_data/shared/objects.h"
#include <type_traits>

namespace nfs::math {
void* BlendFourAndNormalize(float, const void*, const void*, void*);
}

namespace nfs::anim {
namespace {
unsigned Word(unsigned address) { return *reinterpret_cast<const volatile unsigned*>(address); }
unsigned Half(unsigned address) { return *reinterpret_cast<const volatile unsigned short*>(address); }
void Store(unsigned address, unsigned value) { *reinterpret_cast<volatile unsigned*>(address) = value; }
void StoreHalf(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned short*>(address) = value;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }

struct SelectedTrackView {
    unsigned self;
    unsigned Track() const { return Word(self + offsetof(ScalarTrackSampler, track)); }
    unsigned CachedKey() const { return Word(self + offsetof(ScalarTrackSampler, cachedKey)); }
    void CachedKey(unsigned key) const { Store(self + offsetof(ScalarTrackSampler, cachedKey), key); }
    unsigned Values() const { return Word(self + offsetof(ScalarTrackSampler, values)); }
    unsigned Count() const { return Word(self + offsetof(ScalarTrackSampler, selectedCount)); }
    unsigned Selection() const { return Word(self + offsetof(ScalarTrackSampler, selection)); }
    void Selection(unsigned value) const { Store(self + offsetof(ScalarTrackSampler, selection), value); }
    void ChangeSelector(unsigned selector, unsigned changed) const {
        // The entry compared the token BEFORE its final EDI home. Do not
        // repeat that read after a potentially aliasing saved-home write.
        if (changed != 0) {
            CachedKey(0xffffffffu);
            Store(self + offsetof(ScalarTrackSampler, pinnedSelection), selector);
        }
    }
    void Append(unsigned channel) const {
        const unsigned count = Count();
        const unsigned selection = Selection();
        StoreHalf(selection + count * 2u, channel);
        // Native INC is after the WORD store. The store can alias count:
        // reread its current DWORD instead of incrementing the held index.
        Store(self + offsetof(ScalarTrackSampler, selectedCount), Count() + 1u);
    }
};
struct SelectedDefinitionView {
    unsigned address;
    unsigned Count() const { return Half(address + 0x0cu); }
    unsigned Times() const { return Word(address + 8u); }
    unsigned Decoder() const { return Word(address + 4u); }
    unsigned Slots() const { return address + 0x0eu; }
};

struct ScalarPinnedFrame {
    unsigned savedEdi, savedEsi, savedEbp, savedEbx;
    unsigned savedTimes;
    unsigned countOrPenultimate;
    unsigned decoder;
    unsigned returnAddress;
    unsigned timeOrSpan;
    unsigned output;
    unsigned selectorOrLowTime;
};
struct FourWordPinnedFrame {
    unsigned savedEdi, savedEsi, savedEbp, savedEbx;
    unsigned savedTimes;
    unsigned countOrPenultimate;
    unsigned decoder;
    unsigned endpoint[4];
    unsigned returnAddress;
    unsigned timeSpanFactor;
    unsigned output;
    unsigned selectorOrLowTime;
};
static_assert(offsetof(ScalarPinnedFrame, savedTimes) == 0x10);
static_assert(offsetof(ScalarPinnedFrame, timeOrSpan) == 0x20);
static_assert(offsetof(ScalarPinnedFrame, selectorOrLowTime) == 0x28);
static_assert(offsetof(FourWordPinnedFrame, endpoint) == 0x1c);
static_assert(offsetof(FourWordPinnedFrame, timeSpanFactor) == 0x30);
static_assert(offsetof(FourWordPinnedFrame, selectorOrLowTime) == 0x38);

bool OddStatus(unsigned short status, unsigned mask) {
    return __builtin_parity((status >> 8) & mask) != 0;
}
template<class Frame> struct PinnedFrameView {
    volatile Frame* frame;
    unsigned address() const { return reinterpret_cast<unsigned>(frame); }
    volatile unsigned& Time() const {
        if constexpr (std::is_same_v<Frame, ScalarPinnedFrame>) return frame->timeOrSpan;
        else return frame->timeSpanFactor;
    }
    unsigned Selector() const { return frame->selectorOrLowTime; }
    void RoundPrevious(unsigned key) const {
        frame->selectorOrLowTime = key;
        asm volatile("fildl %[reuse]\n\tfstps %[reuse]"
            : [reuse] "+m"(frame->selectorOrLowTime) : : "st", "memory");
    }
    bool EqualsPrevious() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tflds %[low]\n\tfucompp\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(Time()), [low] "m"(frame->selectorOrLowTime)
            : "st", "st(1)", "memory");
        return OddStatus(status, 0x44);
    }
    bool PastPenultimate(unsigned key) const {
        frame->countOrPenultimate = key;
        unsigned short status;
        asm volatile("fildl %[key]\n\tfcomps %[when]\n\tfnstsw %%ax"
            : "=a"(status)
            : [key] "m"(frame->countOrPenultimate), [when] "m"(Time())
            : "st", "memory");
        return OddStatus(status, 5);
    }
    bool BeforeZero() const {
        unsigned short status;
        asm volatile("flds %[when]\n\tfcomps %[zero]\n\tfnstsw %%ax"
            : "=a"(status)
            : [when] "m"(Time()),
              [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
            : "st", "memory");
        return OddStatus(status, 5);
    }
};

// Both native inputs are MOVZX WORD. MUL AAA...AB -> high SHR3 divides
// this unsigned offset by12; MOVZX DL then truncates the quotient to BYTE.
unsigned SelectorBit(unsigned short offset) {
    return static_cast<unsigned char>(offset / 12u);
}
unsigned AllocateSelection(unsigned width) {
    using Allocate = unsigned NFS_THISCALL(void*, unsigned);
    const unsigned manager = reinterpret_cast<unsigned>(::nfs::anim::ReadCurrentAnimationChannelManagerVolatile());
    const unsigned vtable = Word(manager);
    auto* const allocate = reinterpret_cast<Allocate*>(Word(vtable + 0x14u));
    return allocate(Pointer(manager), width * 2u);
}
template<class Frame>
void BuildSelection(SelectedTrackView sampler, PinnedFrameView<Frame> actual,
                     unsigned slots, unsigned width, bool fourWords) {
    sampler.Selection(AllocateSelection(width));
    const unsigned iterations = fourWords ? ((width - 1u) >> 2) + 1u : width;
    unsigned channel = 0;
    do {
        const unsigned offset = Half(slots + channel * 2u);
        const unsigned bit = SelectorBit(offset);
        // The allocator and earlier selection WORD stores may have changed
        // original SC. Native reloads that actual pointer each iteration.
        const unsigned selector = actual.Selector();
        const unsigned bits = Word(selector + (bit >> 5) * 4u);
        if ((bits & (1u << (bit & 31u))) != 0) sampler.Append(channel);
        ++channel;
    } while (channel != iterations);
}
template<class Frame>
unsigned FindAndAccumulate(SelectedTrackView sampler, PinnedFrameView<Frame> actual,
                            unsigned span) {
    const unsigned time = actual.Time();
    const unsigned index = KeyframeCursor::Find(Pointer(sampler.self), Float(time));
    // Native order crosses the packet: selection, count, cached key,
    // current values, current track, then current decoder publication.
    const unsigned selection = sampler.Selection();
    const unsigned count = sampler.Count();
    const unsigned previous = sampler.CachedKey();
    const unsigned values = sampler.Values();
    const unsigned decoder = SelectedDefinitionView{sampler.Track()}.Decoder();
    MorphTargetAccumulator::Accumulate(Pointer(decoder), Signed(span), Signed(previous),
        Signed(index), Pointer(values), Pointer(values), Signed(count), Pointer(selection));
    sampler.CachedKey(index);
    return index;
}
template<class Frame>
bool CopyAtKey(PinnedFrameView<Frame> actual, unsigned times, unsigned index,
                 unsigned& low) {
    low = index == 0 ? 0u : Half(times + index * 2u - 2u);
    actual.RoundPrevious(low);
    if (actual.EqualsPrevious()) return true;
    const unsigned count = actual.frame->countOrPenultimate;
    if (index == count - 1u && actual.PastPenultimate(Half(times + count * 2u - 4u)))
        return true;
    return index == 0 && actual.BeforeZero();
}

unsigned CopyScalarSelection(SelectedTrackView sampler, unsigned slots,
                              PinnedFrameView<ScalarPinnedFrame> actual) {
    unsigned count = sampler.Count();
    unsigned index = 0;
    if (Signed(count) > 0) {
        const unsigned output = actual.frame->output;
        do {
            const unsigned selection = sampler.Selection();
            const unsigned channel = Half(selection + index * 2u);
            const unsigned slot = Half(slots + channel * 2u);
            const unsigned values = sampler.Values();
            Store(output + slot * 4u, Word(values + channel * 4u));
            count = sampler.Count();
            ++index;
        } while (Signed(index) < Signed(count));
    }
    return index;
}
unsigned CopyFourWordSelection(SelectedTrackView sampler, unsigned slots,
                                PinnedFrameView<FourWordPinnedFrame> actual) {
    unsigned count = sampler.Count();
    unsigned index = 0;
    if (Signed(count) > 0) {
        const unsigned output = actual.frame->output;
        do {
            const unsigned selection = sampler.Selection();
            const unsigned channel = Half(selection + index * 2u);
            const unsigned values = sampler.Values();
            const unsigned slot = Half(slots + channel * 2u);
            const unsigned source = values + channel * 16u;
            const unsigned first = Word(source);
            const unsigned target = output + slot * 4u;
            Store(target, first);
            Store(target + 4u, Word(source + 4u));
            Store(target + 8u, Word(source + 8u));
            Store(target + 12u, Word(source + 12u));
            count = sampler.Count();
            ++index;
        } while (Signed(index) < Signed(count));
    }
    return index;
}

struct ScalarNumeratorContext { unsigned self, highAddress, low; };
PinnedInterpolationPacket ScalarInterpolation(SelectedTrackView sampler,
    PinnedFrameView<ScalarPinnedFrame> actual, unsigned times, unsigned index,
    unsigned low, unsigned slots) {
    const ScalarNumeratorContext context{sampler.self, times + index * 2u, low};
    unsigned output, values, scratch;
    // The original outgoing F-4/F-8/F-C cells are reserved by the raw entry.
    // Pin the wide numerator around their writes and the late high/count/
    // output/values reads. FSTP32 overwrites the native F-C placeholder once.
    asm volatile(
        "mov %c[selfCell](%[c]),%%edx\n\t"
        "mov %c[selection](%%edx),%%edx\n\t"
        "flds %c[time](%[f])\n\t"
        "fsubs %c[lowTime](%[f])\n\t"
        "mov %%edx,-4(%[f])\n\t"
        "mov %c[highCell](%[c]),%%edx\n\t"
        "movzwl (%%edx),%%edx\n\t"
        "sub %c[lowCell](%[c]),%%edx\n\t"
        "mov %%edx,%c[time](%[f])\n\t"
        "mov %c[selfCell](%[c]),%%eax\n\t"
        "mov %c[count](%%eax),%%eax\n\t"
        "mov %%eax,-8(%[f])\n\t"
        "fidivl %c[time](%[f])\n\t"
        "mov %c[out](%[f]),%%eax\n\t"
        "mov %c[lowCell](%[c]),%%ecx\n\t"
        "mov %%ecx,-12(%[f])\n\t"
        "mov %c[selfCell](%[c]),%%ecx\n\t"
        "mov %c[values](%%ecx),%%ecx\n\t"
        "fstps -12(%[f])"
        : "=&a"(output), "=&c"(values), "=&d"(scratch)
        : [f] "r"(actual.frame), [c] "r"(&context),
          [selfCell] "i"(offsetof(ScalarNumeratorContext, self)),
          [highCell] "i"(offsetof(ScalarNumeratorContext, highAddress)),
          [lowCell] "i"(offsetof(ScalarNumeratorContext, low)),
          [selection] "i"(offsetof(ScalarTrackSampler, selection)),
          [count] "i"(offsetof(ScalarTrackSampler, selectedCount)),
          [values] "i"(offsetof(ScalarTrackSampler, values)),
          [time] "i"(offsetof(ScalarPinnedFrame, timeOrSpan)),
          [lowTime] "i"(offsetof(ScalarPinnedFrame, selectorOrLowTime)),
          [out] "i"(offsetof(ScalarPinnedFrame, output))
        : "st", "cc", "memory");
    (void)scratch;
    const unsigned decoder = actual.frame->decoder;
    return {decoder, index, values, output, slots, Word(actual.address() - 12u),
              Word(actual.address() - 8u), Word(actual.address() - 4u)};
}
unsigned FourWordFactor(SelectedTrackView sampler,
    PinnedFrameView<FourWordPinnedFrame> actual, unsigned high, unsigned low) {
    unsigned count;
    asm volatile(
        "flds %c[time](%[f])\n\t"
        "fsubs %c[lowTime](%[f])\n\t"
        "sub %[low],%[span]\n\t"
        "mov %[span],%c[time](%[f])\n\t"
        "mov %c[count](%[self]),%%eax\n\t"
        "fidivl %c[time](%[f])\n\t"
        "fstps %c[time](%[f])"
        : "=&a"(count), [span] "+&r"(high)
        : [f] "r"(actual.frame), [self] "r"(sampler.self), [low] "r"(low),
          [time] "i"(offsetof(FourWordPinnedFrame, timeSpanFactor)),
          [lowTime] "i"(offsetof(FourWordPinnedFrame, selectorOrLowTime)),
          [count] "i"(offsetof(FourWordTrackSampler, selectedCount))
        : "st", "cc", "memory");
    return count;
}
}  // namespace

__attribute__((noipa, force_align_arg_pointer))
unsigned ScalarTrackSampler::RunPinned(unsigned frame, unsigned self,
                                        unsigned selector, unsigned changed) {
    const SelectedTrackView sampler{self};
    const PinnedFrameView<ScalarPinnedFrame> actual{
        reinterpret_cast<volatile ScalarPinnedFrame*>(frame)};
    sampler.ChangeSelector(selector, changed);
    const SelectedDefinitionView definition{sampler.Track()};
    const unsigned count = definition.Count();
    unsigned times = definition.Times();
    actual.frame->countOrPenultimate = count;
    const unsigned decoder = definition.Decoder();
    const unsigned slots = definition.Slots();
    const unsigned selection = sampler.Selection();
    actual.frame->decoder = decoder;
    const unsigned width = Half(decoder);
    actual.frame->savedTimes = times;
    if (selection == 0 && width != 0) {
        BuildSelection(sampler, actual, slots, width, false);
        times = actual.frame->savedTimes;
    }
    const unsigned index = FindAndAccumulate(sampler, actual, 1);
    unsigned low;
    if (CopyAtKey(actual, times, index, low))
        return CopyScalarSelection(sampler, slots, actual);
    const auto packet = ScalarInterpolation(sampler, actual, times, index, low, slots);
    return InterpolatePinned(&packet);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned FourWordTrackSampler::RunPinned(unsigned frame, unsigned self,
                                          unsigned selector, unsigned changed) {
    const SelectedTrackView sampler{self};
    const PinnedFrameView<FourWordPinnedFrame> actual{
        reinterpret_cast<volatile FourWordPinnedFrame*>(frame)};
    sampler.ChangeSelector(selector, changed);
    const SelectedDefinitionView definition{sampler.Track()};
    const unsigned count = definition.Count();
    const unsigned selection = sampler.Selection();
    unsigned times = definition.Times();
    actual.frame->countOrPenultimate = count;
    const unsigned decoder = definition.Decoder();
    actual.frame->decoder = decoder;
    const unsigned width = Half(decoder);
    actual.frame->savedTimes = times;
    const unsigned slots = definition.Slots();
    if (selection == 0 && width != 0) {
        BuildSelection(sampler, actual, slots, width, true);
        times = actual.frame->savedTimes;
    }
    const unsigned index = FindAndAccumulate(sampler, actual, 4);
    unsigned low;
    if (CopyAtKey(actual, times, index, low))
        return CopyFourWordSelection(sampler, slots, actual);
    const unsigned high = Half(times + index * 2u);
    unsigned reply = FourWordFactor(sampler, actual, high, low);
    unsigned selected = 0;
    if (Signed(reply) > 0) {
        do {
            const unsigned selectionNow = sampler.Selection();
            const unsigned first = Half(selectionNow + selected * 2u);
            void* const endpoint = const_cast<unsigned*>(actual.frame->endpoint);
            const unsigned values = sampler.Values();
            const unsigned heldDecoder = actual.frame->decoder;
            QuantisedRangeAccumulator::Accumulate(Pointer(heldDecoder), first * 4u, 4,
                Signed(index), Signed(index + 1u), Pointer(values + first * 16u), endpoint);
            const unsigned currentSelection = sampler.Selection();
            const unsigned channel = Half(currentSelection + selected * 2u);
            const unsigned slot = Half(slots + channel * 2u);
            const unsigned output = actual.frame->output;
            const unsigned target = output + slot * 4u;
            const unsigned currentValues = sampler.Values();
            const unsigned factor = actual.Time();
            math::BlendFourAndNormalize(Float(factor), Pointer(currentValues + channel * 16u),
                                        endpoint, Pointer(target));
            reply = sampler.Count();
            ++selected;
        } while (Signed(selected) < Signed(reply));
    }
    return reply;
}
}  // namespace nfs::anim
