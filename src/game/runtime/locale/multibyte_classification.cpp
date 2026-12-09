#include "game/runtime/locale/multibyte_tables.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "game/runtime/locale/text_classification.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/locale/text_mapping.h"
#include "game/runtime/locale/code_page_selection.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>

namespace nfs::runtime {
namespace {
template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

// 0x00890244 -- GetCPInfo, the import slot. The cell holds the address of the
// function; it is read, not called.
struct ByteRange { unsigned char first; unsigned char last; };
struct CodePageInfo {
    unsigned maxCharacterBytes;
    unsigned char defaultCharacter[2];
    ByteRange leadRanges[6];
    unsigned char padding[2];
};
static_assert(sizeof(CodePageInfo) == 0x14);
static_assert(offsetof(CodePageInfo, leadRanges) == 6);
struct CodePageDefinition {
    int page;
    unsigned short localeRanges[6];
    ByteRange kindRanges[4][4];
};
static_assert(sizeof(ByteRange) == 2);
static_assert(sizeof(CodePageDefinition) == 0x30);
static_assert(offsetof(CodePageDefinition, kindRanges) == 0x10);
using CodePageInfoFn = int NFS_STDCALL(int codepage, CodePageInfo* info);

constexpr unsigned char kKindMasks[] = {0x01, 0x02, 0x04, 0x08};
constexpr CodePageDefinition kBuiltInPages[] = {
    {932, {0x8260, 0x8279, 0x0021, 0x0000, 0x0000, 0x0000},
     {{{0xA6, 0xDF}}, {{0xA1, 0xA5}}, {{0x81, 0x9F}, {0xE0, 0xFC}}, {{0x40, 0x7E}, {0x80, 0xFC}}}},
    {936, {0xA3C1, 0xA3DA, 0x0020, 0x0000, 0x0000, 0x0000},
     {{}, {}, {{0x81, 0xFE}}, {{0x40, 0xFE}}}},
    {949, {0xA3C1, 0xA3DA, 0x0020, 0x0000, 0x0000, 0x0000},
     {{}, {}, {{0x81, 0xFE}}, {{0x41, 0xFE}}}},
    {950, {0xA2CF, 0xA2E4, 0x001A, 0xA2E5, 0xA2E8, 0x005B},
     {{}, {}, {{0x81, 0xFE}}, {{0x40, 0x7E}, {0xA1, 0xFE}}}},
    {1361, {0xDA51, 0xDA5E, 0x0020, 0xDA5F, 0xDA6A, 0x0032},
     {{}, {}, {{0x81, 0xD3}, {0xD8, 0xDE}, {0xE0, 0xF9}}, {{0x31, 0x7E}, {0x81, 0xFE}}}},
};

constexpr auto kFallbackAllowed = NFS_DATA_LOCATION(bss_009BAE84);

}

void MultibyteTables::PublishCaseMap() {
    const unsigned cookie = Global<unsigned>(NFS_ADDR(::nfs::runtime::SecurityCookieWord()));

    // CPINFO: the largest character in bytes, the default character, and the
    // lead-byte ranges from +6 on. The frame reserves 0x14 for it.
    CodePageInfo info;
    char plain[0x100];
    char lowered[0x100];
    char raised[0x100];
    unsigned short kinds[0x100];

    if (Global<CodePageInfoFn*>(NFS_IMPORT_AT(GetCPInfo))(storage_.codePage, &info) == 1) {
        for (unsigned code = 0; code < 0x100u; ++code) {
            plain[code] = static_cast<char>(static_cast<unsigned char>(code));
        }
        plain[0] = ' ';

        for (const ByteRange* range = info.leadRanges; range->first != 0; ++range) {
            for (unsigned code = range->first; code <= range->last; ++code) {
                plain[code] = ' ';
            }
        }

        LocaleTextClassification::Classify(1, plain, 0x100, kinds,
            static_cast<unsigned>(storage_.codePage),
            static_cast<unsigned>(storage_.locale), 0);
        LocaleTextMapping::Map(storage_.locale, 0x100u,
                                               plain, 0x100, lowered, 0x100,
                                               storage_.codePage, 0);
        LocaleTextMapping::Map(storage_.locale, 0x200u,
                                               plain, 0x100, raised, 0x100,
                                               storage_.codePage, 0);

        for (unsigned code = 0; code < 0x100u; ++code) {
            if ((kinds[code] & 1u) != 0) {
                storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x10u);
                storage_.caseMap[code] = lowered[code];
            } else if ((kinds[code] & 2u) != 0) {
                storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x20u);
                storage_.caseMap[code] = raised[code];
            } else {
                storage_.caseMap[code] = 0;
            }
        }
    } else {
        for (unsigned code = 0; code < 0x100u; ++code) {
            if (code >= 0x41u && code <= 0x5au) {
                storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x10u);
                storage_.caseMap[code] = static_cast<char>(code + 0x20u);
            } else if (code >= 0x61u && code <= 0x7au) {
                storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x20u);
                storage_.caseMap[code] = static_cast<char>(code - 0x20u);
            } else {
                storage_.caseMap[code] = 0;
            }
        }
    }

    StackCookie::CheckNative(cookie);
}

