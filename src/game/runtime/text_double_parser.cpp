#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/text_double_parser.h"
#include "game/runtime/locale/characters.h"
#include "game/runtime/thread_errors.h"
#include "game/string/byte_string.h"
#include "game/string/numbers/decimal_scanner.h"
#include "game/string/numbers/binary_narrowing.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::runtime {
struct __attribute__((may_alias)) TextDoubleArguments {
    const char* text;
    const char** stopped;
};
struct __attribute__((may_alias)) DoubleRecordArguments {
    ParsedDoubleRecord* result;
    const char* text;
};
static_assert(sizeof(TextDoubleArguments) == 8);
static_assert(offsetof(TextDoubleArguments, stopped) == 4);
static_assert(sizeof(DoubleRecordArguments) == 8);
static_assert(offsetof(DoubleRecordArguments, text) == 4);
namespace {
typedef double AliasDouble __attribute__((may_alias));
typedef int AliasInt __attribute__((may_alias));
typedef const char* AliasTextPointer __attribute__((may_alias));
void PublishStop(const char** destination, const char* value) {
    *reinterpret_cast<volatile AliasTextPointer*>(destination) = value;
}
void SetRangeError() {
    *reinterpret_cast<volatile AliasInt*>(&ThreadErrors::Number()) = 0x22;
}
const volatile AliasDouble& Zero() {
    return *reinterpret_cast<const volatile AliasDouble*>(NFS_AT(sharedDoubleZero));
}
const volatile AliasDouble& Huge() {
    return *reinterpret_cast<const volatile AliasDouble*>(NFS_AT(data_00906FE8));
}
volatile ParsedDoubleRecord& Destination(const volatile DoubleRecordArguments& input) {
    return *input.result;
}
}
const char* TextDoubleParser::SkipWhitespace(const char* text) {
    while (LocaleCharacters::IsWhitespace(static_cast<unsigned char>(*text)) != 0) ++text;
    return text;
}
unsigned TextDoubleParser::NarrowRecord(str::numbers::GuardedExtendedBinary& extended,
                                       int scanned, unsigned* value) {
    if ((scanned & 4) != 0) {
        value[0] = 0;
        value[1] = 0;
        return 0x200;
    }
    const int narrowed = str::numbers::BinaryNarrowing::ToDouble(&extended, value);
    unsigned flags = 0;
    if ((scanned & 2) != 0 || narrowed == 1) flags |= 0x80;
    if ((scanned & 1) != 0 || narrowed == 2) flags |= 0x100;
    return flags;
}
__attribute__((noipa)) ParsedDoubleRecord* TextDoubleParser::ScanRecordIncoming(
    const volatile DoubleRecordArguments& input,
    str::numbers::GuardedExtendedBinary& extended) {
    const char* stopped;
    unsigned value[2];
    const int scanned = str::numbers::DecimalScanner::Scan(
        &extended, &stopped, input.text, 0, 0, 0, 0);
    const unsigned flags = NarrowRecord(extended, scanned, value);
    Destination(input).flags = flags;
    // The flags write may alias either incoming formal. Read both afterwards.
    const unsigned consumed = reinterpret_cast<unsigned>(stopped) -
                              reinterpret_cast<unsigned>(input.text);
    Destination(input).consumed = consumed;
    volatile ParsedDoubleRecord* const result = input.result;
    result->value[0] = value[0];
    result->value[1] = value[1];
    return input.result;
}
__attribute__((noipa)) double TextDoubleParser::ParseIncoming(
    const volatile TextDoubleArguments& input) {
    const char* const start = SkipWhitespace(input.text);
    ParsedDoubleRecord record;
    // The original evaluates Length before the scanner, whose third through
    // fifth outgoing words are unused. Keep the callback, not an invented API.
    static_cast<void>(str::bytes::Length(start));
    volatile ParsedDoubleRecord* const read = ScanRecord(&record, start);
    if (input.stopped != nullptr) {
        const unsigned end = reinterpret_cast<unsigned>(start) + read->consumed;
        const char** const stopped = input.stopped;
        PublishStop(stopped, reinterpret_cast<const char*>(end));
    }
    const unsigned flags = read->flags;
    // Native stores binary64 before errno/stop callbacks, then reloads ST0.
    volatile double answer;
    if ((flags & 0x240u) != 0) {
        answer = Zero();
        if (input.stopped != nullptr) {
            const char** const stopped = input.stopped;
            const char* const original = input.text;
            PublishStop(stopped, original);
        }
    } else if ((flags & 0x81u) != 0) {
        answer = *start == '-' ? -Huge() : Huge();
        SetRangeError();
    } else if ((flags & 0x100u) != 0) {
        answer = Zero();
        SetRangeError();
    } else {
        answer = *reinterpret_cast<const volatile AliasDouble*>(read->value);
    }
    return answer;
}
} // namespace nfs::runtime
