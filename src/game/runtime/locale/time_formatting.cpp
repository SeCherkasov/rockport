#include "game/runtime/locale/time_zone_state.h"
#include "game/runtime/locale/time_zone_data.h"
#include "game/runtime/locale/time_formatting.h"
#include "game/runtime/locale/time_number_formatting.h"
#include "game/runtime/locale/category_text.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <bit>

namespace nfs::runtime {
struct __attribute__((may_alias)) TimeSpecifierArguments {
    TimeFormattingContext* context;
    char specifier;
    unsigned char unk_05[3];
    const TimeFields* time;
    char** cursor;
    unsigned* remaining;
    const TimeLocale* locale;
    int alternate;
};
static_assert(sizeof(TimeSpecifierArguments) == 28);
static_assert(offsetof(TimeSpecifierArguments, alternate) == 24);

namespace {
using AliasWord = unsigned __attribute__((may_alias));
typedef char* AliasCursor __attribute__((may_alias));
volatile AliasWord& Room(unsigned* address) {
    return *reinterpret_cast<volatile AliasWord*>(address);
}
volatile AliasCursor& Cursor(char** address) {
    return *reinterpret_cast<volatile AliasCursor*>(address);
}
volatile unsigned char& Byte(char* address) {
    return *reinterpret_cast<volatile unsigned char*>(address);
}
template<class T> T* Advance(T* address, unsigned distance) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(address) + distance);
}
const volatile TimeFields& Fields(const TimeFields* address) { return *address; }
const volatile TimeLocale& Names(const TimeLocale* address) { return *address; }
const char* IndexedName(const char* const* names, int index) {
    const unsigned address = reinterpret_cast<unsigned>(names) + static_cast<unsigned>(index) * 4u;
    return *reinterpret_cast<const char* volatile*>(address);
}
int EmitPicture(const volatile TimeSpecifierArguments& input, int which) {
    const TimeLocale* const locale = input.locale;
    unsigned* const remaining = input.remaining;
    char** const cursor = input.cursor;
    const TimeFields* const time = input.time;
    TimeFormattingContext* const context = input.context;
    return TimeFormatting::ExpandPicture(context, which, time, cursor, remaining, locale);
}
void EmitSeparator(const volatile TimeSpecifierArguments& input, unsigned char byte) {
    Byte(Cursor(input.cursor)) = byte;
    char* const next = Advance(Cursor(input.cursor), 1);
    Cursor(input.cursor) = next;
    const unsigned count = Room(input.remaining) - 1u;
    Room(input.remaining) = count;
}
void EmitNumber(const volatile TimeSpecifierArguments& input, int value, int width) {
    const int alternate = input.alternate;
    unsigned* const remaining = input.remaining;
    char** const cursor = input.cursor;
    TimeNumberFormatting::Write(value, width, cursor, remaining, alternate);
}
void EmitText(const volatile TimeSpecifierArguments& input, const char* text) {
    unsigned* const remaining = input.remaining;
    char** const cursor = input.cursor;
    LocaleCategoryText::AppendBounded(text, cursor, remaining);
}
int AddWrapping(int value, unsigned increment) {
    return std::bit_cast<int>(static_cast<unsigned>(value) + increment);
}
} // namespace

__attribute__((noipa)) int TimeFormatting::ExpandIncoming(
    const volatile TimeSpecifierArguments& input) {
    const char specifier = input.specifier;
    switch (specifier) {
    case 'a': EmitText(input, IndexedName(input.locale->abbreviatedWeekday, Fields(input.time).weekday)); break;
    case 'A': EmitText(input, IndexedName(input.locale->weekday, Fields(input.time).weekday)); break;
    case 'b': EmitText(input, IndexedName(input.locale->abbreviatedMonth, Fields(input.time).month)); break;
    case 'B': EmitText(input, IndexedName(input.locale->month, Fields(input.time).month)); break;
    case 'c':
        if (!EmitPicture(input, input.alternate != 0 ? 1 : 0)) return 0;
        if (Room(input.remaining) == 0) return 0;
        EmitSeparator(input, ' ');
        if (!EmitPicture(input, 2)) return 0;
        break;
    case 'd': EmitNumber(input, Fields(input.time).day, 2); break;
    case 'H': EmitNumber(input, Fields(input.time).hour, 2); break;
    case 'I': {
        int hour = Fields(input.time).hour % 12;
        if (hour == 0) hour = 12;
        EmitNumber(input, hour, 2);
        break;
    }
    case 'j': EmitNumber(input, AddWrapping(Fields(input.time).yearDay, 1), 3); break;
    case 'm': EmitNumber(input, AddWrapping(Fields(input.time).month, 1), 2); break;
    case 'M': EmitNumber(input, Fields(input.time).minute, 2); break;
    case 'p':
        if (Fields(input.time).hour <= 11) EmitText(input, Names(input.locale).am);
        else EmitText(input, Names(input.locale).pm);
        break;
    case 'S': EmitNumber(input, Fields(input.time).second, 2); break;
    case 'U':
    case 'W': {
        int first;
        if (specifier == 'U') first = Fields(input.time).weekday;
        else if (Fields(input.time).weekday == 0) first = 6;
        else first = AddWrapping(Fields(input.time).weekday, ~0u);
        int week = 0;
        if (Fields(input.time).yearDay >= first) {
            week = Fields(input.time).yearDay / 7;
            if (Fields(input.time).yearDay % 7 >= first)
                week = AddWrapping(week, 1);
        }
        EmitNumber(input, week, 2);
        break;
    }
    case 'w': EmitNumber(input, Fields(input.time).weekday, 1); break;
    case 'x': if (!EmitPicture(input, input.alternate != 0 ? 1 : 0)) return 0; break;
    case 'X': if (!EmitPicture(input, 2)) return 0; break;
    case 'y': EmitNumber(input, Fields(input.time).year % 100, 2); break;
    case 'Y': {
        const unsigned century = static_cast<unsigned>(Fields(input.time).year / 100) + 19u;
        const unsigned year = century * 100u + static_cast<unsigned>(Fields(input.time).year % 100);
        EmitNumber(input, std::bit_cast<int>(year), 4);
        break;
    }
    case 'z':
    case 'Z': {
        TimeZoneState::Initialize();
        const unsigned index = Fields(input.time).daylight != 0 ? 1u : 0u;
        const volatile auto& zone = LocalTimeZoneStorage();
        EmitText(input, zone.names[index]);
        break;
    }
    case '%': EmitSeparator(input, '%'); break;
    default: break;
    }
    return 1;
}
} // namespace nfs::runtime
