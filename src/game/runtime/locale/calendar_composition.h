#pragma once
#include "game/runtime/locale/time_formatting.h"
namespace nfs::runtime {
struct CalendarCompositionArguments;
// Normalizes nine calendar words in place and returns a signed second count.
// Native overflow/invalid-year failures return -1 without a final record copy.
class CalendarComposition final {
public:
    static int Local(TimeFields* fields);
    static int Compose(TimeFields* fields, int local);
    // Calendar components use a full year and a one-based month. Unlike Local,
    // this entry preserves the direct date conversion without normalization.
    static int FromLocalDate(int year, int month, int day, int hour, int minute,
                             int second, int daylightFlag);
private:
    static int ComposeIncoming(const volatile CalendarCompositionArguments& input);
    static bool NormalizeMonth(const volatile CalendarCompositionArguments& input, int& year);
    static bool AccumulateSeconds(const volatile CalendarCompositionArguments& input,
                                  int year, int& seconds);
    static void CopyRecord(TimeFields* output, const TimeFields* source);
};
} // namespace nfs::runtime
