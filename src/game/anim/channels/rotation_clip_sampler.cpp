#include "game/anim/channels/rotation_clip_sampler.h"
#include "game/anim/channels/packed_rotation_track.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {

unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void Store(unsigned address, unsigned word) {
    *reinterpret_cast<volatile unsigned*>(address) = word;
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
float Float(unsigned word) { return __builtin_bit_cast(float, word); }
unsigned Expand(unsigned word) {
    return ((word & 0x8000u) << 16) | ((word & 0x7fffu) << 15);
}

// Actual F=S-44h after reserve34h and four saved-register homes. Output,
// AnimatedNames and ConstantCount are contextual views of ONE original S8
// cell; ScaleTemporary and ClipBackup likewise share F1C. No local mirror.
struct SampleFrame {
    volatile unsigned* words;
    volatile unsigned& KeyIndex() const { return words[0x10 / 4]; }
    volatile unsigned& BlendBits() const { return words[0x14 / 4]; }
    volatile float& Blend() const {
        return *reinterpret_cast<volatile float*>(&BlendBits());
    }
    volatile unsigned& SelfFlagWord() const { return words[0x18 / 4]; }
    volatile unsigned char& InterpolateByte() const {
        return *reinterpret_cast<volatile unsigned char*>(&SelfFlagWord());
    }
    volatile unsigned& ScaleTemporary() const { return words[0x1c / 4]; }
    volatile unsigned& ClipBackup() const { return words[0x1c / 4]; }
    volatile unsigned& IntegerTemporary() const { return words[0x20 / 4]; }
    volatile unsigned& CurrentX() const { return words[0x24 / 4]; }
    volatile unsigned& CurrentY() const { return words[0x28 / 4]; }
    volatile unsigned& CurrentZ() const { return words[0x2c / 4]; }
    volatile unsigned& CurrentW() const { return words[0x30 / 4]; }
    volatile unsigned& NextX() const { return words[0x34 / 4]; }
    volatile unsigned& NextY() const { return words[0x38 / 4]; }
    volatile unsigned& NextZ() const { return words[0x3c / 4]; }
    volatile unsigned& NextW() const { return words[0x40 / 4]; }
    volatile float& Time() const {
        return *reinterpret_cast<volatile float*>(&words[0x48 / 4]);
    }
    volatile unsigned& TimeBits() const { return words[0x48 / 4]; }
    volatile unsigned& Output() const { return words[0x4c / 4]; }
    volatile unsigned& AnimatedNames() const { return words[0x4c / 4]; }
    volatile unsigned& ConstantCount() const { return words[0x4c / 4]; }
    volatile unsigned& Extra() const { return words[0x50 / 4]; }
};
struct ClipView {
    unsigned address;
    unsigned KeyTimes() const { return Word(address + 8u); }
    unsigned Names() const { return Word(address + 0x0cu); }
    unsigned Listener() const { return Word(address + 0x10u); }
    unsigned Keys() const { return Half(address + 0x14u); }
    unsigned Animated() const { return Byte(address + 0x16u); }
    unsigned Constant() const { return Byte(address + 0x17u); }
    unsigned Row(unsigned values) const { return address + 0x18u + values * 8u; }
};

void ScaleTime(SampleFrame frame) {
    // FILD32 -> FMUL32 -> FSTP32 in the actual original S4 cell.
    const auto& scale = frame.ScaleTemporary();
    auto& time = frame.Time();
    asm volatile("fildl %[scale]; fmuls %[time]; fstps %[time]"
        : [time] "+m"(time) : [scale] "m"(scale) : "st", "memory");
}

// Preserve native read-ahead and the first live x87 contribution in a
// single block. The names cell and name BYTE are read only after NextW's
// source WORD; NextW scratch is published after FMUL/FADD, before FSTP X.
unsigned BlendFirst(SampleFrame frame, unsigned nextEnd, unsigned output,
                      unsigned channel, unsigned heldNextY) {
    unsigned destination;
    unsigned bits;
    asm volatile(
        "mov %[y],%[dest]; mov %[dest],%[bits]; "
        "and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[dest]; shl $15,%[dest]; or %[dest],%[bits]; "
        "flds 0x34(%[f]); fsubs 0x24(%[f]); "
        "movzwl -2(%[end]),%[dest]; mov %[bits],0x38(%[f]); "
        "mov %[dest],%[bits]; and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[dest]; shl $15,%[dest]; or %[dest],%[bits]; "
        "movzwl (%[end]),%[dest]; mov %[bits],0x3c(%[f]); "
        "mov %[dest],%[bits]; and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[dest]; shl $15,%[dest]; or %[dest],%[bits]; "
        "mov 0x4c(%[f]),%[dest]; "
        "movzbl (%[dest],%[index]),%[dest]; "
        "fmuls 0x14(%[f]); lea (%[dest],%[dest],2),%[dest]; "
        "fadds 0x24(%[f]); mov %[bits],0x40(%[f]); "
        "shl $4,%[dest]; lea 0x10(%[out],%[dest]),%[dest]; "
        "fstps (%[dest])"
        : [dest] "=&r"(destination), [bits] "=&r"(bits)
        : [f] "r"(frame.words), [end] "r"(nextEnd), [out] "r"(output),
          [index] "r"(channel), [y] "g"(heldNextY)
        : "cc", "st", "memory");
    return destination;
}
void BlendRemaining(SampleFrame frame, unsigned destination) {
    // Each original 32-bit operand is reloaded after the previous output
    // store. No intermediate 32-bit product/difference rounding is added.
    const auto* current = &frame.CurrentY();
    const auto* next = &frame.NextY();
    const auto* blend = &frame.BlendBits();
    asm volatile(
        "flds 0(%[n]); fsubs 0(%[c]); fmuls (%[b]); fadds 0(%[c]); fstps 4(%[d]); "
        "flds 4(%[n]); fsubs 4(%[c]); fmuls (%[b]); fadds 4(%[c]); fstps 8(%[d]); "
        "flds 8(%[n]); fsubs 8(%[c]); fmuls (%[b]); fadds 8(%[c]); fstps 12(%[d])"
        : : [n] "r"(next), [c] "r"(current), [b] "r"(blend),
            [d] "r"(destination) : "st", "memory");
}

// Existing six-word thiscall packet. Its declaration deliberately describes
// a captured physical EAX, not an inferred semantic listener return value.
using ListenerPacket = unsigned NFS_THISCALL(void*, float, void*, void*,
                                             unsigned, int, float);

}  // namespace

