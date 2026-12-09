#include "game/runtime/locale/daylight_transitions.h"
#include "game/runtime/locale/calendar_month_tables.h"
#include "game/runtime/locale/time_formatting.h"
#include "game/runtime/locale/system_time_zone.h"
#include "game/runtime/locale/time_zone_data.h"
#include <bit>
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) DaylightTransitionArguments {
    int start, relative, year, month, week, weekday, day;
    int hour, minute, second, millisecond;
};
static_assert(sizeof(DaylightTransitionArguments) == 0x2c);
static_assert(offsetof(DaylightTransitionArguments, year) == 8);
static_assert(offsetof(DaylightTransitionArguments, hour) == 0x1c);
static_assert(offsetof(DaylightTransitionArguments, millisecond) == 0x28);
static_assert(offsetof(TimeFields, second) == 0);
static_assert(offsetof(TimeFields, minute) == 4);
static_assert(offsetof(TimeFields, hour) == 8);
static_assert(offsetof(TimeFields, yearDay) == 0x1c);

namespace {
int Signed(unsigned value) { return std::bit_cast<int>(value); }
int Add(int left, int right) { return Signed(static_cast<unsigned>(left) + static_cast<unsigned>(right)); }
int Subtract(int left, int right) { return Signed(static_cast<unsigned>(left) - static_cast<unsigned>(right)); }
int Multiply(int left, int right) { return Signed(static_cast<unsigned>(left) * static_cast<unsigned>(right)); }

volatile DaylightBoundary& Start() { return LocalTimeZoneStorage().start; }
volatile DaylightBoundary& End() { return LocalTimeZoneStorage().end; }
const volatile TimeFields& Fields(const TimeFields* volatile& input) {
    return *input;
}
bool IsLeapYear(const volatile DaylightTransitionArguments& input) {
    return (input.year % 4 == 0 && input.year % 100 != 0) ||
           Add(input.year, 1900) % 400 == 0;
}
int MonthBoundary(const volatile DaylightTransitionArguments& input, bool end) {
    const bool leap = IsLeapYear(input);
    const volatile int* const monthEnds = CalendarMonthEnds(leap);
    const unsigned month = static_cast<unsigned>(input.month);
    return end ? CalendarMonthCell(monthEnds, month)
               : BeforeCalendarMonth(leap, monthEnds, month);
}
int TransitionDay(const volatile DaylightTransitionArguments& input) {
    if (input.relative != 1) {
        const int beforeMonth = MonthBoundary(input, false);
        return Add(beforeMonth, input.day);
    }
    int day = Add(MonthBoundary(input, false), 1);
    const int yearDays = Multiply(Subtract(input.year, 70), 365);
    const int days = Add(yearDays, day);
    const int quarters = Subtract(input.year, 1) / 4;
    const int centuries = Subtract(input.year, 1) / 100;
    const int cycles = Add(input.year, 299) / 400;
    const int leapDays = Add(Subtract(quarters, centuries), cycles);
    const int firstWeekday = Subtract(Add(days, leapDays), 13) % 7;
    if (firstWeekday > input.weekday) {
        const int shift = Subtract(input.weekday, firstWeekday);
        day = Add(Add(Multiply(input.week, 7), day), shift);
    } else {
        const int shift = Subtract(input.weekday, firstWeekday);
        const int weeks = Multiply(Subtract(input.week, 1), 7);
        day = Add(Add(weeks, day), shift);
    }
    if (input.week == 5 && day > MonthBoundary(input, true))
        day = Subtract(day, 7);
    return day;
}
int Milliseconds(const volatile DaylightTransitionArguments& input) {
    const int hour = input.hour;
    const int minute = input.minute;
    const int minutes = Add(Multiply(hour, 60), minute);
    const int second = input.second;
    const int seconds = Add(Multiply(minutes, 60), second);
    const int millisecond = input.millisecond;
    return Add(Multiply(seconds, 1000), millisecond);
}
void PublishStored(int start, const volatile SystemTimeZoneDate& rule,
                   const TimeFields* volatile& time) {
    const bool relative = rule.year == 0;
    // Capture rule words in native order, before the final record-year read.
    const int millisecond = rule.millisecond;
    const int second = rule.second;
    const int minute = rule.minute;
    const int hour = rule.hour;
    if (relative) {
        const int weekday = rule.weekday;
        const int week = rule.day;
        const int month = rule.month;
        const int year = Fields(time).year;
        DaylightTransitionRules::PublishTransition(start, 1, year, month, week,
            weekday, 0, hour, minute, second, millisecond);
    } else {
        const int day = rule.day;
        const int month = rule.month;
        const int year = Fields(time).year;
        DaylightTransitionRules::PublishTransition(start, 0, year, month, 0,
            0, day, hour, minute, second, millisecond);
    }
}
} // namespace

