#pragma once
#include "core/original.h"

namespace nfs::net {

// Calendar fields use the original nine-int layout. Split writes sec/min/hour,
// year/yday/month, then isdst/day; weekday is deliberately untouched.
class EpochCalendar {
public:
    // EAX carries seconds; EDX/ECX are unused, fields is caller-cleaned stack.
    static int* NFS_REGPARM3 SplitParameterTime(unsigned seconds, int, int, int* fields);
    static unsigned FindParameterTime(const int* wanted);
    static int* NFS_REGPARM3 SplitHttpTime(unsigned seconds, int, int, int* fields);
    static unsigned FindHttpTime(const int* wanted);
};

}  // namespace nfs::net
