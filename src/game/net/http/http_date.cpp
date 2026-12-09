#include "game/net/calendar/epoch_calendar.h"
#include "game/net/http/http_date.h"
#include "game/runtime/locale/english_calendar_names.h"

namespace nfs::net {

namespace {

enum class CalendarField { Second, Minute, Hour, Day, Month, Year, Weekday };

struct CalendarParts {
    int values[9] = {-1, -1, -1, -1, -1, -1, -1, -1, -1};
    int& operator[](CalendarField field) {
        return values[static_cast<unsigned>(field)];
    }
};
static_assert(sizeof(int) == 4 && sizeof(CalendarParts) == 0x24);

namespace names = ::nfs::runtime::english_calendar_names;

constexpr const char* kWeekdayNames[] = {
    names::kWeekdays[0], names::kWeekdays[1], names::kWeekdays[2],
    names::kWeekdays[3], names::kWeekdays[4], names::kWeekdays[5],
    names::kWeekdays[6], nullptr,
};
constexpr const char* kMonthNames[] = {
    names::kMonths[0], names::kMonths[1], names::kMonths[2],
    names::kMonths[3], names::kMonths[4], names::kMonths[5],
    names::kMonths[6], names::kMonths[7], names::kMonths[8],
    names::kMonths[9], names::kMonths[10], names::kMonths[11], nullptr,
};
static_assert(sizeof(kWeekdayNames) == 0x20 && sizeof(kMonthNames) == 0x34);

const char* const* WeekdayNames() {
    return kWeekdayNames;
}

const char* const* MonthNames() {
    return kMonthNames;
}

class DateParser {
public:
    explicit DateParser(const char* text) : cursor(text) {}

    unsigned Parse() {
        ReadWeekday();
        ReadCalendarDate();
        ReadYearAndClock();
        return Finish();
    }

private:
    // Native comparisons use signed BYTEs, independently of host plain char.
    int Byte(unsigned ahead = 0) const {
        return static_cast<signed char>(cursor[ahead]);
    }
    static bool IsDigit(int c) { return c >= '0' && c <= '9'; }

    int ReadDecimal() {
        unsigned value = 0;
        int c = Byte();
        while (IsDigit(c)) {
            value = value * 10u + (static_cast<unsigned>(c) & 0xfu);
            ++cursor;
            c = Byte();
        }
        // Native LEA/ADD decimal accumulation wraps at 32 bits. Its later
        // tests interpret the resulting word as signed, without C++ overflow.
        int result;
        __builtin_memcpy(&result, &value, sizeof(result));
        return result;
    }

    int FindName(const char* const* names) const {
        const int first = Byte();
        unsigned index = 0;
        const char* name = names[0];
        while (name != nullptr) {
            if (first == static_cast<signed char>(name[0]) &&
                Byte(1) == static_cast<signed char>(name[1]) &&
                Byte(2) == static_cast<signed char>(name[2])) {
                return static_cast<int>(index);
            }
            name = names[++index];
        }
        return -1;
    }

    void SkipToDigit() {
        int c = Byte();
        while (c != 0 && !IsDigit(c)) {
            ++cursor;
            c = Byte();
        }
    }

    void ReadWeekday() {
        int c = Byte();
        while (c != 0 && c <= ' ') {
            ++cursor;
            c = Byte();
        }
        const int weekday = FindName(WeekdayNames());
        if (weekday < 0) return;
        fields[CalendarField::Weekday] = weekday;
        c = Byte();
        if (c != ',' && c != ' ' && c != 0) {
            for (;;) {
                c = Byte(1);
                ++cursor;
                if (c == ',') {
                    ++cursor;
                    break;
                }
                if (c == ' ' || c == 0) break;
            }
        }
        while (Byte() == ',' || Byte() == ' ') ++cursor;
    }

    void ReadCalendarDate() {
        if (!IsDigit(Byte())) {
            const int month = FindName(MonthNames());
            if (month >= 0) {
                fields[CalendarField::Month] = month;
                SkipToDigit();
                const int day = ReadDecimal();
                if (day > 0) fields[CalendarField::Day] = day;
            }
        }

        // Day-first spelling is selected only by the original signed-byte
        // lookahead. Its search for '@' intentionally has no NUL escape.
        int c = Byte();
        if (fields[CalendarField::Month] < 0 && IsDigit(c) &&
            !(Byte(1) <= '@' && Byte(2) <= '@' && Byte(3) <= '@')) {
            fields[CalendarField::Day] = ReadDecimal();
            while (Byte() < '@') ++cursor;
            const int month = FindName(MonthNames());
            if (month >= 0) {
                fields[CalendarField::Month] = month;
                c = Byte();
                while (c != 0 && c != ' ') {
                    ++cursor;
                    c = Byte();
                }
            }
        }

        if (fields[CalendarField::Month] < 0 && IsDigit(Byte())) {
            fields[CalendarField::Month] = ReadDecimal();
            if (Byte() != 0) ++cursor;
            fields[CalendarField::Day] = ReadDecimal();
            if (Byte() != 0) ++cursor;
        }
        SkipToDigit();
    }

    void ReadClockPart(CalendarField field, bool skipColon) {
        int value = Byte() & 0xf;
        ++cursor;
        if (IsDigit(Byte())) {
            value = value * 10 + (Byte() & 0xf);
            ++cursor;
        }
        fields[field] = value;
        if (skipColon && Byte() == ':') ++cursor;
    }

    void ReadYearAndClock() {
        int c = Byte();
        if (c < '0') return;
        if (c <= '9' && Byte(1) != ':' && Byte(2) != ':') {
            int year = ReadDecimal();
            if (year <= 999) {
                unsigned word = static_cast<unsigned>(year);
                word += year < 50 ? 2000u : 1900u;
                __builtin_memcpy(&year, &word, sizeof(year));
            }
            fields[CalendarField::Year] = year;
            SkipToDigit();
        }

        c = Byte();
        if (c < '0') return;
        if (c <= '9') ReadClockPart(CalendarField::Hour, true);
        c = Byte();
        if (c < '0') return;
        if (c <= '9') ReadClockPart(CalendarField::Minute, true);
        c = Byte();
        if (IsDigit(c)) ReadClockPart(CalendarField::Second, false);
    }

    unsigned Finish() {
        int year = fields[CalendarField::Year];
        if (year < 0) {
            // Native854870 exits its skip on >= '0' OR <= '9': every BYTE
            // exits immediately. Do not skip whitespace before the tail year.
            const int candidate = ReadDecimal();
            if (candidate > 999) {
                year = candidate;
                fields[CalendarField::Year] = year;
            }
        }
        if (year > 1900) fields[CalendarField::Year] = year - 1900;
        return EpochCalendar::FindHttpTime(fields.values);
    }

    const char* cursor;
    CalendarParts fields;
};

}  // namespace

unsigned HttpDate::Parse(const char* text) {
    return DateParser(text).Parse();
}

}  // namespace nfs::net
