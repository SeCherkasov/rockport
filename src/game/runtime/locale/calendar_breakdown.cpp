#include "game/memory/runtime_memory.h"
#include "game/runtime/locale/calendar_breakdown.h"
#include "game/runtime/locale/calendar_month_tables.h"
#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include "game/runtime/thread_record.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) CalendarSecondArguments { const int* seconds; };
static_assert(sizeof(CalendarSecondArguments) == 4);
namespace {
int Add(int a, int b) { return std::bit_cast<int>(unsigned(a) + unsigned(b)); }
int Subtract(int a, int b) { return std::bit_cast<int>(unsigned(a) - unsigned(b)); }
int Multiply(int a, int b) { return std::bit_cast<int>(unsigned(a) * unsigned(b)); }
int ReadSeconds(const volatile CalendarSecondArguments& input) {
    const int* const source = input.seconds;
    return *reinterpret_cast<const volatile int*>(source);
}
int ZoneOffset() { return ReadLocalTimeZoneStorage().offsetSeconds; }
int HasDaylight() { return ReadLocalTimeZoneStorage().observesDaylight; }
int DaylightOffset() { return ReadLocalTimeZoneStorage().daylightBiasSeconds; }
}

// 85F000 reads its seconds before Current(), even on the negative path.
__attribute__((noipa)) TimeFields* CalendarBreakdown::UniversalIncoming(
    const volatile CalendarSecondArguments& input) {
    int seconds = ReadSeconds(input);
    volatile ThreadRecord* const thread = ThreadRecord::Current();
    if (seconds < 0) return nullptr;
    if (thread->calendar == nullptr) {
        thread->calendar = static_cast<TimeFields*>(::nfs::memory::runtime::Allocate(sizeof(TimeFields)));
    }
    TimeFields* const record = thread->calendar != nullptr ? thread->calendar
        : reinterpret_cast<TimeFields*>(NFS_AT(bss_009C3E20, 4));
    volatile TimeFields& fields = *record;

    int year = seconds / 0x7861f80;
    seconds = Subtract(seconds, Multiply(year, 0x7861f80));
    year = Add(Multiply(year, 4), 0x46);
    bool leap = false;
    if (seconds >= 0x1e13380) {
        year = Add(year, 1);
        seconds = Subtract(seconds, 0x1e13380);
        if (seconds >= 0x1e13380) {
            year = Add(year, 1);
            seconds = Subtract(seconds, 0x1e13380);
            if (seconds >= 0x1e28500) {
                year = Add(year, 1);
                seconds = Subtract(seconds, 0x1e28500);
            } else leap = true;
        }
    }
    fields.year = year;
    fields.yearDay = seconds / 86400;
    seconds = Subtract(seconds, Multiply(fields.yearDay, 86400));
    const volatile int* const monthEnds = CalendarMonthEnds(leap);
    int month = 1;
    for (;;) {
        const int end = CalendarMonthCell(monthEnds, static_cast<unsigned>(month));
        const int yearDay = fields.yearDay;
        if (end >= yearDay) break;
        month = Add(month, 1);
    }
    month = Subtract(month, 1);
    fields.month = month;
    const int yearDay = fields.yearDay;
    const int precedingDays = CalendarMonthCell(monthEnds, static_cast<unsigned>(month));
    fields.day = Subtract(yearDay, precedingDays);
    // The original input cell and pointed word may alias the published fields.
    fields.weekday = Add(ReadSeconds(input) / 86400, 4) % 7;
    fields.hour = seconds / 3600;
    seconds = Subtract(seconds, Multiply(fields.hour, 3600));
    fields.minute = seconds / 60;
    fields.second = Subtract(seconds, Multiply(fields.minute, 60));
    fields.daylight = 0;
    return record;
}

void CalendarBreakdown::ApplyZoneCarry(volatile TimeFields& fields, int carry) {
    fields.second = carry % 60;
    if (fields.second < 0) {
        fields.second = Add(fields.second, 60);
        carry = Subtract(carry, 60);
    }
    carry = Add(carry / 60, fields.minute);
    fields.minute = carry % 60;
    if (fields.minute < 0) {
        fields.minute = Add(fields.minute, 60);
        carry = Subtract(carry, 60);
    }
    carry = Add(carry / 60, fields.hour);
    fields.hour = carry % 24;
    if (fields.hour < 0) {
        fields.hour = Add(fields.hour, 24);
        carry = Subtract(carry, 24);
    }
    carry /= 24;
    if (carry > 0) {
        fields.weekday = Add(fields.weekday, carry) % 7;
        fields.day = Add(fields.day, carry);
        fields.yearDay = Add(fields.yearDay, carry);
    } else if (carry < 0) {
        fields.weekday = Add(Add(fields.weekday, carry), 7) % 7;
        fields.day = Add(fields.day, carry);
        if (fields.day <= 0) {
            // This is the original December rollback, not a general date normalizer.
            fields.day = Add(fields.day, 31);
            fields.yearDay = 0x16c;
            fields.month = 11;
            fields.year = Subtract(fields.year, 1);
        } else fields.yearDay = Add(fields.yearDay, carry);
    }
}

__attribute__((noipa)) TimeFields* CalendarBreakdown::LocalIncoming(
    const volatile CalendarSecondArguments& input) {
    if (ReadSeconds(input) < 0) return nullptr;
    TimeZoneState::Initialize();
    if (ReadSeconds(input) > 0x3f480 && ReadSeconds(input) < 0x7ffc0b7f) {
        const int source = ReadSeconds(input);
        int carry = Subtract(source, ZoneOffset());
        TimeFields* record = Universal(&carry);
        if (HasDaylight() != 0 && TimeZoneState::IsDaylight(record) != 0) {
            const int held = carry;
            carry = Subtract(held, DaylightOffset());
            record = Universal(&carry);
            static_cast<volatile TimeFields*>(record)->daylight = 1;
        }
        return record;
    }
    TimeFields* const record = Universal(input.seconds);
    volatile TimeFields& fields = *record;
    int carry;
    if (HasDaylight() != 0 && TimeZoneState::IsDaylight(record) != 0) {
        const int offset = ZoneOffset();
        const int shifted = Add(offset, DaylightOffset());
        carry = Subtract(fields.second, shifted);
        fields.daylight = 1;
    } else {
        const int second = fields.second;
        carry = Subtract(second, ZoneOffset());
    }
    ApplyZoneCarry(fields, carry);
    return record;
}
} // namespace nfs::runtime