class RotationClipSampler::Walk {
public:
    Walk(SampleFrame frame, unsigned self) : frame_(frame), self_(self) {}

    unsigned Run(unsigned initialScalingByte) {
        if ((initialScalingByte & 0xffu) != 0) {
            frame_.ScaleTemporary() = Byte(self_ + 0x13u);
            ScaleTime(frame_);
        }
        clip_ = ClipView{Word(self_ + 0x0cu)};
        const float conversionTime = frame_.Time();
        frame_.ClipBackup() = clip_.address;
        const int key = math::IntegerConversion::ToInt32FromFloat(conversionTime);
        const unsigned times = clip_.KeyTimes();
        frame_.IntegerTemporary() = static_cast<unsigned>(key);
        frame_.BlendBits() = 0;
        SelectKey(key, times);

        // The last-key guard reads the count before clearing the flag.
        // SelectKey holds the native EDI index separately from its cell.
        const unsigned extra = frame_.Extra();
        *reinterpret_cast<volatile unsigned short*>(self_ + 0x10u) =
            static_cast<unsigned short>(index_);
        if (extra != 0) {
            SampleMasked(extra);
        } else {
            SampleUnmasked();
            index_ = frame_.KeyIndex();
        }
        NotifyListener();
        return eax_;
    }

private:
    void FinishSelection(unsigned lastKey) {
        if (Signed(index_) >= Signed(lastKey)) SetInterpolation(false);
    }
    void SetInterpolation(bool value) {
        interpolate_ = value;
        frame_.InterpolateByte() = static_cast<unsigned char>(value);
    }
    void SelectKey(int key, unsigned times) {
        if (times == 0) {
            if (key < 0) {
                frame_.KeyIndex() = 0;
                index_ = 0;
            } else {
                const unsigned count = clip_.Keys();
                frame_.KeyIndex() = key < static_cast<int>(count)
                    ? static_cast<unsigned>(key) : count - 1u;
                index_ = frame_.KeyIndex();
            }
            const long double integer = Signed(frame_.IntegerTemporary());
            const float compareTime = frame_.Time();
            const bool interpolate = static_cast<long double>(compareTime) != integer;
            const float subtractTime = frame_.Time();
            const unsigned last = clip_.Keys() - 1u;
            SetInterpolation(interpolate);
            frame_.Blend() = static_cast<float>(
                static_cast<long double>(subtractTime) - integer);
            FinishSelection(last);
            return;
        }

        const unsigned first = Half(times);
        frame_.IntegerTemporary() = first;
        unsigned selectedBranch;
        if (key < static_cast<int>(first)) {
            frame_.KeyIndex() = 0;
            selectedBranch = 0;
        } else {
            const unsigned cached = Half(self_ + 0x10u);
            unsigned cursor = cached < 1u ? 0u : cached - 1u;
            unsigned walk = times + cursor * 2u;
            const unsigned at = Half(walk);
            if (static_cast<int>(at) > key) {
                if (Signed(cursor) > 0) {
                    do {
                        if (static_cast<int>(Half(walk)) <= key) break;
                        --cursor;
                        walk -= 2u;
                    } while (Signed(cursor) > 0);
                }
            } else {
                const unsigned last = clip_.Keys() - 2u;
                if (Signed(cursor) < Signed(last)) {
                    walk += 2u;
                    do {
                        if (static_cast<int>(Half(walk)) > key) break;
                        ++cursor;
                        walk += 2u;
                    } while (Signed(cursor) < Signed(last));
                }
            }
            selectedBranch = cursor + 1u;
            frame_.KeyIndex() = selectedBranch;
        }

        if (selectedBranch == 0) {
            const float zero = *reinterpret_cast<const volatile float*>(
                NFS_AT(sharedFloatZero));
            const float time = frame_.Time();
            if (static_cast<long double>(time) == static_cast<long double>(zero)) {
                SetInterpolation(false);
            } else {
                interpolate_ = true;
                // Native FILD reads actual F20 before the partial flag store;
                // FDIVR reads original Time only after that store.
                asm volatile(
                    "fildl %[first]; movb $1,%[flag]; "
                    "fdivrs %[time]; fstps %[blend]"
                    : [flag] "=m"(frame_.InterpolateByte()),
                      [blend] "=m"(frame_.Blend())
                    : [first] "m"(frame_.IntegerTemporary()),
                      [time] "m"(frame_.Time())
                    : "st", "memory");
            }
        } else {
            const unsigned selected = frame_.KeyIndex();
            const unsigned low = Half(times + selected * 2u - 2u);
            frame_.IntegerTemporary() = low;
            const long double lower = Signed(frame_.IntegerTemporary());
            const float time = frame_.Time();
            if (static_cast<long double>(time) == lower) {
                SetInterpolation(false);
            } else {
                const unsigned high = Half(times + selected * 2u);
                interpolate_ = true;
                // Keep the compared lower key wide in ST0. The numerator
                // FSUB precedes F20 publication; FILD must reread actual F20
                // before the partial flag store. Only final FSTP narrows.
                asm volatile(
                    "flds %[time]; fsub %%st(1),%%st; "
                    "mov %[high],%[integer]; fildl %[integer]; "
                    "movb $1,%[flag]; fsub %%st(2),%%st; "
                    // GAS AT&T FDIVRP encodes native DE F9: ST1 / ST0.
                    "fdivrp %%st,%%st(1); fstps %[blend]; fstp %%st(0)"
                    : [integer] "=m"(frame_.IntegerTemporary()),
                      [flag] "=m"(frame_.InterpolateByte()),
                      [blend] "=m"(frame_.Blend())
                    : [high] "r"(high), [time] "m"(frame_.Time()),
                      [lower] "t"(lower)
                    : "st", "st(1)", "st(2)", "memory");
            }
        }
        const unsigned last = clip_.Keys() - 1u;
        index_ = frame_.KeyIndex();
        FinishSelection(last);
    }

