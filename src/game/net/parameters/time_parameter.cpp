#include "game/net/parameters/time_parameter.h"
#include "game/string/parameter_byte_maps.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/string/formatting/formatter.h"
#include "game/net/calendar/epoch_calendar.h"
#include "game/net/parameters/parameter_slot.h"
#include "game/net/parameters/decimal_run_reader.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep11 {
unsigned GetUnixTime_85ec60(unsigned* out);
}


namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// These providers retain their accepted packets and behavior.

unsigned HexValue(char c) {
    return ::nfs::str::parameter_bytes::SignedHexValue(static_cast<signed char>(c));
}

// The separator between two numbers of a date: one character of anything that
// is not a digit, and only when the text has not ended.
const char* StepOverSeparator(const char* cursor) {
    const char c = *cursor;
    if ((c < '0' || c > '9') && c != '\0') {
        ++cursor;
    }
    return cursor;
}

// 0x0083BDB6 -- nothing was read, so the caller's own answer stands, and the
// present moment stands in for that.
unsigned Fallback(unsigned given) {
    if (given != 0u) {
        return given;
    }
    return TimeParameter::CurrentEpoch();
}

constexpr int kFirstYear = 0x7b2;   // 1970
constexpr int kLastYear = 0x83b;    // 2107
constexpr int kYearBase = 0x76c;    // 1900

// The rendered value and nine fields live through reservation and copying.
// No destructor changes cleanup behavior on a provider failure.
struct TimeParameterWrite {
    char* text;
    int capacity;
    const char* name;
    unsigned when;
    unsigned cookie;
    int split[9];
    const int* fields;
    char value[0x14];
    int length;
    char* end;

    TimeParameterWrite(char* destination, int room, const char* key,
                       unsigned seconds, unsigned guard)
        : text(destination), capacity(room), name(key), when(seconds), cookie(guard) {}

    bool ResolveCalendar() {
        if (when == 0) {
            when = TimeParameter::CurrentEpoch();
        }
        fields = EpochCalendar::SplitParameterTime(when, 0, 0, split);
        return fields != nullptr;
    }

    void RenderValue() {
        length = ::nfs::str::format::PrintfFormatter::PrintBuffer(
            value, reinterpret_cast<const char*>(NFS_AT(rdata_008C6790)), fields[5] + 0x76c,
            fields[4] + 1, fields[3], fields[2], fields[1], fields[0]);
    }

    bool ReserveValue() {
        end = ::nfs::net::ReserveParameterSlot(text, capacity, name, length);
        return end != nullptr;
    }

    int PublishValue() {
        ::nfs::CopyText(end, value);
        end += length;
        if (Global<int>(NFS_AT(data_0090D314)) != 0 && name != nullptr) {
            *end = NFS_OBJ(data_0090D2D0, .field_00[64]);
            ++end;
        }
        *end = '\0';
        return static_cast<int>(end - text);
    }

    void CheckCookie() const {
        runtime::StackCookie::Check(cookie);
    }
};

}  // namespace

// 0x0084A730: the zero-argument clock forwards a null output pointer.
unsigned TimeParameter::CurrentEpoch() {
    return ::nfs::sweep11::GetUnixTime_85ec60(nullptr);
}

// 0x0083BBE0: parse hexadecimal, decimal or calendar time; zero selects fallback.
unsigned TimeParameter::ParseEpoch(const char* text, unsigned given) {
    if (text == nullptr) {
        return Fallback(given);
    }

    const char first = *text;

    if (first == '$') {
        const char* cursor = text;
        unsigned digit = HexValue(cursor[1]);
        ++cursor;
        if (digit >= 0x10u) {
            return Fallback(given);
        }

        unsigned value = 0;
        do {
            const unsigned current = digit;
            digit = HexValue(cursor[1]);
            value = (value << 4) | current;
            ++cursor;
        } while (digit < 0x10u);

        return value != 0u ? value : Fallback(given);
    }

    if (first < '0' || first > '9') {
        return Fallback(given);
    }

    // The plain count of seconds, taken only when nothing follows it.
    int plain = 0;
    const char* cursor = DecimalRunReader::Read(text, 0, reinterpret_cast<unsigned*>(&plain));
    if (*cursor <= ' ') {
        const unsigned value = static_cast<unsigned>(plain);
        return value != 0u ? value : Fallback(given);
    }

    // The date form. The nine fields are the ones 0x0083A290 reads.
    int fields[9];
    fields[0] = 0;
    fields[1] = 0;
    fields[2] = 0;
    fields[3] = 0;
    fields[4] = 0;
    fields[5] = 0;
    fields[6] = 0;
    fields[7] = 0;
    fields[8] = -1;

    cursor = DecimalRunReader::Read(text, 4, reinterpret_cast<unsigned*>(&fields[5]));
    cursor = DecimalRunReader::Read(StepOverSeparator(cursor), 2,
                                   reinterpret_cast<unsigned*>(&fields[4]));
    cursor = DecimalRunReader::Read(StepOverSeparator(cursor), 2,
                                   reinterpret_cast<unsigned*>(&fields[3]));
    cursor = DecimalRunReader::Read(StepOverSeparator(cursor), 2,
                                   reinterpret_cast<unsigned*>(&fields[2]));
    cursor = DecimalRunReader::Read(StepOverSeparator(cursor), 2,
                                   reinterpret_cast<unsigned*>(&fields[1]));
    DecimalRunReader::Read(StepOverSeparator(cursor), 2,
                           reinterpret_cast<unsigned*>(&fields[0]));

    int year = fields[5];
    const int month = fields[4];
    if (year < kFirstYear || year > kLastYear || month < 1 || month > 12 ||
        fields[3] < 1 || fields[3] > 31) {
        year = 0;
    }

    if (fields[2] < 0 || fields[2] > 23) {
        return Fallback(given);
    }
    if (fields[1] < 0 || fields[1] > 59) {
        return Fallback(given);
    }
    if (fields[0] < 0 || fields[0] > 61) {
        return Fallback(given);
    }
    if (year == 0) {
        return Fallback(given);
    }

    fields[5] = year - kYearBase;
    fields[4] = month - 1;

    const unsigned value = EpochCalendar::FindParameterTime(fields);
    return value != 0u ? value : Fallback(given);
}


