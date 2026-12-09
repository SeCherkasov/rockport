#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/race/status/race_status.h"

// GRaceStatus_SortCheckPointRankings, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// 0x005DBD80. Sixteen fields of the racer table, each ranked on its own.
//
// The racers are the entries at +0x18 with a stride of 0x194 and a count at
// +0x1958. For each of the sixteen fields at +0x78 through +0xB4 the entries
// are put in order by that field, largest first, and each entry's place in
// that order -- one-based -- is written to the field sixty-four bytes further
// on, +0xB8 through +0xF4.
//
// The order is a selection sort written backwards: the last slot collects the
// smallest of what is left, then the range shrinks by one. MSVC unrolled the
// inner pass by four; the plain loop here is the same sequence of comparisons
// and swaps.
//
// Sixteen slots is what the original's frame holds, and a table longer than
// that would run past it there too.
void RaceStatus::SortCheckpointRankings() {
    unsigned char* slots[16];

    for (unsigned field = 0x78u; field < 0xb8u; field += 4u) {
        int count = racerCount;
        for (int i = 0; i < count; ++i) {
            slots[i] = reinterpret_cast<unsigned char*>(RacerAt(i));
        }

        for (int last = count - 1; last > 0; --last) {
            for (int i = 0; i < last; ++i) {
                unsigned char* const candidate = slots[i];
                unsigned char* const standing = slots[last];
                if (At<float>(candidate, field) < At<float>(standing, field)) {
                    slots[last] = candidate;
                    slots[i] = standing;
                }
            }
        }

        // The count is read again on every turn, exactly as the original does.
        count = racerCount;
        for (int i = 0; i < count; ++i) {
            At<int>(slots[i], field + 0x40) = i + 1;
            count = racerCount;
        }
    }
}

}  // namespace nfs::race