__attribute__((noipa)) void DaylightTransitionRules::PublishIncoming(
    const volatile DaylightTransitionArguments& input) {
    const int day = TransitionDay(input);
    if (input.start == 1) {
        Start().yearDay = day;
        Start().millisecond = Milliseconds(input);
        Start().year = input.year;
        return;
    }
    End().yearDay = day;
    End().millisecond = Milliseconds(input);
    const int bias = ReadLocalTimeZoneStorage().daylightBiasSeconds;
    const int shifted = Add(Multiply(bias, 1000), End().millisecond);
    End().millisecond = shifted;
    if (shifted < 0) {
        End().millisecond = Add(End().millisecond, 86400000);
        End().yearDay = Subtract(End().yearDay, 1);
    } else if (End().millisecond >= 86400000) {
        End().millisecond = Subtract(End().millisecond, 86400000);
        End().yearDay = Add(End().yearDay, 1);
    }
    End().year = input.year;
}

__attribute__((noipa)) int DaylightTransitionRules::ContainsIncoming(
    volatile int& elapsed, const TimeFields* volatile& time) {
    if (ReadLocalTimeZoneStorage().observesDaylight == 0)
        return 0;
    if (Fields(time).year != Start().year || Fields(time).year != End().year) {
        const volatile auto& system = SystemTimeZoneStorage();
        if (system.hasRules != 0) {
            PublishStored(1, system.information.daylightDate, time);
            PublishStored(0, system.information.standardDate, time);
        } else {
            const int startYear = Fields(time).year;
            PublishTransition(1, 1, startYear, 4, 1, 0, 0, 2, 0, 0, 0);
            const int endYear = Fields(time).year;
            PublishTransition(0, 1, endYear, 10, 5, 0, 0, 2, 0, 0, 0);
        }
    }
    const int startDay = Start().yearDay;
    const int endDay = End().yearDay;
    if (startDay < endDay) {
        if (Fields(time).yearDay < Start().yearDay || Fields(time).yearDay > End().yearDay)
            return 0;
        if (Fields(time).yearDay > Start().yearDay && Fields(time).yearDay < End().yearDay)
            return 1;
    } else {
        if (Fields(time).yearDay < End().yearDay || Fields(time).yearDay > Start().yearDay)
            return 1;
        if (Fields(time).yearDay > End().yearDay && Fields(time).yearDay < Start().yearDay)
            return 0;
    }
    const int minute = Fields(time).minute;
    const int minuteSeconds = Multiply(minute, 60);
    const int second = Fields(time).second;
    const int seconds = Add(second, minuteSeconds);
    const int hour = Fields(time).hour;
    elapsed = Multiply(Add(seconds, Multiply(hour, 3600)), 1000);
    if (Fields(time).yearDay == Start().yearDay)
        return elapsed >= Start().millisecond ? 1 : 0;
    return elapsed < End().millisecond ? 1 : 0;
}
} // namespace nfs::runtime
