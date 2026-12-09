#include "game/memory/runtime_memory.h"
#include "game/runtime/locale/text_case.h"
#include "game/runtime/locale/text_mapping.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/thread_record.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>
#include <cstdint>


namespace nfs::runtime {
namespace {
// Only the fields read by this operation are interpreted here.
struct __attribute__((may_alias)) CaseLocale {
    unsigned unk_00;
    unsigned codePage;
    unsigned char unk_08[0x0c];
    unsigned caseMapping;
};
static_assert(offsetof(CaseLocale, codePage) == 4);
static_assert(offsetof(CaseLocale, caseMapping) == 0x14);

// Relative to the original EBP-30: recovery and the incoming text cell share
// storage with the native front, rather than private copies of its arguments.
struct __attribute__((may_alias)) CasingFrame {
    void* stackBuffer;
    char* cursor;
    unsigned ownsMapped;
    int mappedBytes;
    char* mapped;
    CaseLocale* locale;
    void* recoveryStack;
    unsigned unk_1c;
    void* previousException;
    void* exceptionHandler;
    void* scopeTable;
    int recoveryState;
    unsigned savedEbp;
    unsigned returnAddress;
    char* text;
};
static_assert(offsetof(CasingFrame, ownsMapped) == 8);
static_assert(offsetof(CasingFrame, locale) == 0x14);
static_assert(offsetof(CasingFrame, recoveryStack) == 0x18);
static_assert(offsetof(CasingFrame, recoveryState) == 0x2c);
static_assert(offsetof(CasingFrame, text) == 0x38);
static_assert(sizeof(CasingFrame) == 0x3c);

volatile CasingFrame& Frame(void* frame) {
    return *static_cast<volatile CasingFrame*>(frame);
}
volatile CaseLocale& Locale(CaseLocale* locale) { return *locale; }
signed char Byte(char* text) {
    return *reinterpret_cast<volatile signed char*>(text);
}

char* LowerAscii(volatile CasingFrame& f) {
    f.cursor = f.text;
    while (Byte(f.cursor) != 0) {
        if (Byte(f.cursor) >= 'A' && Byte(f.cursor) <= 'Z') {
            const unsigned char lower = static_cast<unsigned char>(
                static_cast<int>(Byte(f.cursor)) + 0x20);
            char* const destination = f.cursor;
            *reinterpret_cast<volatile unsigned char*>(destination) = lower;
        }
        f.cursor = reinterpret_cast<char*>(
            reinterpret_cast<unsigned>(f.cursor) + 1u);
    }
    return f.text;
}

int Measure(volatile CasingFrame& f) {
    CaseLocale* const pageRecord = f.locale;
    const unsigned page = Locale(pageRecord).codePage;
    char* const text = f.text;
    CaseLocale* const mappingRecord = f.locale;
    const unsigned mapping = Locale(mappingRecord).caseMapping;
    return LocaleTextMapping::Map(
        mapping, 0x100, text, -1, nullptr, 0, page, 1);
}
int Map(volatile CasingFrame& f) {
    CaseLocale* const pageRecord = f.locale;
    const unsigned page = Locale(pageRecord).codePage;
    const int capacity = f.mappedBytes;
    char* const destination = f.mapped;
    char* const text = f.text;
    CaseLocale* const mappingRecord = f.locale;
    const unsigned mapping = Locale(mappingRecord).caseMapping;
    return LocaleTextMapping::Map(
        mapping, 0x100, text, -1, destination, capacity, page, 1);
}
} // namespace

__attribute__((noipa)) unsigned long long LocaleTextCase::Prepare(void* frame) {
    volatile CasingFrame& f = Frame(frame);
    f.ownsMapped = 0;
    ThreadRecord* const thread = ThreadRecord::Current();
    f.locale = reinterpret_cast<CaseLocale*>(
        static_cast<volatile ThreadRecord*>(thread)->localeSnapshot.locale);
    CaseLocale* const current = f.locale;
    if (current != reinterpret_cast<CaseLocale*>(LocaleState::Published())) {
        f.locale = reinterpret_cast<CaseLocale*>(LocaleState::Refresh());
    }
    CaseLocale* const locale = f.locale;
    if (Locale(locale).caseMapping == 0) {
        return reinterpret_cast<unsigned>(LowerAscii(f));
    }
    f.mappedBytes = Measure(f);
    if (f.mappedBytes == 0) return reinterpret_cast<unsigned>(f.text);
    // Private EDX:EAX reply: EDX requests the front's stack allocation.
    return 1ull << 32;
}

__attribute__((noipa)) char* LocaleTextCase::Finish(void* frame) {
    volatile CasingFrame& f = Frame(frame);
    if (f.mapped == nullptr) {
        const unsigned bytes = static_cast<unsigned>(f.mappedBytes);
        f.mapped = static_cast<char*>(::nfs::memory::runtime::Allocate(bytes));
        // Native counts the heap path even when allocation returns null.
        f.ownsMapped = f.ownsMapped + 1u;
    }
    if (f.mapped != nullptr && Map(f) != 0) {
        char* const source = f.mapped;
        char* const destination = f.text;
        str::bytes::Copy(destination, source);
    }
    if (f.ownsMapped != 0) {
        char* const buffer = f.mapped;
        ::nfs::memory::runtime::Release(buffer);
    }
    return f.text;
}
} // namespace nfs::runtime
