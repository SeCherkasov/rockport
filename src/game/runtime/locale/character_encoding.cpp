#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/runtime/locale/text_classification.h"
#include "game/runtime/locale/character_encoding.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/locale/text_mapping.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
struct __attribute__((may_alias)) CharacterEncodingView {
    unsigned referenceCount;
    unsigned codePage;
    unsigned char unk_08[0x0c];
    unsigned mappingLocale;
    unsigned char unk_18[0x0c];
    int asciiCompatible;
    int maximumCharacterBytes;
    unsigned char unk_2c[0x1c];
    const unsigned short* classes;
};
static_assert(offsetof(CharacterEncodingView, codePage) == 0x04);
static_assert(offsetof(CharacterEncodingView, mappingLocale) == 0x14);
static_assert(offsetof(CharacterEncodingView, asciiCompatible) == 0x24);
static_assert(offsetof(CharacterEncodingView, maximumCharacterBytes) == 0x28);
static_assert(offsetof(CharacterEncodingView, classes) == 0x48);
const volatile CharacterEncodingView* Locale(volatile unsigned* words) {
    return reinterpret_cast<const volatile CharacterEncodingView*>(words[0]);
}
int Character(volatile unsigned* words) { return static_cast<int>(words[1]); }
int TableClass(volatile unsigned* words) {
    const unsigned short* const classes = Locale(words)->classes;
    return classes[Character(words)] & static_cast<int>(words[2]);
}
// Bit15 marks a lead byte. This preserves the original one/two-byte packing;
// a zero terminator is present but is not part of the conversion's length.
int Encode(volatile unsigned* words, char (&text)[3]) {
    const unsigned lead = (words[1] >> 8) & 0xffu;
    const unsigned short* const classes = Locale(words)->classes;
    if ((classes[lead] & 0x8000u) != 0) {
        text[0] = static_cast<char>((words[1] >> 8) & 0xffu);
        text[1] = static_cast<char>(words[1]);
        text[2] = 0;
        return 2;
    }
    text[0] = static_cast<char>(words[1]);
    text[1] = 0;
    return 1;
}
}
int LocaleCharacterEncoding::ClassifySingleIncoming(volatile unsigned* words) {
    if (words[1] + 1u > 0x100u) {
        const int reply = ::nfs::runtime::DiagnosticReport::Report(2,
            reinterpret_cast<const char*>(NFS_AT(rdata_008BD124)), 0x44, nullptr,
            reinterpret_cast<const char*>(NFS_AT(rdata_008BD130)));
        if (reply == 1) asm volatile("int3" : : : "memory");
    }
    // The assertion may return or call back; all three original formals are
    // read after it. The native path continues with the table lookup.
    return TableClass(words);
}
int LocaleCharacterEncoding::ClassifyMultibyteIncoming(volatile unsigned* words) {
    if (words[1] + 1u <= 0x100u) return TableClass(words);
    char text[3];
    const int length = Encode(words, text);
    unsigned short answer;
    const int converted = LocaleTextClassification::Classify(1, text, length, &answer,
        Locale(words)->codePage, Locale(words)->mappingLocale, 1);
    if (converted == 0) return 0;
    return answer & static_cast<int>(words[2]);
}
int LocaleCharacterEncoding::ClassifyCurrentIncoming(const volatile int* words) {
    LocaleRecord* const locale = LocaleState::Current();
    // 0x007D46F2 reads both caller-owned arguments only after locale refresh.
    const int mask = words[1];
    const int character = words[0];
    return ClassifyMultibyte(locale, character, mask);
}

int LocaleCharacterEncoding::MapCase(volatile unsigned* words, unsigned flags,
                                     int mask, int first, int last, int adjustment) {
    if (Locale(words)->mappingLocale == 0 ||
        (Locale(words)->asciiCompatible != 0 && words[1] <= 0x7fu)) {
        const int character = Character(words);
        return character >= first && character <= last
            ? character + adjustment : character;
    }
    if (words[1] < 0x100u) {
        void* const locale = reinterpret_cast<void*>(words[0]);
        const int classified = Locale(words)->maximumCharacterBytes > 1
            ? ClassifyMultibyte(locale, Character(words), mask)
            : ClassifySingleByte(locale, Character(words), mask);
        if (classified == 0) return Character(words);
    }
    char source[3];
    const int length = Encode(words, source);
    char mapped[4];
    const int count = LocaleTextMapping::Map(Locale(words)->mappingLocale,
        flags, source, length, mapped, 3, Locale(words)->codePage, 1);
    if (count == 0) return Character(words);
    if (count == 1) return static_cast<unsigned char>(mapped[0]);
    return (static_cast<unsigned char>(mapped[0]) << 8) |
           static_cast<unsigned char>(mapped[1]);
}
int LocaleCharacterEncoding::LowerIncoming(volatile unsigned* words) {
    return MapCase(words, 0x100u, 1, 'A', 'Z', 0x20);
}
int LocaleCharacterEncoding::UpperIncoming(volatile unsigned* words) {
    return MapCase(words, 0x200u, 2, 'a', 'z', -0x20);
}
} // namespace nfs::runtime
