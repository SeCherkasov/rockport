#include "game/memory/runtime_memory.h"
#include "platform/imports.h"
#include "game/runtime/locale/category_value.h"
#include "game/runtime/locale/locale_information.h"
#include "game/runtime/locale/characters.h"
#include "game/memory/byte_memory.h"
#include "game/runtime/original_data/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleValueArguments {
    int mode;
    unsigned long locale;
    unsigned long query;
    void* result;
};
static_assert(sizeof(LocaleValueArguments) == 16);

// This is the native AC-byte cookie frame, not a separately allocated buffer.
// The scratch and result cells stay writable and fresh across provider calls.
struct __attribute__((may_alias)) LocaleValueScratch {
    int wideCapacity;                     // EBP-AC
    unsigned char unk_04[3];
    unsigned char digit;                  // EBP-A5
    signed char* numericResult;            // EBP-A4
    unsigned index;                       // EBP-A0
    int ownsTemporary;                    // EBP-9C
    int capacity;                         // EBP-98
    int length;                           // EBP-94
    char localText[0x80];                 // EBP-90
    unsigned unk_9c;
    unsigned cookie;                      // EBP-0C
    char** textResult;                    // EBP-08
    char* buffer;                         // EBP-04
};
static_assert(sizeof(LocaleValueScratch) == 0xac);
static_assert(offsetof(LocaleValueScratch, digit) == 7);
static_assert(offsetof(LocaleValueScratch, numericResult) == 8);
static_assert(offsetof(LocaleValueScratch, index) == 0x0c);
static_assert(offsetof(LocaleValueScratch, ownsTemporary) == 0x10);
static_assert(offsetof(LocaleValueScratch, capacity) == 0x14);
static_assert(offsetof(LocaleValueScratch, length) == 0x18);
static_assert(offsetof(LocaleValueScratch, localText) == 0x1c);
static_assert(offsetof(LocaleValueScratch, cookie) == 0xa0);
static_assert(offsetof(LocaleValueScratch, textResult) == 0xa4);
static_assert(offsetof(LocaleValueScratch, buffer) == 0xa8);

namespace {
typedef char* AliasText __attribute__((may_alias));
using AliasByte = signed char __attribute__((may_alias));
AliasText volatile& Result(char** cell) {
    return *reinterpret_cast<AliasText volatile*>(cell);
}
AliasByte volatile& Number(signed char* cell) {
    return *reinterpret_cast<volatile AliasByte*>(cell);
}
unsigned LastSystemError() {
    using GetLastError = unsigned NFS_STDCALL();
    GetLastError* const get =
        *reinterpret_cast<GetLastError* volatile*>(NFS_IMPORT_AT(GetLastError));
    return get();
}
int QueryText(volatile LocaleValueScratch& frame,
              const volatile LocaleValueArguments& input) {
    // The reads follow the native packet construction. The packet itself is
    // ordinary C++; callbacks retain access to the original cells and scratch.
    const int capacity = frame.capacity;
    char* const buffer = frame.buffer;
    const unsigned query = input.query;
    const unsigned locale = input.locale;
    return LocaleInformation::Narrow(locale, query, buffer, capacity, 0);
}
void ReleaseTemporary(volatile LocaleValueScratch& frame) {
    if (frame.ownsTemporary != 0) ::nfs::memory::runtime::Release(frame.buffer);
}
} // namespace

int LocaleCategoryValue::ReadText(volatile LocaleValueScratch& frame,
                                 const volatile LocaleValueArguments& input) {
    frame.textResult = static_cast<char**>(input.result);
    frame.buffer = const_cast<char*>(frame.localText);
    frame.ownsTemporary = 0;
    frame.capacity = 0x80;
    frame.length = QueryText(frame, input);
    if (frame.length == 0) {
        if (LastSystemError() != 0x7a) {
            ReleaseTemporary(frame);
            return -1;
        }
        const unsigned query = input.query;
        const unsigned locale = input.locale;
        frame.capacity = LocaleInformation::Narrow(locale, query, nullptr, 0, 0);
        if (frame.capacity == 0) {
            ReleaseTemporary(frame);
            return -1;
        }
        frame.buffer = static_cast<char*>(::nfs::memory::runtime::Allocate(static_cast<unsigned>(frame.capacity)));
        if (frame.buffer == nullptr) {
            ReleaseTemporary(frame);
            return -1;
        }
        frame.ownsTemporary = 1;
        frame.length = QueryText(frame, input);
        if (frame.length == 0) {
            ReleaseTemporary(frame);
            return -1;
        }
    }
    char* const allocation = static_cast<char*>(::nfs::memory::runtime::Allocate(static_cast<unsigned>(frame.length)));
    Result(frame.textResult) = allocation;
    // Publishing the pointer can change the frame itself. Reload both the
    // held destination cell and the pointed result before testing or copying.
    if (Result(frame.textResult) == nullptr) {
        ReleaseTemporary(frame);
        return -1;
    }
    const unsigned length = static_cast<unsigned>(frame.length);
    char* const buffer = frame.buffer;
    char* const result = Result(frame.textResult);
    memory::Copy(result, buffer, length);
    ReleaseTemporary(frame);
    return 0;
}

int LocaleCategoryValue::ReadNumericByte(volatile LocaleValueScratch& frame,
                                        const volatile LocaleValueArguments& input) {
    frame.wideCapacity = 4;
    frame.numericResult = static_cast<signed char*>(input.result);
    const int capacity = frame.wideCapacity;
    auto* const digits = reinterpret_cast<unsigned short*>(NFS_AT(bss_009BAF50));
    const unsigned query = input.query;
    const unsigned locale = input.locale;
    if (LocaleInformation::Wide(locale, query, digits, capacity, 0) == 0) return -1;
    Number(frame.numericResult) = 0;
    frame.index = 0;
    while (std::bit_cast<int>(frame.index) < 4) {
        const unsigned index = frame.index;
        frame.digit = *reinterpret_cast<volatile unsigned char*>(
            reinterpret_cast<unsigned>(digits) + index * 2u);
        if (LocaleCharacters::IsDigit(frame.digit) == 0) break;
        const int previous = Number(frame.numericResult);
        const int digit = static_cast<signed char>(frame.digit);
        const int next = previous * 10 + digit - 0x30;
        Number(frame.numericResult) = static_cast<signed char>(next);
        frame.index = frame.index + 1u;
    }
    return 0;
}

__attribute__((noipa)) int LocaleCategoryValue::ReadIncoming(
    volatile LocaleValueScratch& frame, const volatile LocaleValueArguments& input) {
    if (input.mode == 1) return ReadText(frame, input);
    if (input.mode == 0) return ReadNumericByte(frame, input);
    return -1;
}
} // namespace nfs::runtime
