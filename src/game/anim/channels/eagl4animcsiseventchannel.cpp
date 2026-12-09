#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/channels/eagl4anim_csiseventchannel.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep21 {
}  // namespace nfs::sweep21



// EAGL4Anim_CsisEventChannel_Eval, zEagl4Anim.obj.

namespace nfs::anim {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

namespace {

// ------------------------------------------------------- the event list
//
// The list 0x0048F990 walks: a count at +0x04 and, from +0x14 on, one record
// of eight bytes per event -- two words the handler reads and the time the
// event happens at, as a float, at +0x04 of the record. The list is in time
// order and the caller keeps its place in it.
using FireFn = void NFS_THISCALL(void* self, float mark, unsigned first,
                                 unsigned second, const void* record);

inline float EventTime(const void* self, int index) {
    return At<float>(self, 0x18u + static_cast<unsigned>(index) * 8u);
}

inline const void* EventAt(const void* self, int index) {
    return static_cast<const unsigned char*>(self) + 0x14u +
           static_cast<unsigned>(index) * 8u;
}

}  // namespace

// 0x0048F990. The events of one list between where the caller last stood and
// where it stands now, fired in order, with the place kept for next time.
//
// `where` is the time the cursor is being moved to and `mark` is the time the
// handler is told about; `played` is where the caller last left off and is
// written back with `mark` on every path out. `cursor` is the caller's index
// into the list and is rewritten four times over -- the whole body is a
// sequence of moves of that one number.
//
//   1. If `where` is before `played` the cursor is walked back to the first
//      record at or before `where`. Only then, because a cursor that is
//      already behind cannot be walked forward past what it has not fired.
//   2. It is walked forward over every record at or before `where`.
//   3. Then the two times are compared, and this is where the two uses of the
//      body part company:
//        * `where` equal to `mark` -- the ordinary step -- walks the cursor
//          back over every record at or after `mark`, having first pulled a
//          cursor that ran off the end back to the last record;
//        * `mark` before `where` -- the list has wrapped -- fires every record
//          from the cursor to the end and starts again at nought;
//        * `mark` after `where` does neither.
//   4. And from wherever the cursor now stands, every record at or before
//      `mark` is fired, one call apiece.
//
// The cursor left at the end is where the firing stopped, or the last record
// when it ran off the end. Note that step 4 can leave the cursor at `count`
// and the answer is then `count - 1`: the list stays pointing at its last
// record rather than past it, so the next call's step 1 has something to
// compare against.
//
// Every comparison is written as the negation the original tests rather than
// as the reading of it, because the original branches off `fnstsw` and its
// tests say what happens when the two are NOT comparable as much as when they
// are. `!(a <= b)` and `a > b` differ on a NaN, and it is the first of the two
// that the original computes.
//
// The handler at 0x0048F830 is reached by address for the reason written out
// in core/original.h: the original reached the address, and a plugin that has
// taken it over is the one that has to answer.
void NFS_THISCALL EAGL4Anim_CsisEventChannel_Eval(void* self, float where, float mark,
                                        int* cursor, float* played,
                                        unsigned first, unsigned second) {
    auto* const csisEventChannel = static_cast<::nfs::anim::EAGL4Anim_CsisEventChannel*>(self);
    const int count = csisEventChannel->field_4;

    if (where < *played) {
        int index = *cursor;
        while (index >= 0 && !(EventTime(self, index) <= where)) {
            --index;
        }
        *cursor = index + 1;
    }

    {
        int index = *cursor;
        while (index < count && !(EventTime(self, index) > where)) {
            ++index;
        }
        *cursor = index;
    }

    if (where == mark) {
        if (*cursor >= count) {
            *cursor = count - 1;
        }
        int index = *cursor;
        while (index >= 0 && !(mark > EventTime(self, index))) {
            --index;
        }
        *cursor = index + 1;
    } else if (mark < where) {
        const int index = *cursor;
        if (index < count) {
            for (int step = index; step < count; ++step) {
                ::nfs::CodeAt<FireFn>(0x0048f830u)(self, mark, first, second,
                                            EventAt(self, step));
            }
        }
        *cursor = 0;
    }

    int index = *cursor;
    while (index < count && mark >= EventTime(self, index)) {
        ::nfs::CodeAt<FireFn>(0x0048f830u)(self, mark, first, second,
                                    EventAt(self, index));
        ++index;
    }

    *cursor = index < count ? index : count - 1;
    *played = mark;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0048f990, nfs::anim::EAGL4Anim_CsisEventChannel_Eval);
NFS_DIAGNOSTIC_CODE(0x0048f990, nfs::anim::EAGL4Anim_CsisEventChannel_Eval);
