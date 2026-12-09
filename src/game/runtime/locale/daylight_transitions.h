#pragma once

namespace nfs::runtime {
struct TimeFields;
struct DaylightTransitionArguments;

// Shared year/day/millisecond boundaries used by the runtime's daylight test.
// The timezone installer owns the rule selection and its existing locking.
class DaylightTransitionRules final {
public:
    static int Contains(const TimeFields* time);
    static void PublishTransition(int start, int relative, int year, int month,
        int week, int weekday, int day, int hour, int minute, int second,
        int millisecond);
private:
    static int ContainsIncoming(volatile int& elapsed, const TimeFields* volatile& time);
    static void PublishIncoming(const volatile DaylightTransitionArguments& input);
};
} // namespace nfs::runtime
