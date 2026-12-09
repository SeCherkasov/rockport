#pragma once
#include "game/runtime/locale/time_formatting.h"

namespace nfs::runtime {
struct CalendarSecondArguments;

// Publishes the thread's borrowed calendar record. A later split reuses it.
class CalendarBreakdown final {
public:
    static TimeFields* Local(const int* seconds);
    static TimeFields* Universal(const int* seconds);
private:
    static TimeFields* LocalIncoming(const volatile CalendarSecondArguments&);
    static TimeFields* UniversalIncoming(const volatile CalendarSecondArguments&);
    static void ApplyZoneCarry(volatile TimeFields& fields, int seconds);
};
} // namespace nfs::runtime
