#include "game/runtime/locale/category_value.h"
#include "game/runtime/locale/english_calendar_names.h"
#include "game/runtime/locale/time_category.h"
#include "game/runtime/locale/locale_category_identity.h"
#include "game/runtime/locale/resources.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::runtime {
namespace {
constexpr char kMonday[] = "Monday";
constexpr char kTuesday[] = "Tuesday";
constexpr char kWednesday[] = "Wednesday";
constexpr char kThursday[] = "Thursday";
constexpr char kFriday[] = "Friday";
constexpr char kSaturday[] = "Saturday";
constexpr char kFebruary[] = "February";
constexpr char kMarch[] = "March";
constexpr char kApril[] = "April";
constexpr char kJune[] = "June";
constexpr char kJuly[] = "July";
constexpr char kAugust[] = "August";
constexpr char kSeptember[] = "September";
constexpr char kOctober[] = "October";
constexpr char kNovember[] = "November";
constexpr char kDecember[] = "December";
constexpr char kAm[] = "AM";
constexpr char kPm[] = "PM";
constexpr char kShortDate[] = "MM/dd/yy";
constexpr char kLongDate[] = "dddd, MMMM dd, yyyy";
constexpr char kClock[] = "HH:mm:ss";

} // namespace

constinit BuiltinTimeLocale builtinTimeLocale{
    {
        .abbreviatedWeekday = {
            english_calendar_names::kWeekdays[0], english_calendar_names::kWeekdays[1], english_calendar_names::kWeekdays[2],
            english_calendar_names::kWeekdays[3], english_calendar_names::kWeekdays[4], english_calendar_names::kWeekdays[5],
            english_calendar_names::kWeekdays[6],
        },
        .weekday = {
            english_calendar_names::kSunday, kMonday, kTuesday, kWednesday,
            kThursday, kFriday, kSaturday,
        },
        .abbreviatedMonth = {
            english_calendar_names::kMonths[0], english_calendar_names::kMonths[1], english_calendar_names::kMonths[2],
            english_calendar_names::kMonths[3], english_calendar_names::kMonths[4], english_calendar_names::kMonths[5],
            english_calendar_names::kMonths[6], english_calendar_names::kMonths[7], english_calendar_names::kMonths[8],
            english_calendar_names::kMonths[9], english_calendar_names::kMonths[10], english_calendar_names::kMonths[11],
        },
        .month = {
            english_calendar_names::kJanuary, kFebruary, kMarch, kApril,
            english_calendar_names::kMonths[4], kJune, kJuly, kAugust,
            kSeptember, kOctober, kNovember, kDecember,
        },
        .am = kAm,
        .pm = kPm,
        .shortDate = kShortDate,
        .longDate = kLongDate,
        .time = kClock,
        .locale = 0x0409,
        .codePage = 1,
        .reserved = 0,
    },
    {'.', 0, 0, 0},
};

struct __attribute__((may_alias)) TimeCategoryArguments {
    TimeLocale* target;
};
static_assert(sizeof(TimeCategoryArguments) == 4);

