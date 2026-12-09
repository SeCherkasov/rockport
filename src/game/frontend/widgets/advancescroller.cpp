#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The scroller. Two axes, laid out the same way and eight bytes apart in every
// pair but the last two.
constexpr unsigned kFlagsAt = 0x5cu;
constexpr unsigned kCountXAt = 0x60u;
constexpr unsigned kCountYAt = 0x64u;
constexpr unsigned kSpanXAt = 0x68u;
constexpr unsigned kSpanYAt = 0x6cu;
constexpr unsigned kAtXAt = 0x70u;
constexpr unsigned kAtYAt = 0x74u;
constexpr unsigned kRowsXAt = 0x78u;
constexpr unsigned kRowsYAt = 0x7cu;
constexpr unsigned kIndexXAt = 0x88u;
constexpr unsigned kIndexYAt = 0x8cu;
constexpr unsigned kWantXAt = 0x94u;
constexpr unsigned kWantYAt = 0x98u;
constexpr unsigned kWayXAt = 0x9cu;
constexpr unsigned kWayYAt = 0xa0u;

// One row of either table is twelve bytes: a size at +0 and an origin at +4.
constexpr unsigned kRowSize = 0xcu;
constexpr unsigned kRowSizeAt = 0x0u;
constexpr unsigned kRowOriginAt = 0x4u;

constexpr unsigned kMoving = 0x02u;
constexpr unsigned kClamped = 0x04u;
constexpr unsigned kShortX = 0x08u;
constexpr unsigned kShortY = 0x10u;
constexpr unsigned kSettledX = 0x20u;
constexpr unsigned kSettledY = 0x40u;

// Everything the tail clears when the two ends have met: moving, and both
// settled bits. The original spells it as an and with 0xFFFFFF9D.
constexpr unsigned kKeepOnArrival = ~(kMoving | kSettledX | kSettledY);

constexpr float kOne = 1.0f;         // 0x0089096C
constexpr float kStandStill = 0.1f;  // 0x00890CD4

const float& RowSize(const unsigned char* rows, int row) {
    return *reinterpret_cast<const float*>(rows + row * kRowSize + kRowSizeAt);
}

const float& RowOrigin(const unsigned char* rows, int row) {
    return *reinterpret_cast<const float*>(rows + row * kRowSize + kRowOriginAt);
}

