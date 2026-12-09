#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

#include "core/original.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void ElementOrigin_514fd0(void* element, float* across, float* down);
void ElementExtent_515520(void* element, float* across, float* down);
void SetPair38_5155e0(void* element, unsigned across, unsigned down);
void PlaceElementOrigin_524cc0(void* element, float across, float down);

namespace {
long double Unit() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
}

float Narrow(long double value) {
    volatile float result = static_cast<float>(value);
    return result;
}

// These stores leave the unrounded x87 value available for the next operation.
void StoreAndKeep(volatile float& destination, long double value) {
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}

unsigned Bits(float value) {
    return __builtin_bit_cast(unsigned, value);
}

long double FloatHome(const volatile unsigned* home) {
    return __builtin_bit_cast(float, *home);
}

float* OutputHome(volatile unsigned* home) {
    return reinterpret_cast<float*>(const_cast<unsigned*>(home));
}

void Place(void* node, unsigned across, unsigned down) {
    using SetOrigin = void(void*, unsigned, unsigned);
    ::nfs::CodeAt<SetOrigin>(0x00524cc0u)(node, across, down);
}

// Physical raw replies from the existing cdecl providers, not semantic statuses.
// The tail bridges preserve the caller's three stack words and alignment.
unsigned __attribute__((naked, noipa)) SetPairWithReply(void*, unsigned, unsigned) {
    asm volatile("jmp %P[body]" : : [body] "i"(&SetPair38_5155e0));
}

unsigned __attribute__((naked, noipa)) PlaceWithReply(void*, unsigned, unsigned) {
    asm volatile("jmp %P[body]" : : [body] "i"(&PlaceElementOrigin_524cc0));
}

unsigned __attribute__((noipa)) ClampCountWithReply(
    unsigned reply, long double elapsed, long double remainingExtent,
    long double* remainingCount) {
    const volatile float& unit =
        *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    // Native575347/5753E7 snapshots status with three live x87 values.
    // t/u establish extent/elapsed; the temporary count and unit make the
    // exact FCOMP/FNSTSW depth. No numeric TOP or condition byte is invented.
    // The emitted gate must verify no deeper compiler-live x87 values here.
    asm volatile(
        "fldt %[count]\n\t"
        "flds %[unit]\n\t"
        "fcomp %%st(1)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[unit]\n\t"
        "1: fstpt %[count]"
        : "+&a"(reply), [count] "+m"(*remainingCount)
        : "t"(remainingExtent), "u"(elapsed), [unit] "m"(unit)
        : "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)",
          "cc", "memory");
    return reply;
}
}  // namespace

void FEScrollBar::ResizeHandle(int visibleCount, int totalCount, int position) {
    ResizeHandleWithReply(visibleCount, totalCount, position);
}

unsigned FEScrollBar::ResizeHandleWithReply(int visibleCount, int totalCount, int position) {
    return ResizeHandleBorrowed(reinterpret_cast<volatile unsigned*>(&visibleCount),
                         reinterpret_cast<volatile unsigned*>(&totalCount),
                         reinterpret_cast<volatile unsigned*>(&position));
}

unsigned NFS_THISCALL FEScrollBar::ResizeHandleStorage(
    FEScrollBar* bar, int visibleCount, int totalCount, int position) {
    return bar->ResizeHandleBorrowed(reinterpret_cast<volatile unsigned*>(&visibleCount),
                             reinterpret_cast<volatile unsigned*>(&totalCount),
                             reinterpret_cast<volatile unsigned*>(&position));
}

unsigned FEScrollBar::ResizeHandleBorrowed(
    volatile unsigned* visibleCell, volatile unsigned* totalCell,
    volatile unsigned* positionCell) {
    volatile FEScrollBar* const fields = this;
    const float visible = Narrow(static_cast<long double>(__builtin_bit_cast(int, *visibleCell)));
    const unsigned char selectedAxis = fields->axis;
    const long double total = __builtin_bit_cast(int, *totalCell);
    void* const measuredHandle = fields->handle;
    *visibleCell = Bits(Narrow(total));
    const long double ratio = static_cast<long double>(visible) / FloatHome(visibleCell);
    if (selectedAxis != 0) {
        *totalCell = Bits(Narrow(ratio * fields->extentY));
        float across;
        float down;
        ElementExtent_515520(measuredHandle, &across, &down);
        const unsigned scaledWord = *totalCell;
        unsigned reply = SetPairWithReply(measuredHandle, Bits(across), scaledWord);

        const long double elapsed = static_cast<long double>(__builtin_bit_cast(int, *positionCell)) - Unit();
        const long double remainingExtent =
            static_cast<long double>(fields->extentY) - FloatHome(totalCell);
        long double remainingCount = FloatHome(visibleCell) - visible;
        reply = ClampCountWithReply(reply, elapsed, remainingExtent, &remainingCount);
        const long double increment = remainingExtent / remainingCount;
        const unsigned char held = fields->dragging;
        StoreAndKeep(fields->step, increment);
        const long double placed = elapsed * increment + fields->originY;
        StoreAndKeep(fields->handlePositionY, placed);
        if (held != 0) {
            return (reply & 0xffffff00u) | held;
        }
        void* const movedHandle = fields->handle;
        *visibleCell = Bits(Narrow(placed));
        ElementOrigin_514fd0(movedHandle, OutputHome(totalCell), OutputHome(positionCell));
        const unsigned downWord = *visibleCell;
        const unsigned acrossWord = *totalCell;
        return PlaceWithReply(movedHandle, acrossWord, downWord);
    } else {
        *totalCell = Bits(Narrow(ratio * fields->extentX));
        float across;
        float down;
        ElementExtent_515520(measuredHandle, &across, &down);
        const unsigned downWord = Bits(down);
        const unsigned scaledWord = *totalCell;
        unsigned reply = SetPairWithReply(measuredHandle, scaledWord, downWord);

        const long double elapsed = static_cast<long double>(__builtin_bit_cast(int, *positionCell)) - Unit();
        const long double remainingExtent =
            static_cast<long double>(fields->extentX) - FloatHome(totalCell);
        long double remainingCount = FloatHome(visibleCell) - visible;
        reply = ClampCountWithReply(reply, elapsed, remainingExtent, &remainingCount);
        const long double increment = remainingExtent / remainingCount;
        const unsigned char held = fields->dragging;
        StoreAndKeep(fields->step, increment);
        const long double placed = elapsed * increment + fields->originX;
        StoreAndKeep(fields->handlePositionX, placed);
        if (held != 0) {
            return (reply & 0xffffff00u) | held;
        }
        void* const movedHandle = fields->handle;
        *totalCell = Bits(Narrow(placed));
        ElementOrigin_514fd0(movedHandle, OutputHome(positionCell), OutputHome(visibleCell));
        const unsigned originDownWord = *visibleCell;
        const unsigned acrossWord = *totalCell;
        return PlaceWithReply(movedHandle, acrossWord, originDownWord);
    }
}

