#include "game/runtime/locale/calendar_composition.h"
#include "game/runtime/locale/calendar_month_tables.h"
#include "game/runtime/locale/calendar_breakdown.h"
#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include <bit>
#include <cstddef>
namespace nfs::runtime {
struct __attribute__((may_alias)) CalendarCompositionArguments {
    TimeFields* fields;
    int local;
};
static_assert(sizeof(CalendarCompositionArguments) == 8);
static_assert(offsetof(CalendarCompositionArguments, local) == 4);
namespace {
volatile TimeFields& Fields(const volatile CalendarCompositionArguments& input) {
    return *input.fields;
}
int Add(int a, int b) { return std::bit_cast<int>(unsigned(a) + unsigned(b)); }
int Multiply(int a, int b) { return std::bit_cast<int>(unsigned(a) * unsigned(b)); }
bool AddChecked(int a, int b, int& result) {
    result = Add(a, b);
    return !((a >= 0 && b >= 0 && result < 0) || (a < 0 && b < 0 && result >= 0));
}
bool MultiplyChecked(int value, int factor, int& result) {
    result = Multiply(value, factor);
    return value == 0 || result / value == factor;
}
}
bool CalendarComposition::NormalizeMonth(
    const volatile CalendarCompositionArguments& input, int& year) {
    if (Fields(input).month < 0 || Fields(input).month > 11) {
        year = Add(Fields(input).month / 12, year);
        const int remainder = Fields(input).month % 12;
        Fields(input).month = remainder;
        if (Fields(input).month < 0) {
            const int month = Fields(input).month;
            Fields(input).month = Add(month, 12);
            year = Add(year, -1);
        }
        if (year < 69 || year > 139) return false;
    }
    return true;
}
bool CalendarComposition::AccumulateSeconds(
    const volatile CalendarCompositionArguments& input, int year, int& seconds) {
    const unsigned month = static_cast<unsigned>(Fields(input).month);
    const volatile int* const monthEnds = CalendarMonthEnds(false);
    int precedingDays = CalendarMonthCell(monthEnds, month);
    if ((year & 3) == 0 && Fields(input).month > 1) precedingDays = Add(precedingDays, 1);
    int days = Add(Multiply(Add(year, -70), 365), (Add(year, -1) >> 2));
    days = Add(days, -17);
    days = Add(days, precedingDays);
    const int day = Fields(input).day;
    if (!AddChecked(days, day, seconds)) return false;
    int held;
    if (!MultiplyChecked(seconds, 24, held)) return false;
    const int hour = Fields(input).hour;
    if (!AddChecked(held, hour, seconds)) return false;
    if (!MultiplyChecked(seconds, 60, held)) return false;
    const int minute = Fields(input).minute;
    if (!AddChecked(held, minute, seconds)) return false;
    if (!MultiplyChecked(seconds, 60, held)) return false;
    const int second = Fields(input).second;
    return AddChecked(held, second, seconds);
}
void CalendarComposition::CopyRecord(TimeFields* output, const TimeFields* source) {
    // Native REP MOVSD copies forwards, including overlapping ranges.
    auto* const to = reinterpret_cast<volatile int*>(output);
    auto* const from = reinterpret_cast<const volatile int*>(source);
    for (unsigned word = 0; word != 9; ++word) {
        const int value = from[word];
        to[word] = value;
    }
}
__attribute__((noipa)) int CalendarComposition::ComposeIncoming(
    const volatile CalendarCompositionArguments& input) {
    int year = Fields(input).year;
    if (year < 69 || year > 139) return -1;
    if (!NormalizeMonth(input, year)) return -1;
    int seconds;
    if (!AccumulateSeconds(input, year, seconds)) return -1;
    TimeFields* normalized;
    if (input.local != 0) {
        TimeZoneState::Initialize();
        const int held = seconds;
        const int offset = ReadLocalTimeZoneStorage().offsetSeconds;
        seconds = Add(held, offset);
        normalized = CalendarBreakdown::Local(&seconds);
        if (normalized == nullptr) return -1;
        if (Fields(input).daylight > 0 ||
            (Fields(input).daylight < 0 && static_cast<volatile TimeFields*>(normalized)->daylight > 0)) {
            const int current = seconds;
            const int shift = ReadLocalTimeZoneStorage().daylightBiasSeconds;
            seconds = Add(current, shift);
            normalized = CalendarBreakdown::Local(&seconds);
            if (normalized == nullptr) return -1;
        }
    } else {
        normalized = CalendarBreakdown::Universal(&seconds);
        if (normalized == nullptr) return -1;
    }
    // The input pointer is borrowed again after all callback-visible work.
    CopyRecord(input.fields, normalized);
    return seconds;
}
int CalendarComposition::Local(TimeFields* fields) { return Compose(fields, 1); }
} // namespace nfs::runtime
