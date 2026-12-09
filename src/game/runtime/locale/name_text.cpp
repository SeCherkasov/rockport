#include "game/runtime/locale/name_text.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/locale/character_encoding.h"
#include "game/string/byte_string.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <bit>
#include <cstddef>

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleNameCompareArguments {
    const char* left;
    const char* right;
    unsigned count;
};
struct __attribute__((may_alias)) LocaleNameCompareScratch {
    unsigned rightByte;                    // EBP-14
    unsigned leftByte;
    int rightLower;
    int leftLower;
    LocaleRecord* locale;                  // EBP-04
};
struct __attribute__((may_alias)) LocaleNameTextArguments { const char* text; };
struct __attribute__((may_alias)) LocaleNameTextScratch {
    unsigned char unk_00[3];
    signed char byte;                      // EBP-05
    unsigned value;                        // EBP-04
};
static_assert(sizeof(LocaleNameCompareArguments) == 12);
static_assert(sizeof(LocaleNameCompareScratch) == 20);
static_assert(offsetof(LocaleNameCompareScratch, locale) == 16);
static_assert(sizeof(LocaleNameTextArguments) == 4);
static_assert(sizeof(LocaleNameTextScratch) == 8);
static_assert(offsetof(LocaleNameTextScratch, byte) == 3);
static_assert(offsetof(LocaleNameTextScratch, value) == 4);

namespace {
unsigned char ReadByte(const char* text) {
    return *reinterpret_cast<const volatile unsigned char*>(text);
}
const char* Next(const char* text) {
    return reinterpret_cast<const char*>(reinterpret_cast<unsigned>(text) + 1u);
}
signed char SignedByte(unsigned char byte) { return std::bit_cast<signed char>(byte); }
bool IsLetter(int byte) {
    return (byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z');
}
} // namespace

__attribute__((noipa)) int LocaleNameText::CompareIncoming(
    volatile LocaleNameCompareScratch& frame, volatile LocaleNameCompareArguments& input) {
    frame.locale = LocaleState::ThreadSnapshot().locale;
    auto* const shared = LocaleState::Published();
    if (frame.locale != shared)
        frame.locale = LocaleState::Refresh();
    // Refresh still happens for zero count; neither string is read in that case.
    if (input.count == 0)
        return 0;
    const volatile LocaleRecord& locale = *frame.locale;
    if (locale.caseMapping == 0) {
        const unsigned count = input.count;
        const char* const right = input.right;
        const char* const left = input.left;
        return str::bytes::CompareAsciiNoCasePrefix(left, right, count);
    }
    for (;;) {
        frame.leftByte = ReadByte(input.left);
        const unsigned leftByte = frame.leftByte;
        LocaleRecord* const leftLocale = frame.locale;
        frame.leftLower = LocaleCharacterEncoding::ToLower(leftLocale, leftByte);
        input.left = Next(input.left);
        frame.rightByte = ReadByte(input.right);
        const unsigned rightByte = frame.rightByte;
        LocaleRecord* const rightLocale = frame.locale;
        frame.rightLower = LocaleCharacterEncoding::ToLower(rightLocale, rightByte);
        input.right = Next(input.right);
        const unsigned remaining = input.count - 1u;
        input.count = remaining;
        if (remaining == 0 || frame.leftLower == 0 || frame.leftLower != frame.rightLower)
            break;
    }
    const unsigned left = static_cast<unsigned>(frame.leftLower);
    const unsigned right = static_cast<unsigned>(frame.rightLower);
    return std::bit_cast<int>(left - right);
}

__attribute__((noipa)) int LocaleNameText::ParseIncoming(
    volatile LocaleNameTextScratch& frame, volatile LocaleNameTextArguments& input) {
    frame.value = 0;
    for (;;) {
        frame.byte = SignedByte(ReadByte(input.text));
        const int byte = frame.byte;
        input.text = Next(input.text);
        if (byte == 0)
            break;
        if (frame.byte >= 'a' && frame.byte <= 'f')
            frame.byte = static_cast<signed char>(frame.byte - 0x27);
        else if (frame.byte >= 'A' && frame.byte <= 'F')
            frame.byte = static_cast<signed char>(frame.byte - 7);
        const unsigned value = frame.value;
        const int digit = frame.byte;
        frame.value = (value << 4u) + static_cast<unsigned>(digit) - 0x30u;
    }
    const unsigned value = frame.value;
    return std::bit_cast<int>(value);
}

__attribute__((noipa)) int LocaleNameText::LeadingIncoming(
    volatile LocaleNameTextScratch& frame, volatile LocaleNameTextArguments& input) {
    frame.value = 0;
    frame.byte = SignedByte(ReadByte(input.text));
    input.text = Next(input.text);
    while (IsLetter(frame.byte)) {
        frame.value = frame.value + 1u;
        frame.byte = SignedByte(ReadByte(input.text));
        input.text = Next(input.text);
    }
    const unsigned value = frame.value;
    return std::bit_cast<int>(value);
}

int LocaleNameText::IsCountryCandidate(unsigned short locale) {
    const auto* const table = reinterpret_cast<const volatile unsigned short*>(NFS_AT(rdata_008BE6BC));
    for (unsigned index = 0; index < 10u; ++index)
        if (locale == table[index])
            return 0;
    return 1;
}
} // namespace nfs::runtime
