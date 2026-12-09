#include "game/anim/channels/packed_rotation_track.h"

namespace nfs::anim {
namespace {

// Only the actual native frame. Forming these references does not load.
// Contextual aliases expose argument cells reused after their held values
// have been captured; this is not a guessed descriptor/private-frame layout.
struct RotationFrame {
    volatile unsigned* words;
    volatile unsigned& AnimatedCount() const { return words[0x10 / 4]; }
    volatile unsigned& TrackBackup() const { return words[0x14 / 4]; }
    volatile unsigned& CurrentX() const { return words[0x18 / 4]; }
    volatile unsigned& CurrentY() const { return words[0x1c / 4]; }
    volatile unsigned& CurrentZ() const { return words[0x20 / 4]; }
    volatile unsigned& CurrentW() const { return words[0x24 / 4]; }
    volatile unsigned& NextX() const { return words[0x28 / 4]; }
    volatile unsigned& NextY() const { return words[0x2c / 4]; }
    volatile unsigned& NextZ() const { return words[0x30 / 4]; }
    volatile unsigned& NextW() const { return words[0x34 / 4]; }
    volatile unsigned& OutputWords() const { return words[0x40 / 4]; }
    volatile unsigned& AnimatedNames() const { return words[0x40 / 4]; }
    volatile unsigned& Mask() const { return words[0x44 / 4]; }
    volatile unsigned& Interpolate() const { return words[0x48 / 4]; }
    volatile unsigned& ChannelIndex() const { return words[0x48 / 4]; }
    volatile unsigned& FrameNumber() const { return words[0x4c / 4]; }
    volatile unsigned& NextRow() const { return words[0x4c / 4]; }
    volatile unsigned& RowDelta() const { return words[0x4c / 4]; }
    volatile unsigned& Blend() const { return words[0x50 / 4]; }
    volatile unsigned& ConstantCount() const { return words[0x50 / 4]; }
};

// Proven header fields only: name bytes at track+C, frame count WORD14,
// animated BYTE16 and constant BYTE17; packed 8-byte rows start at18.
struct TrackView {
    unsigned address;
    unsigned Names() const {
        return *reinterpret_cast<const volatile unsigned*>(address + 0x0cu);
    }
    unsigned Frames() const {
        return *reinterpret_cast<const volatile unsigned short*>(address + 0x14u);
    }
    unsigned Animated() const {
        return *reinterpret_cast<const volatile unsigned char*>(address + 0x16u);
    }
    unsigned Constant() const {
        return *reinterpret_cast<const volatile unsigned char*>(address + 0x17u);
    }
    unsigned Row(unsigned values) const { return address + 0x18u + values * 8u; }
};
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
unsigned Byte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void Store(unsigned address, unsigned value) {
    *reinterpret_cast<volatile unsigned*>(address) = value;
}
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
unsigned Expand(unsigned word) {
    return ((word & 0x8000u) << 16) | ((word & 0x7fffu) << 15);
}
bool Selected(unsigned mask, unsigned name) {
    return (Word(mask + (name >> 5) * 4u) & (1u << (name & 31u))) != 0;
}

// Native first interpolation overlaps integer unpacking with live ST0.
// Capture the NextZ source WORD before publishing NextY, and NextW's
// before publishing NextZ. NextW is stored after FMUL blend/FADD CurrentX
// but before output X; NextY follows FLD NextX/FSUB CurrentX.
// Source/current/next/output may alias the actual scratch cells, so these
// stores and late operand loads must remain inside one ordered x87 block.
void BlendFirst(RotationFrame frame, unsigned nextEnd, unsigned output,
                 unsigned heldNextY) {
    auto& out = *reinterpret_cast<volatile float*>(output);
    const auto& nextZ = *reinterpret_cast<const volatile unsigned short*>(nextEnd - 2u);
    const auto& nextW = *reinterpret_cast<const volatile unsigned short*>(nextEnd);
    const auto& nextX = *reinterpret_cast<const volatile float*>(&frame.NextX());
    const auto& currentX = *reinterpret_cast<const volatile float*>(&frame.CurrentX());
    const auto& blend = *reinterpret_cast<const volatile float*>(&frame.Blend());
    unsigned packed;
    unsigned bits;
    asm volatile(
        "mov %[y],%[packed]; mov %[packed],%[bits]; "
        "and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[packed]; shl $15,%[packed]; or %[packed],%[bits]; "
        "flds %[nx]; fsubs %[cx]; movzwl %[z],%[packed]; "
        "mov %[bits],%[ny]; mov %[packed],%[bits]; "
        "and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[packed]; shl $15,%[packed]; or %[packed],%[bits]; "
        "movzwl %[w],%[packed]; mov %[bits],%[nz]; "
        "mov %[packed],%[bits]; "
        "and $0x8000,%[bits]; shl $16,%[bits]; "
        "and $0x7fff,%[packed]; shl $15,%[packed]; or %[packed],%[bits]; "
        "fmuls %[blend]; fadds %[cx]; mov %[bits],%[nw]; fstps %[out]"
        : [packed] "=&r"(packed), [bits] "=&r"(bits),
          [ny] "=m"(frame.NextY()), [nz] "=m"(frame.NextZ()),
          [nw] "=m"(frame.NextW()), [out] "=m"(out)
        : [y] "g"(heldNextY), [z] "m"(nextZ), [w] "m"(nextW),
          [nx] "m"(nextX), [cx] "m"(currentX), [blend] "m"(blend)
        : "cc", "st", "memory");
}

void BlendRemaining(const volatile unsigned* current,
                     const volatile unsigned* next,
                     const volatile unsigned* blend, unsigned output) {
    const auto& a = *reinterpret_cast<const volatile float*>(current);
    const auto& b = *reinterpret_cast<const volatile float*>(next);
    const auto& factor = *reinterpret_cast<const volatile float*>(blend);
    auto& out = *reinterpret_cast<volatile float*>(output);
    asm volatile("flds %1; fsubs %2; fmuls %3; fadds %2; fstps %0"
                 : "=m"(out) : "m"(b), "m"(a), "m"(factor)
                 : "st", "memory");
}
}  // namespace

class PackedRotationTrack::Walk {
public:
    Walk(RotationFrame frame, unsigned channel, unsigned heldMask)
        : frame_(frame), channel_(channel), mask_(heldMask) {}

