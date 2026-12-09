#include "game/runtime/locale/calendar_composition.h"
#include "game/runtime/locale/calendar_month_tables.h"
#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include "core/hook.h"
#include "core/opaque.h"

namespace nfs::runtime {
namespace {

// One direct local-date conversion. The calendar components are values, not a
// borrowed tm record to normalize or overwrite.
class LocalDateComposition {
public:
    LocalDateComposition(int year, int month, int day, int hour, int minute,
                         int second, int daylightFlag)
        : year(year), month(month), day(day), hour(hour), minute(minute),
          second(second), daylightFlag(daylightFlag) {}

    bool AcceptYear() {
        year -= 1900;
        return year >= 70 && year <= 138;
    }

    void CountDays() {
        dayOfYear = day + BeforeCalendarMonth(false, CalendarMonthEnds(false),
                                                static_cast<unsigned>(month));

        const bool leap =
            ((year % 4) == 0 && (year % 100) != 0) || (((year + 1900) %
                             static_cast<int>(::nfs::Opaque(400u))) == 0);
        if (leap && month > 2) {
            ++dayOfYear;
        }
    }

    void ComposeSeconds() {
        const int elapsed = (year - 70) * 365 + (year - 1) / 4 - (year - 1) / 100 +
                            (year + 299) / 400 + dayOfYear - 17;
        seconds = ((elapsed * 24 + hour) * 60 + minute) * 60 + second;
    }

    int ApplyTimeZone() {
        TimeZoneState::Initialize();
        seconds += LocalTimeZoneStorage().offsetSeconds;

        // The accepted daylight query reads these six words only. Keep day,
        // weekday and daylight uninitialized, as in the original partial tm.
        TimeFields broken;
        broken.yearDay = dayOfYear;
        broken.year = year;
        broken.month = month - 1;
        broken.hour = hour;
        broken.minute = minute;
        broken.second = second;

        if (daylightFlag == 1) {
            seconds += LocalTimeZoneStorage().daylightBiasSeconds;
        } else if (daylightFlag == -1 && LocalTimeZoneStorage().observesDaylight != 0 &&
                   TimeZoneState::IsDaylight(&broken) != 0) {
            seconds += LocalTimeZoneStorage().daylightBiasSeconds;
        }
        return seconds;
    }

private:
    int year;
    const int month;
    const int day;
    const int hour;
    const int minute;
    const int second;
    const int daylightFlag;
    int dayOfYear;
    int seconds;
};

}  // namespace

int CalendarComposition::FromLocalDate(int year, int month, int day, int hour,
                                       int minute, int second, int daylightFlag) {
    LocalDateComposition date(year, month, day, hour, minute, second, daylightFlag);
    if (!date.AcceptYear()) return -1;
    date.CountDays();
    date.ComposeSeconds();
    return date.ApplyTimeZone();
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x008600d0, nfs::runtime::CalendarComposition::FromLocalDate);
NFS_DIAGNOSTIC_CODE(0x008600d0, nfs::runtime::CalendarComposition::FromLocalDate);