int TimeParameter::WriteEpoch(char* text, int capacity, const char* name, unsigned when) {
    TimeParameterWrite write{text, capacity, name, when, runtime::StackCookie::Capture()};
    if (!write.ResolveCalendar()) {
        write.CheckCookie();
        return -1;
    }
    write.RenderValue();
    if (!write.ReserveValue()) {
        write.CheckCookie();
        return -1;
    }
    const int answer = write.PublishValue();
    write.CheckCookie();
    return answer;
}

// Normalize the six loose fields, search the whole unsigned epoch domain and
// subtract the bias as an unsigned word before formatting.
int TimeParameter::WriteCalendar(char* text, int capacity, const char* name, int year,
                                  int month, int day, int hour, int minute, int second,
                                  int bias) {
    int wanted[9];
    wanted[0] = 0;
    wanted[1] = 0;
    wanted[2] = 0;
    wanted[3] = 0;
    wanted[4] = 0;
    wanted[5] = 0;
    wanted[6] = 0;
    wanted[7] = 0;
    wanted[8] = 0;

    wanted[5] = year - 1900;
    wanted[4] = month - 1;
    wanted[3] = day;
    wanted[2] = hour;
    wanted[1] = minute;
    wanted[0] = second;
    wanted[8] = -1;

    const unsigned when = EpochCalendar::FindParameterTime(wanted);
    if (when == 0u) {
        return -1;
    }

    return TimeParameter::WriteEpoch(
        text, capacity, name, when - static_cast<unsigned>(bias));
}

// Parse before splitting; publish non-null outputs in year-to-second order,
// including when the caller aliases more than one output pointer.
int TimeParameter::ReadCalendar(const char* text, int* year, int* month, int* day,
                                 int* hour, int* minute, int* second, int bias) {
    const unsigned when = ParseEpoch(text, 1u);
    if (when <= 1u) {
        return -1;
    }

    int split[9];
    const int* const fields = EpochCalendar::SplitParameterTime(
        when + static_cast<unsigned>(bias), 0, 0, split);

    if (year != nullptr) {
        *year = fields[5] + 1900;
    }
    if (month != nullptr) {
        *month = fields[4] + 1;
    }
    if (day != nullptr) {
        *day = fields[3];
    }
    if (hour != nullptr) {
        *hour = fields[2];
    }
    if (minute != nullptr) {
        *minute = fields[1];
    }
    if (second != nullptr) {
        *second = fields[0];
    }
    return 0;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083bb00, nfs::net::TimeParameter::WriteEpoch);
NFS_DIAGNOSTIC_CODE(0x0083bb00, nfs::net::TimeParameter::WriteEpoch);
NFS_BIND_CODE(0x0083bdd0, nfs::net::TimeParameter::WriteCalendar);
NFS_DIAGNOSTIC_CODE(0x0083bdd0, nfs::net::TimeParameter::WriteCalendar);
NFS_BIND_CODE(0x0083be70, nfs::net::TimeParameter::ReadCalendar);
NFS_DIAGNOSTIC_CODE(0x0083be70, nfs::net::TimeParameter::ReadCalendar);

NFS_BIND_CODE(0x0083bbe0, nfs::net::TimeParameter::ParseEpoch);
NFS_DIAGNOSTIC_CODE(0x0083bbe0, nfs::net::TimeParameter::ParseEpoch);
NFS_BIND_CODE(0x0084a730, nfs::net::TimeParameter::CurrentEpoch);
NFS_DIAGNOSTIC_CODE(0x0084a730, nfs::net::TimeParameter::CurrentEpoch);
