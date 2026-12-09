#include "game/runtime/locale/calendar_breakdown.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// SecondsSin, EA library unit 14.

namespace nfs::sweep53 {
// 0x007f4213. Seconds since the start of 2000 out of a time_t. The original
// takes the address of its own argument slot and hands it to localtime
// (0x0085dba0); the fields it then reads are tm at its usual offsets --
// tm_sec 0, tm_min 4, tm_hour 8, tm_mon 0x10, tm_year 0x14, tm_yday 0x1c.
// The leap-day count is (year-100+3)/4 when the year is not itself a multiple
// of four, and (year-100)/4, minus one while the month is still January or
// February, when it is.
int SecondsSince2000_7f4213(int stamp) {
    if (stamp < 0) {
        return 0;
    }
    const auto* tm = ::nfs::runtime::CalendarBreakdown::Local(&stamp);

    unsigned year = static_cast<unsigned>(tm->year) - 100u;  // tm_year - 100
    const unsigned hour = static_cast<unsigned>(tm->hour);   // tm_hour

    unsigned value = (year * 0x16du + static_cast<unsigned>(tm->yearDay));  // + yday
    value = hour + value * 3u * 8u;                                   // * 24
    value = value * 0x3cu + static_cast<unsigned>(tm->minute);             // + min
    value = value * 0x3cu + static_cast<unsigned>(tm->second);             // + sec

    unsigned leaps;
    if ((year & 3u) != 0) {
        leaps = (year >> 2) + 1u;
    } else {
        year >>= 2;
        if (tm->month <= 1) {  // tm_mon still January or February
            --year;
        }
        leaps = year + 1u;
    }
    return static_cast<int>(leaps * 0x15180u + value);
}

}  // namespace nfs::sweep53

NFS_BIND_CODE(0x007f4213, nfs::sweep53::SecondsSince2000_7f4213);
NFS_DIAGNOSTIC_CODE(0x007f4213, nfs::sweep53::SecondsSince2000_7f4213);
