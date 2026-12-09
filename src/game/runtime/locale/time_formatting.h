#pragma once
#include <cstddef>

namespace nfs::sweep43 {
// Shared with the existing time-locale installer; keep its public type identity.
struct __attribute__((may_alias)) TimeLocale {
    const char* abbreviatedWeekday[7];
    const char* weekday[7];
    const char* abbreviatedMonth[12];
    const char* month[12];
    const char* am;
    const char* pm;
    const char* shortDate;
    const char* longDate;
    const char* time;
    unsigned long locale;
    unsigned long codePage;
    unsigned long reserved;
};
static_assert(sizeof(TimeLocale) == 0xb8);
static_assert(offsetof(TimeLocale, am) == 0x98);
static_assert(offsetof(TimeLocale, shortDate) == 0xa0);
static_assert(offsetof(TimeLocale, locale) == 0xac);
static_assert(offsetof(TimeLocale, reserved) == 0xb4);
}
namespace nfs::runtime {
using TimeLocale = ::nfs::sweep43::TimeLocale;
struct __attribute__((may_alias)) TimeFields {
    int second, minute, hour, day, month, year, weekday, yearDay, daylight;
};
static_assert(sizeof(TimeFields) == 0x24);
static_assert(offsetof(TimeFields, year) == 0x14);
static_assert(offsetof(TimeFields, daylight) == 0x20);
// Only this prefix is witnessed by the formatter; it is not an owned record.
struct __attribute__((may_alias)) TimeFormattingContext {
    unsigned char unk_00[0x48];
    const unsigned short* ctype;
    const TimeLocale* locale;
};
static_assert(offsetof(TimeFormattingContext, ctype) == 0x48);
static_assert(offsetof(TimeFormattingContext, locale) == 0x4c);
struct TimeSpecifierArguments;

class TimeFormatting final {
public:
    static int ExpandSpecifier(TimeFormattingContext* context, char specifier,
        const TimeFields* time, char** cursor, unsigned* remaining,
        const TimeLocale* locale, int alternate);
    static int ExpandPicture(TimeFormattingContext* context, int which,
        const TimeFields* time, char** cursor, unsigned* remaining,
        const TimeLocale* locale);
private:
    static int ExpandIncoming(const volatile TimeSpecifierArguments& arguments);
};
}
