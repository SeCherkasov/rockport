#include "game/anim/channels/keyframe_cursor.h"

namespace nfs::anim {
namespace {
unsigned Word(unsigned address) {
    return *reinterpret_cast<const volatile unsigned*>(address);
}
unsigned Half(unsigned address) {
    return *reinterpret_cast<const volatile unsigned short*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }

// The PUSH ECX reserve is later overwritten with the first WORD widened to
// DWORD, then returned physically by POP ECX. It is not a private mirror.
struct CursorFrame {
    volatile unsigned* words;
    volatile unsigned& FirstKey() const { return words[0x08 / 4]; }
    const volatile float& Time() const {
        return *reinterpret_cast<const volatile float*>(&words[0x10 / 4]);
    }
};
struct ChannelView {
    unsigned address;
    unsigned Descriptor() const { return Word(address + 0x0cu); }
    int CachedIndex() const { return Signed(Word(address + 0x10u)); }
};
struct TimeTableView {
    unsigned address;
    unsigned Key(unsigned index) const { return Half(address + index * 2u); }
};
bool BeforeFirst(CursorFrame frame) {
    unsigned short status;
    // FCOMP's ordered-greater mask is exactly native AH&41==0. Unordered
    // proceeds to traversal. FILD/FCOMP use the actual native m32 cells.
    asm volatile("fildl %[first]; fcomps %[time]; fnstsw %%ax"
        : "=a"(status)
        : [first] "m"(frame.FirstKey()), [time] "m"(frame.Time())
        : "st", "memory");
    return (status & 0x4100u) == 0;
}
}  // namespace

class KeyframeCursor::Walk {
public:
    Walk(CursorFrame frame, ChannelView channel, int wanted)
        : frame_(frame), channel_(channel), wanted_(wanted) {}

    unsigned long long Run() {
        // Descriptor/table/count/first are held in the original order. Only
        // the cached index is read after publishing/comparing first key.
        const unsigned descriptor = channel_.Descriptor();
        const TimeTableView times{Word(descriptor + 0x08u)};
        const unsigned count = Half(descriptor + 0x0cu);
        const unsigned first = times.Key(0);
        frame_.FirstKey() = first;
        if (BeforeFirst(frame_)) return 1ull << 32;

        const int cached = channel_.CachedIndex();
        unsigned index = cached >= 1 ? static_cast<unsigned>(cached) - 1u : 0u;
        if (static_cast<int>(times.Key(index)) > wanted_) {
            index = Backward(times, index);
        } else {
            index = Forward(times, count, index);
        }
        // The raw entry performs the native INC only after its actual
        // saved EDI has been popped. Unsigned transport retains every bit.
        return static_cast<unsigned long long>(index);
    }
private:
    unsigned Forward(TimeTableView times, unsigned count, unsigned index) const {
        const unsigned last = count - 2u;
        if (Signed(index) >= Signed(last)) return index;
        unsigned address = times.address + index * 2u + 2u;
        do {
            if (static_cast<int>(Half(address)) > wanted_) break;
            ++index;
            address += 2u;
        } while (Signed(index) < Signed(last));
        return index;
    }
    unsigned Backward(TimeTableView times, unsigned index) const {
        if (Signed(index) <= 0) return index;
        do {
            // This deliberately rereads the initial key, as native48FEA0
            // does after the direction decision at48FE67.
            if (static_cast<int>(times.Key(index)) <= wanted_) break;
            --index;
        } while (Signed(index) > 0);
        return index;
    }
    CursorFrame frame_;
    ChannelView channel_;
    int wanted_;
};

unsigned long long KeyframeCursor::Run(volatile unsigned* frame,
                                       unsigned channel, int wanted) {
    return Walk(CursorFrame{frame}, ChannelView{channel}, wanted).Run();
}
}  // namespace nfs::anim