// One axis of the step. The two halves of the original are the same code over
// two sets of fields, and the only thing that differs between them is which
// bit says "the rows do not fill the view" -- 0x08 for the across axis, 0x10
// for the down one.
//
// `saved` is the copy of the flags the original keeps in its frame: the across
// half copies them on the way in, the down half copies them again when it
// starts. Both wrap paths write that copy back with 0x08 set -- 0x08, not the
// bit belonging to the axis, and in the down half that is the across axis's
// bit going in. It is the original's own doing and it is kept.
void StepAxis(void* self, unsigned saved, int step, unsigned kCount,
              unsigned kSpan, unsigned kAt, unsigned kRows, unsigned kIndex,
              unsigned kWant, unsigned shortBit) {
    int landing = At<int>(self, kIndex) + step;
    const int count = At<int>(self, kCount);
    unsigned char* rows = At<unsigned char*>(self, kRows);

    if ((saved & kClamped) != 0) {
        // The ends are walls: stop at the last row and at the first.
        if (landing >= count) {
            landing = count - 1;
        }
        if (landing < 0) {
            landing = 0;
        }
        rows = At<unsigned char*>(self, kRows);
        At<int>(self, kIndex) = landing;
        ::nfs::StoreWord(self, kWant, RowOrigin(rows, landing));
    } else if (landing < 0) {
        // Off the near end: the view keeps its place in the list by walking
        // forward from the row it landed on, wrapping, back to the row it
        // started on, and carrying the sizes of everything it passes.
        const int start = count + landing;
        const float first = RowOrigin(rows, start);
        ::nfs::StoreWord(self, kWant, first);
        ::nfs::StoreWord(self, kAt, first);

        const unsigned was = static_cast<unsigned>(At<int>(self, kIndex));
        unsigned walk = static_cast<unsigned>(start);
        do {
            const float carried = static_cast<float>(
                static_cast<long double>(RowSize(rows, static_cast<int>(walk))) +
                At<float>(self, kAt));
            walk = (walk + 1u) % static_cast<unsigned>(count);
            ::nfs::StoreWord(self, kAt, carried);
        } while (walk != was);

        At<unsigned>(self, kFlagsAt) = saved | kShortX;
        At<int>(self, kIndex) =
            static_cast<int>(static_cast<unsigned>(landing) %
                             static_cast<unsigned>(count));
    } else if (landing >= count) {
        // Off the far end: the same walk, forward from where it stood to
        // where it landed.
        ::nfs::StoreWord(self, kWant, At<float>(self, kAt));

        unsigned walk = static_cast<unsigned>(At<int>(self, kIndex));
        do {
            const unsigned row = walk % static_cast<unsigned>(count);
            ++walk;
            const float carried = static_cast<float>(
                static_cast<long double>(RowSize(rows, static_cast<int>(row))) +
                At<float>(self, kWant));
            ::nfs::StoreWord(self, kWant, carried);
        } while (walk != static_cast<unsigned>(landing));

        At<unsigned>(self, kFlagsAt) = saved | kShortX;
        At<int>(self, kIndex) =
            static_cast<int>(static_cast<unsigned>(landing) %
                             static_cast<unsigned>(count));
    } else {
        rows = At<unsigned char*>(self, kRows);
        At<int>(self, kIndex) = landing;
        ::nfs::StoreWord(self, kWant, RowOrigin(rows, landing));
    }

    // How much of the list is left below the row now at the top. The sum is
    // taken on the register stack from the row itself to the last one; the
    // comparison below is what decides whether the tail of the list is short
    // enough that it has to be pulled back up into the view.
    const int index = At<int>(self, kIndex);
    long double left = 0.0f;
    if (static_cast<unsigned>(index) < static_cast<unsigned>(count)) {
        const unsigned char* row = rows + index * kRowSize;
        int remaining = At<int>(self, kCount) - index;
        do {
            left += *reinterpret_cast<const float*>(row + kRowSizeAt);
            row += kRowSize;
            --remaining;
        } while (remaining != 0);
    }

    const unsigned flags = At<unsigned>(self, kFlagsAt);
    if ((flags & kClamped) != 0) {
        if (left < At<float>(self, kSpan)) {
            At<float>(self, kWant) = static_cast<float>(
                static_cast<long double>(At<float>(self, kWant)) -
                (static_cast<long double>(At<float>(self, kSpan)) - left));
        }
    } else {
        if (left < At<float>(self, kSpan)) {
            At<unsigned>(self, kFlagsAt) = flags | shortBit;
        }
    }
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x005B61B0 -- move the scroller by so many rows across and so many down, and
// leave behind the direction it now has to travel to get there.
//
// This in ecx, two arguments on the stack, `ret 8`. The only caller answers
// with `mov al,1` straight after the call, so nothing of ours is read out of
// eax and this is void.
//
// Each axis carries a settled bit. A settled axis takes no step at all, and
// the down axis's argument slot is written back with zero when its bit is set
// -- the original scribbles its own incoming argument, and the reload after
// the across half picks the zero back up. Both settled at once means there is
// nothing to do and the body leaves before touching anything, and so does a
// pair of steps that both come out zero: in that case the tail below is
// skipped as well, direction included.
//
// Whether the ends of the list are walls or a ring is one flag, 0x04, shared
// by both axes. Walls clamp the landing row; a ring walks the rows the view
// passed over and carries their sizes into the position, so that the ring
// looks continuous while the index itself comes back inside the list.
//
// After both axes the body works out how far it still has to travel, keeps
// that as a pair of components, and normalises it -- unless it is shorter than
// a tenth, in which case the journey is over: the position is snapped onto the
// target, the moving and settled bits are cleared, and either axis that now
// sits on row zero has its position cleared with it.
//
// Two things here are the original's and are written the way it wrote them.
// The wrap paths put back bit 0x08 on both axes, where the tail of the list
// test puts back 0x08 across and 0x10 down. And the remainder that brings the
// index back inside the list is an unsigned one, taken over a landing row that
// on the near-end path is negative: `div`, not `idiv`.
// ---------------------------------------------------------------------------

void NFS_THISCALL FEListBox_ScrollSelection(void* self, int stepX, int stepY) {
    const unsigned entry = At<unsigned>(self, kFlagsAt);
    if ((entry & (kSettledX | kSettledY)) == (kSettledX | kSettledY)) {
        return;
    }

    const int moveX = ((entry & kSettledX) != 0) ? 0 : stepX;
    int moveY;
    if ((entry & kSettledY) != 0) {
        stepY = 0;  // the original writes the zero back into its argument slot
        moveY = 0;
    } else {
        moveY = stepY;
    }

    if (moveX == 0 && moveY == 0) {
        return;
    }

    if (moveX != 0) {
        StepAxis(self, entry, moveX, kCountXAt, kSpanXAt, kAtXAt, kRowsXAt,
                 kIndexXAt, kWantXAt, kShortX);
        At<unsigned>(self, kFlagsAt) = At<unsigned>(self, kFlagsAt) | kSettledX;
        moveY = stepY;
    }

    if (moveY != 0) {
        const unsigned now = At<unsigned>(self, kFlagsAt);
        if ((now & kSettledY) == 0) {
            StepAxis(self, now, moveY, kCountYAt, kSpanYAt, kAtYAt, kRowsYAt,
                     kIndexYAt, kWantYAt, kShortY);
            At<unsigned>(self, kFlagsAt) =
                At<unsigned>(self, kFlagsAt) | kSettledY;
        }
    }

    At<unsigned>(self, kFlagsAt) = At<unsigned>(self, kFlagsAt) | kMoving;

    // Both components stay on the register stack at full width; only the two
    // copies that go into the object are narrowed, and the length is taken
    // from the wide ones.
    const long double awayX = static_cast<long double>(At<float>(self, kWantXAt)) -
                              At<float>(self, kAtXAt);
    const long double awayY = static_cast<long double>(At<float>(self, kWantYAt)) -
                              At<float>(self, kAtYAt);
    At<float>(self, kWayXAt) = static_cast<float>(awayX);
    At<float>(self, kWayYAt) = static_cast<float>(awayY);

    const long double distance = __builtin_sqrtl(awayY * awayY + awayX * awayX);
    if (distance < kStandStill) {
        // Arrived. Snap, and forget everything that says otherwise.
        ::nfs::StoreWord(self, kAtXAt, At<float>(self, kWantXAt));
        ::nfs::StoreWord(self, kAtYAt, At<float>(self, kWantYAt));

        const unsigned settled = At<unsigned>(self, kFlagsAt) & kKeepOnArrival;
        At<unsigned>(self, kFlagsAt) = settled;
        if (At<int>(self, kIndexXAt) == 0) {
            At<unsigned>(self, kFlagsAt) = settled & ~kShortX;
            ::nfs::StoreWord(self, kAtXAt, 0u);
        }
        if (At<int>(self, kIndexYAt) == 0) {
            At<unsigned>(self, kFlagsAt) = At<unsigned>(self, kFlagsAt) & ~kShortY;
            ::nfs::StoreWord(self, kAtYAt, 0u);
        }
        return;
    }

    const long double part = static_cast<long double>(kOne) / distance;
    At<float>(self, kWayXAt) = static_cast<float>(part * awayX);
    At<float>(self, kWayYAt) = static_cast<float>(awayY * part);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b61b0, nfs::frontend::FEListBox_ScrollSelection);
NFS_DIAGNOSTIC_CODE(0x005b61b0, nfs::frontend::FEListBox_ScrollSelection);