    unsigned Run() {
        track_ = Word(channel_ + 0x0cu);
        const unsigned animated = TrackView{track_}.Animated();
        const unsigned number = frame_.FrameNumber();
        output_ = frame_.OutputWords();
        const bool interpolate = Byte(
            reinterpret_cast<unsigned>(&frame_.Interpolate())) != 0;
        const unsigned current = TrackView{track_}.Row(animated * number);
        const unsigned names = TrackView{track_}.Names();
        frame_.TrackBackup() = track_;
        frame_.AnimatedCount() = animated;
        frame_.AnimatedNames() = names;

        bool blended = false;
        if (interpolate) {
            const unsigned last = TrackView{track_}.Frames() - 1u;
            if (Signed(number) < Signed(last)) {
                const unsigned nextCount = TrackView{track_}.Animated();
                const unsigned next = TrackView{track_}.Row((number + 1u) * nextCount);
                frame_.NextRow() = next;
                frame_.ChannelIndex() = 0;
                BlendAnimated(current, next, animated);
                blended = true;
            }
        }
        if (!blended) CopyAnimated(current, animated);
        CopyConstants();
        return output_;
    }

private:
    void BlendAnimated(unsigned current, unsigned next, unsigned count) {
        if (Signed(count) <= 0) return;
        const unsigned publishedNext = frame_.NextRow();
        unsigned here = current;
        unsigned nextEnd = next + 6u;
        frame_.RowDelta() = current - publishedNext;
        unsigned index = 0;
        do {
            const unsigned names = frame_.AnimatedNames();
            const unsigned name = Byte(names + index);
            const unsigned mask = frame_.Mask();
            if (Selected(mask, name)) {
                // Native packed reads lead the previous scratch publication.
                const unsigned x = Expand(Half(here));
                const unsigned y = Half(here + 2u);
                frame_.CurrentX() = x;
                const unsigned expandedY = Expand(y);
                const unsigned z = Half(here + 4u);
                frame_.CurrentY() = expandedY;
                const unsigned expandedZ = Expand(z);
                const unsigned delta = frame_.RowDelta();
                const unsigned w = Half(delta + nextEnd);
                frame_.CurrentZ() = expandedZ;
                const unsigned expandedW = Expand(w);
                const unsigned nx = Half(nextEnd - 6u);
                frame_.CurrentW() = expandedW;
                const unsigned expandedNextX = Expand(nx);
                const unsigned ny = Half(nextEnd - 4u);
                frame_.NextX() = expandedNextX;
                const unsigned out = output_ + name * 48u + 16u;
                BlendFirst(frame_, nextEnd, out, ny);
                BlendRemaining(&frame_.CurrentY(), &frame_.NextY(),
                               &frame_.Blend(), out + 4u);
                BlendRemaining(&frame_.CurrentZ(), &frame_.NextZ(),
                               &frame_.Blend(), out + 8u);
                BlendRemaining(&frame_.CurrentW(), &frame_.NextW(),
                               &frame_.Blend(), out + 12u);
            }
            index = frame_.ChannelIndex();
            count = frame_.AnimatedCount();
            ++index;
            here += 8u;
            nextEnd += 8u;
            frame_.ChannelIndex() = index;
        } while (Signed(index) < Signed(count));
        track_ = frame_.TrackBackup();
    }

