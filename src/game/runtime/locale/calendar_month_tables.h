#pragma once

#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {

inline constexpr unsigned kCalendarMonthCellCount = 13;

// Entry zero is -1; entries 1 through 12 are the last zero-based day
// of the corresponding month. Each table includes its own December entry.
struct CalendarMonthTable {
    int ends[kCalendarMonthCellCount];
};

static_assert(sizeof(CalendarMonthTable) == 0x34);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CalendarMonthTable leapCalendarMonths __asm__("leapCalendarMonths");
extern CalendarMonthTable commonCalendarMonths __asm__("commonCalendarMonths");
#endif

inline const int* CalendarMonthEnds(bool leap) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return leap ? leapCalendarMonths.ends : commonCalendarMonths.ends;
#else
    return reinterpret_cast<const int*>(leap ? NFS_AT(data_00907394) : NFS_AT(data_009073C8));
#endif
}

// The daylight entry does not validate its month. Keep the native 32-bit
// scaled address for out-of-range values, including its unsigned wrap.
template<class Day>
inline Day& CalendarMonthCell(Day* ends, unsigned month) {
    if (month < kCalendarMonthCellCount) return ends[month];
    return *reinterpret_cast<Day*>(reinterpret_cast<unsigned>(ends) + month * 4u);
}

template<class Day>
inline Day& BeforeCalendarMonth(bool leap, Day* ends, unsigned month) {
    // Month zero reads the native predecessor word. Name it explicitly
    // instead of assuming that an unrelated object is adjacent.
    if (month * 4u == 0u) {
        if (leap) return *reinterpret_cast<Day*>(NFS_AT(data_00907390));
        return CalendarMonthEnds(true)[kCalendarMonthCellCount - 1];
    }
    return CalendarMonthCell(ends, month - 1u);
}

}  // namespace nfs::runtime