// 0x007DD4D0, 746 bytes. cdecl, bare `ret`, one argument, answers nought on
// success and -1 when the page is not one the system knows.
//
// Put a code page in force. Nought means the plain `C` page and is handed
// straight to 0x007DD840.
//
// Three answers are possible for anything else. A page in the built-in table
// is taken from it: the kind table is cleared and the four range groups of
// that entry are walked, each group setting its own bit, and the six words
// are copied across. A page the system knows but the table does not is asked
// about with GetCPInfo: its lead ranges set 0x04, every code from 1 to 254
// gets 0x08, and the six words are cleared. A page neither knows falls back
// to the `C` page when 0x009BAE84 allows it and is refused otherwise.
//
// The kind table is cleared over 0x101 bytes, including the leading EOF entry.
int MultibyteTables::ApplySelection(const volatile int& codepage) {
    const unsigned cookie = Global<unsigned>(NFS_ADDR(::nfs::runtime::SecurityCookieWord()));
    int answer;

    if (codepage == 0) {
        runtime::MultibyteTables::ResetSingleByte();
        PublishCaseMap();
        StackCookie::CheckNative(cookie);
        return 0;
    }

    for (const auto& definition : kBuiltInPages) {
        if (definition.page != codepage) {
            continue;
        }

        storage_.ClearClassification();

        for (unsigned group = 0; group < 4u; ++group) {
            const unsigned char bit = kKindMasks[group];
            for (const ByteRange* range = definition.kindRanges[group];
                 range->first != 0 && range->last != 0; ++range) {
                for (unsigned code = range->first; code <= range->last; ++code) {
                    storage_.KindOf(code) = static_cast<unsigned char>(
                        storage_.KindOf(code) | bit);
                }
            }
        }

        storage_.codePage = codepage;
        storage_.wideCharacters = 1;
        storage_.locale =
            __builtin_bit_cast(int, runtime::CodePageSelection::Language(
                    static_cast<unsigned>(storage_.codePage)));

        for (unsigned word = 0; word < 6u; ++word) {
            storage_.localeRanges[word] = definition.localeRanges[word];
        }

        PublishCaseMap();
        StackCookie::CheckNative(cookie);
        return 0;
    }

    CodePageInfo info;

    if (Global<CodePageInfoFn*>(NFS_IMPORT_AT(GetCPInfo))(codepage, &info) == 1) {
        storage_.ClearClassification();

        storage_.codePage = codepage;
        storage_.locale = 0;

        if (info.maxCharacterBytes > 1u) {
            for (const ByteRange* range = info.leadRanges;
                 range->first != 0 && range->last != 0; ++range) {
                for (unsigned code = range->first; code <= range->last; ++code) {
                    storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x04u);
                }
            }
            for (unsigned code = 1; code < 0xffu; ++code) {
                storage_.KindOf(code) = static_cast<unsigned char>(storage_.KindOf(code) | 0x08u);
            }
            storage_.locale =
                __builtin_bit_cast(int, runtime::CodePageSelection::Language(
                    static_cast<unsigned>(storage_.codePage)));
            storage_.wideCharacters = 1;
        } else {
            storage_.wideCharacters = 0;
        }

        storage_.ClearRanges();

        PublishCaseMap();
        answer = 0;
    } else if (Global<int>(NFS_LOCATION_ADDRESS(kFallbackAllowed)) != 0) {
        runtime::MultibyteTables::ResetSingleByte();
        PublishCaseMap();
        answer = 0;
    } else {
        answer = -1;
    }

    StackCookie::CheckNative(cookie);
    return answer;
}

} // namespace nfs::runtime