    void CopyAnimated(unsigned current, unsigned count) {
        unsigned index = 0;
        frame_.ChannelIndex() = 0;
        if (Signed(count) <= 0) return;
        do {
            const unsigned name = Byte(frame_.AnimatedNames() + index);
            if (Selected(mask_, name)) {
                const unsigned out = output_ + name * 48u + 16u;
                for (unsigned component = 0; component != 4; ++component)
                    Store(out + component * 4u,
                          Expand(Half(current + component * 2u)));
            }
            index = frame_.ChannelIndex();
            count = frame_.AnimatedCount();
            ++index;
            current += 8u;
            frame_.ChannelIndex() = index;
        } while (Signed(index) < Signed(count));
    }

    void CopyConstants() {
        unsigned count = TrackView{track_}.Constant();
        frame_.ConstantCount() = count;
        if (Signed(count) <= 0) return;
        const unsigned animated = TrackView{track_}.Animated();
        const unsigned frames = TrackView{track_}.Frames();
        const unsigned names = TrackView{track_}.Names() + animated;
        unsigned source = TrackView{track_}.Row(frames * animated);
        unsigned index = 0;
        frame_.ChannelIndex() = 0;
        do {
            const unsigned name = Byte(names + index);
            const unsigned mask = frame_.Mask();
            if (Selected(mask, name)) {
                const unsigned out = output_ + name * 48u + 16u;
                // Native advances this cursor only for selected constants.
                for (unsigned component = 0; component != 4; ++component) {
                    const unsigned word = Half(source);
                    source += 2u;
                    Store(out + component * 4u, Expand(word));
                }
            }
            index = frame_.ChannelIndex();
            count = frame_.ConstantCount();
            ++index;
            frame_.ChannelIndex() = index;
        } while (Signed(index) < Signed(count));
    }

    RotationFrame frame_;
    unsigned channel_;
    unsigned mask_;
    unsigned track_;
    unsigned output_;
};

unsigned PackedRotationTrack::Run(volatile unsigned* frame, unsigned channel,
                                   unsigned heldMask) {
    return Walk({frame}, channel, heldMask).Run();
}
}  // namespace nfs::anim
