#pragma once
#include <cstddef>
namespace nfs::runtime {
// Binary narrowing publishes two DWORDs; the intervening words are not owned.
struct __attribute__((may_alias)) ParsedDoubleRecord {
    unsigned flags;
    unsigned consumed;
    unsigned unknown_08[2];
    unsigned value[2];
};
static_assert(sizeof(ParsedDoubleRecord) == 0x18);
static_assert(offsetof(ParsedDoubleRecord, consumed) == 4);
static_assert(offsetof(ParsedDoubleRecord, value) == 0x10);
struct TextDoubleArguments;
struct DoubleRecordArguments;
}
namespace nfs::str::numbers { struct GuardedExtendedBinary; }
namespace nfs::runtime {
class TextDoubleParser final {
public:
    // Cdecl2; the answer is rounded to binary64 and returned through ST0.
    static double Parse(const char* text, const char** stopped);
    // Only two formals are consumed by the native record scanner.
    static ParsedDoubleRecord* ScanRecord(ParsedDoubleRecord* result, const char* text);
private:
    static const char* SkipWhitespace(const char* text);
    static unsigned NarrowRecord(str::numbers::GuardedExtendedBinary& extended,
                                  int scanned, unsigned* value);
    static double ParseIncoming(const volatile TextDoubleArguments& input);
    static ParsedDoubleRecord* ScanRecordIncoming(
        const volatile DoubleRecordArguments& input,
        str::numbers::GuardedExtendedBinary& extended);
};
} // namespace nfs::runtime