    void SampleMasked(unsigned heldExtra) {
        const unsigned factor = frame_.BlendBits();
        const unsigned flag = frame_.SelfFlagWord();
        output_ = frame_.Output();
        const unsigned time = frame_.TimeBits();
        eax_ = PackedRotationTrack::Sample(reinterpret_cast<void*>(self_),
            Float(time), reinterpret_cast<void*>(output_),
            reinterpret_cast<const unsigned*>(heldExtra), flag,
            Signed(index_), Float(factor));
    }

    void SampleUnmasked() {
        eax_ = Word(self_ + 0x14u);
        if (eax_ != 0) Store(self_ + 0x14u, 0);
        const unsigned channels = clip_.Animated();
        output_ = frame_.Output();
        unsigned row = clip_.Row(channels * index_);
        const bool blend = interpolate_;
        const unsigned names = clip_.Names();
        frame_.AnimatedNames() = names;
        eax_ = row;
        if (blend && Signed(index_) < Signed(clip_.Keys() - 1u)) {
            const unsigned stride = clip_.Animated();
            unsigned next = clip_.Row((index_ + 1u) * stride);
            for (unsigned channel = 0; channel < channels; ++channel) {
                const unsigned x = Expand(Half(row));
                const unsigned y = Half(row + 2u);
                frame_.CurrentX() = x;
                frame_.CurrentY() = Expand(y);
                frame_.CurrentZ() = Expand(Half(row + 4u));
                const unsigned w = Half(row + 6u);
                const unsigned nextX = Half(next);
                frame_.CurrentW() = Expand(w);
                const unsigned nextY = Half(next + 2u);
                frame_.NextX() = Expand(nextX);
                const unsigned destination =
                    BlendFirst(frame_, next + 6u, output_, channel, nextY);
                row += 8u;
                next += 8u;
                BlendRemaining(frame_, destination);
                eax_ = row;
            }
        } else {
            for (unsigned channel = 0; channel < channels; ++channel) {
                const unsigned x = Half(row);
                const unsigned currentNames = frame_.AnimatedNames();
                const unsigned name = Byte(currentNames + channel);
                const unsigned destination = output_ + name * 0x30u + 0x10u;
                Store(destination, Expand(x));
                Store(destination + 4u, Expand(Half(row + 2u)));
                Store(destination + 8u, Expand(Half(row + 4u)));
                Store(destination + 12u, Expand(Half(row + 6u)));
                row += 8u;
                eax_ = row;
            }
        }
        if (channels != 0) clip_ = ClipView{frame_.ClipBackup()};
        SampleConstants();
    }

