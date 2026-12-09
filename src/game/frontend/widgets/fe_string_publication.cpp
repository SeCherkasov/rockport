#include "game/frontend/widgets/festring.h"
#include "game/frontend/language/package_text.h"
#include "game/string/string.h"

namespace nfs::frontend {
// Existing formatter boundary; its implementation and formatting policy are unchanged.

namespace {
typedef char* TextPointer __attribute__((may_alias));

void TerminateAtCapacity(char* buffer, unsigned capacity) {
    if (capacity < kPackageTextCapacity) {
        // Native unsigned address arithmetic also selects buffer[-1] for zero.
        const unsigned address = reinterpret_cast<unsigned>(buffer) + capacity - 1u;
        *reinterpret_cast<volatile char*>(address) = 0;
    }
}
}  // namespace

void FEString::MarkPublishedText() {
    auto* const fields = static_cast<volatile FEString*>(this);
    fields->object.flags = fields->object.flags | 0x400002u;
}

unsigned FEString::PublishWideFromCells(volatile unsigned* incoming) {
    const unsigned sourceWord = incoming[1];
    if (sourceWord == 0) {
        return 0;
    }
    auto* const string = reinterpret_cast<FEString*>(incoming[0]);
    if (string == nullptr) {
        return sourceWord;
    }
    FEWideString* const reply = string->text.AssignWide(
        reinterpret_cast<const unsigned short*>(sourceWord));
    string->MarkPublishedText();
    return reinterpret_cast<unsigned>(reply);
}

int FEString::FormatIntoSharedBuffer(const char* format, void* arguments) {
    char* const buffer = PackageTextBuffer();
    const int written = ::nfs::str::VSPrintf(buffer, format, arguments);
    const unsigned capacity = static_cast<volatile FEString*>(this)->text.field_4;
    TerminateAtCapacity(buffer, capacity);
    text.AssignNarrow(buffer);
    MarkPublishedText();
    return written;
}

int FEString::FormatFromCells(volatile unsigned* incoming) {
    auto* const string = reinterpret_cast<FEString*>(incoming[0]);
    if (string == nullptr ||
        static_cast<volatile FEString*>(string)->text.buffer == nullptr) {
        return 0;
    }
    const char* const format = reinterpret_cast<const char*>(incoming[1]);
    void* const arguments = const_cast<unsigned*>(incoming + 2);
    return FormatArguments(arguments, format, string);
}

int FEString::FormatArguments(void* arguments, const void* format, void* string) {
    if (string == nullptr) {
        return 0;
    }
    return static_cast<FEString*>(string)->FormatIntoSharedBuffer(
        static_cast<const char*>(format), arguments);
}

bool FEString::PublishTerminatedFromCells(
    volatile unsigned* incoming, const void* source) {
    auto* const string = reinterpret_cast<FEString*>(incoming[0]);
    auto* const fields = static_cast<volatile FEString*>(string);
    if (fields->object.kind == 2u) {
        const unsigned capacity = fields->text.field_4;
        char* const text = *reinterpret_cast<const volatile TextPointer*>(
            static_cast<const unsigned char*>(source) + 4);
        TerminateAtCapacity(text, capacity);
        string->text.AssignNarrow(text);
        string->MarkPublishedText();
    }
    return true;
}
}  // namespace nfs::frontend