namespace {
using AliasWord = unsigned long __attribute__((may_alias));
TimeLocale* BuiltinTable() {
    return &builtinTimeLocale.table;
}
TimeLocale* volatile& SelectedSlot() {
    static constinit TimeLocale* selected = &builtinTimeLocale.table;
    return selected;
}
TimeLocale* volatile& AllocatedSlot() {
    static constinit TimeLocale* allocated = nullptr;
    return allocated;
}
void* Destination(const volatile TimeCategoryArguments& input, unsigned offset) {
    // The actual target formal may be changed by an earlier result store.
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(input.target) + offset);
}
int ReadText(const volatile TimeCategoryArguments& input, unsigned long locale,
             unsigned query, unsigned destination) {
    return LocaleCategoryValue::Read(1, locale, query,
                                        Destination(input, destination));
}
int ReadWeekdays(const volatile TimeCategoryArguments& input, unsigned long names) {
    int failed = 0;
    // Windows starts with Monday; the table starts with Sunday. Preserve the
    // native request order, including Sunday's final publication in each set.
    for (unsigned day = 0; day != 7; ++day) {
        const unsigned slot = (day + 1u) % 7u;
        failed |= ReadText(input, names, 0x31u + day,
            offsetof(TimeLocale, abbreviatedWeekday) + slot * sizeof(const char*));
    }
    for (unsigned day = 0; day != 7; ++day) {
        const unsigned slot = (day + 1u) % 7u;
        failed |= ReadText(input, names, 0x2au + day,
            offsetof(TimeLocale, weekday) + slot * sizeof(const char*));
    }
    return failed;
}
int ReadMonths(const volatile TimeCategoryArguments& input, unsigned long names) {
    int failed = 0;
    for (unsigned month = 0; month != 12; ++month)
        failed |= ReadText(input, names, 0x44u + month,
            offsetof(TimeLocale, abbreviatedMonth) + month * sizeof(const char*));
    for (unsigned month = 0; month != 12; ++month)
        failed |= ReadText(input, names, 0x38u + month,
            offsetof(TimeLocale, month) + month * sizeof(const char*));
    return failed;
}
int ReadClockNames(const volatile TimeCategoryArguments& input, unsigned long names) {
    int failed = ReadText(input, names, 0x28, offsetof(TimeLocale, am));
    failed |= ReadText(input, names, 0x29, offsetof(TimeLocale, pm));
    return failed;
}
int ReadPictures(const volatile TimeCategoryArguments& input, unsigned long formats) {
    int failed = ReadText(input, formats, 0x1f, offsetof(TimeLocale, shortDate));
    failed |= ReadText(input, formats, 0x20, offsetof(TimeLocale, longDate));
    failed |= ReadText(input, formats, 0x1003, offsetof(TimeLocale, time));
    failed |= LocaleCategoryValue::Read(0, formats, 0x1009,
        Destination(input, offsetof(TimeLocale, codePage)));
    return failed;
}
} // namespace

TimeLocale* TimeLocaleCategory::CurrentTable() { return SelectedSlot(); }
TimeLocale* TimeLocaleCategory::AllocatedTable() { return AllocatedSlot(); }

int TimeLocaleCategory::Install() {
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_009BADAC)) == 0) {
        SelectedSlot() = BuiltinTable();
        AllocatedSlot() = nullptr;
        return 0;
    }
    TimeLocale* const table = static_cast<TimeLocale*>(
        memory::runtime::AllocateZeroed(1, sizeof(TimeLocale)));
    if (table == nullptr) return 1;
    if (Populate(table) != 0) {
        LocaleTableReference::ReleaseTexts(reinterpret_cast<LocaleTableReference*>(table));
        memory::runtime::Release(table);
        return 1;
    }
    SelectedSlot() = table;
    AllocatedSlot() = table;
    return 0;
}

__attribute__((noipa)) int TimeLocaleCategory::PopulateIncoming(
    const volatile TimeCategoryArguments& input) {
    // These two WORD selections are held even if callbacks change the globals.
    // Native7E0F3D/F47 reads both before its null-target refusal.
    const volatile LocaleIdentity& identity = LocaleIdentityFor(LocaleIdentityCategory::Time);
    const unsigned long names = identity.language;
    const unsigned long formats = identity.country;
    if (input.target == nullptr) return -1;
    int failed = ReadWeekdays(input, names);
    failed |= ReadMonths(input, names);
    failed |= ReadClockNames(input, names);
    failed |= ReadPictures(input, formats);
    // All 44 requests run even after failure; the owner decides cleanup only
    // after the final fresh target read and locale publication.
    *reinterpret_cast<volatile AliasWord*>(
        Destination(input, offsetof(TimeLocale, locale))) = formats;
    return failed;
}
} // namespace nfs::runtime