    void SampleConstants() {
        const unsigned constants = clip_.Constant();
        frame_.ConstantCount() = constants;
        if (constants == 0) return;
        const unsigned stride = clip_.Animated();
        const unsigned keys = clip_.Keys();
        const unsigned names = clip_.Names() + stride;
        unsigned row = clip_.Row(keys * stride);
        unsigned channel = 0;
        do {
            const unsigned x = Half(row);
            const unsigned name = Byte(names + channel);
            const unsigned destination = output_ + name * 0x30u + 0x10u;
            Store(destination, Expand(x));
            Store(destination + 4u, Expand(Half(row + 2u)));
            Store(destination + 8u, Expand(Half(row + 4u)));
            Store(destination + 12u, Expand(Half(row + 6u)));
            row += 8u;
            eax_ = frame_.ConstantCount();
            ++channel;
        } while (Signed(channel) < Signed(eax_));
        clip_ = ClipView{frame_.ClipBackup()};
    }

    void NotifyListener() {
        const unsigned listener = clip_.Listener();
        if (listener == 0) return;
        const unsigned factor = frame_.BlendBits();
        const unsigned flag = frame_.SelfFlagWord();
        const unsigned extra = frame_.Extra();
        const unsigned time = frame_.TimeBits();
        eax_ = CodeAt<ListenerPacket>(0x0049b740u)(
            reinterpret_cast<void*>(listener), Float(time),
            reinterpret_cast<void*>(output_), reinterpret_cast<void*>(extra),
            flag, Signed(index_), Float(factor));
    }

    SampleFrame frame_;
    unsigned self_;
    ClipView clip_{};
    unsigned index_{};
    unsigned output_{};
    unsigned eax_{};
    bool interpolate_{};
};

unsigned RotationClipSampler::Run(volatile unsigned* frame, unsigned self,
                                  unsigned initialScalingByte) {
    return Walk(SampleFrame{frame}, self).Run(initialScalingByte);
}

}  // namespace nfs::anim