void FEScrollBar::SetPosition(int first, int last, int position) {
    SetPositionBorrowed(reinterpret_cast<volatile unsigned*>(&first),
                        reinterpret_cast<volatile unsigned*>(&last),
                        reinterpret_cast<volatile unsigned*>(&position));
}

void NFS_THISCALL FEScrollBar::SetPositionStorage(
    FEScrollBar* bar, int first, int last, int position) {
    bar->SetPositionBorrowed(reinterpret_cast<volatile unsigned*>(&first),
                            reinterpret_cast<volatile unsigned*>(&last),
                            reinterpret_cast<volatile unsigned*>(&position));
}

void FEScrollBar::SetPositionBorrowed(
    volatile unsigned* firstCell, volatile unsigned* lastCell,
    volatile unsigned* positionCell) {
    volatile FEScrollBar* const fields = this;
    const long double incomingPosition = __builtin_bit_cast(int, *positionCell);
    const unsigned char selectedAxis = fields->axis;
    const long double elapsed = incomingPosition - Unit();
    if (selectedAxis != 0) {
        const long double travel = static_cast<long double>(fields->extentY) -
                                   fields->handleExtentY;
        const long double last = __builtin_bit_cast(int, *lastCell);
        long double count = last - static_cast<long double>(__builtin_bit_cast(int, *firstCell));
        if (Unit() > count) {
            count = Unit();
        }
        const long double increment = travel / count;
        const unsigned char held = fields->dragging;
        StoreAndKeep(fields->step, increment);
        const long double placed = elapsed * increment + fields->originY;
        StoreAndKeep(fields->handlePositionY, placed);
        if (held != 0) {
            return;
        }
        void* const movedHandle = fields->handle;
        *positionCell = Bits(Narrow(placed));
        ElementOrigin_514fd0(movedHandle, OutputHome(lastCell), OutputHome(firstCell));
        const unsigned downWord = *positionCell;
        const unsigned acrossWord = *lastCell;
        Place(movedHandle, acrossWord, downWord);
    } else {
        const long double travel = static_cast<long double>(fields->extentX) -
                                   fields->handleExtentX;
        const long double last = __builtin_bit_cast(int, *lastCell);
        long double count = last - static_cast<long double>(__builtin_bit_cast(int, *firstCell));
        if (Unit() > count) {
            count = Unit();
        }
        const long double increment = travel / count;
        const unsigned char held = fields->dragging;
        StoreAndKeep(fields->step, increment);
        const long double uncentered = elapsed * increment + fields->originX;
        const long double handleExtent = fields->handleExtentX;
        const long double half =
            *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
        const long double placed = uncentered - handleExtent * half;
        StoreAndKeep(fields->handlePositionX, placed);
        if (held != 0) {
            return;
        }
        void* const movedHandle = fields->handle;
        *lastCell = Bits(Narrow(placed));
        ElementOrigin_514fd0(movedHandle, OutputHome(firstCell), OutputHome(positionCell));
        const unsigned downWord = *positionCell;
        const unsigned acrossWord = *lastCell;
        Place(movedHandle, acrossWord, downWord);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005752D0, nfs::frontend::FEScrollBar::ResizeHandleStorage);
NFS_DIAGNOSTIC_CODE(0x005752D0, nfs::frontend::FEScrollBar::ResizeHandleStorage);
NFS_BIND_CODE(0x00575450, nfs::frontend::FEScrollBar::SetPositionStorage);
NFS_DIAGNOSTIC_CODE(0x00575450, nfs::frontend::FEScrollBar::SetPositionStorage);
