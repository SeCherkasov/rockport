#include "game/runtime/locale/name_resolver.h"
#include "platform/imports.h"
#include "game/runtime/locale/name_text.h"
#include "game/runtime/locale/locale_resolution.h"
#include "game/runtime/locale/resolution_state.h"
#include "game/string/locale/text.h"
#include "game/string/byte_string.h"
#include "game/string/numbers/integer_parser.h"
#include "game/string/numbers/integer_text.h"
#include "core/opaque.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <bit>

namespace nfs::runtime {
struct __attribute__((may_alias)) LocaleResolutionArguments {
    LocaleNameRecord* request;
    unsigned short* ids;
    LocaleNameRecord* answer;
};
struct __attribute__((may_alias)) LocaleAliasArguments {
    const LocaleNameAlias* table;
    int last;
    const char* volatile* needle;
};
struct __attribute__((may_alias)) LocaleUsabilityArguments { unsigned long locale; int strict; };
struct __attribute__((may_alias)) LocaleTableArguments {
    unsigned long locale, query;
    char* buffer;
    int size;
};
struct __attribute__((may_alias)) LocaleCandidateScratch {
    unsigned long locale;
    char text[0x78];
    unsigned unk_7c;
    unsigned cookie;
};
static_assert(offsetof(LocaleCandidateScratch, text) == 4);
static_assert(offsetof(LocaleCandidateScratch, cookie) == 0x80);
static_assert(sizeof(LocaleCandidateScratch) == 0x84);
static_assert(sizeof(LocaleResolutionArguments) == 12);
static_assert(sizeof(LocaleAliasArguments) == 12);
static_assert(sizeof(LocaleUsabilityArguments) == 8);
static_assert(sizeof(LocaleTableArguments) == 16);
namespace {
using LocaleEnumeration = int(NFS_STDCALL*)(int(NFS_STDCALL*)(char*), unsigned long);
using IsValidCodePageFunction = int(NFS_STDCALL*)(unsigned);
using IsValidLocaleFunction = int(NFS_STDCALL*)(unsigned long, unsigned long);
struct LocaleResolverTokens {
    char norwegianNynorsk[0x14];
    char oemPage[4];
    char ansiPage[4];
};
static_assert(offsetof(LocaleResolverTokens, oemPage) == 0x14);
static_assert(offsetof(LocaleResolverTokens, ansiPage) == 0x18);
static_assert(sizeof(LocaleResolverTokens) == 0x1c);

const LocaleResolverTokens& ResolverTokens() {
    alignas(4) static constexpr LocaleResolverTokens tokens{"Norwegian-Nynorsk", "OCP", "ACP"};
    return tokens;
}

struct __attribute__((may_alias)) LocaleInformationRow {
    unsigned long locale;
    char localeText[8];
    const char* language;
    char abbreviatedLanguage[4];
    const char* country;
    char abbreviatedCountry[4];
    char oemPage[8];
    char ansiPage[8];
};
static_assert(offsetof(LocaleInformationRow, language) == 0xc);
static_assert(offsetof(LocaleInformationRow, country) == 0x14);
static_assert(offsetof(LocaleInformationRow, ansiPage) == 0x24);
static_assert(sizeof(LocaleInformationRow) == 0x2c);
// Native 0x008BE0D0..0x008BE574: all 27 rows, including the inline
// padding. Own storage avoids relying on separately copied data fragments;
// only the two string pointer fields are relocated to our read-only names.
const LocaleInformationRow fallbackInformation[] = {
    {0x040a, "040a", "Spanish - Traditional Sort", "ESP", "Spain", "ESP", "850", "1252"},
    {0x040b, "040b", "Finnish", "FIN", "Finland", "FIN", "850", "1252"},
    {0x040c, "040c", "French", "FRA", "France", "FRA", "850", "1252"},
    {0x040f, "040f", "Icelandic", "ISL", "Iceland", "ISL", "850", "1252"},
    {0x041d, "041d", "Swedish", "SVE", "Sweden", "SWE", "850", "1252"},
    {0x042d, "042d", "Basque", "EUQ", "Spain", "ESP", "850", "1252"},
    {0x080a, "080a", "Spanish", "ESM", "Mexico", "MEX", "850", "1252"},
    {0x080c, "080c", "French", "FRB", "Belgium", "BEL", "850", "1252"},
    {0x0c07, "0c07", "German", "DEA", "Austria", "AUT", "850", "1252"},
    {0x0c09, "0c09", "English", "ENA", "Australia", "AUS", "850", "1252"},
    {0x0c0a, "0c0a", "Spanish - Modern Sort", "ESN", "Spain", "ESP", "850", "1252"},
    {0x0c0c, "0c0c", "French", "FRC", "Canada", "CAN", "850", "1252"},
    {0x100a, "100a", "Spanish", "ESG", "Guatemala", "GTM", "850", "1252"},
    {0x100c, "100c", "French", "FRS", "Switzerland", "CHE", "850", "1252"},
    {0x140a, "140a", "Spanish", "ESC", "Costa Rica", "CRI", "850", "1252"},
    {0x140c, "140c", "French", "FRL", "Luxembourg", "LUX", "850", "1252"},
    {0x180a, "180a", "Spanish", "ESA", "Panama", "PAN", "850", "1252"},
    {0x1c09, "1c09", "English", "ENS", "South Africa", "ZAF", "437", "1252"},
    {0x1c0a, "1c0a", "Spanish", "ESD", "Dominican Republic", "DOM", "850", "1252"},
    {0x200a, "200a", "Spanish", "ESV", "Venezuela", "VEN", "850", "1252"},
    {0x240a, "240a", "Spanish", "ESO", "Colombia", "COL", "850", "1252"},
    {0x280a, "280a", "Spanish", "ESR", "Peru", "PER", "850", "1252"},
    {0x2c0a, "2c0a", "Spanish", "ESS", "Argentina", "ARG", "850", "1252"},
    {0x300a, "300a", "Spanish", "ESF", "Ecuador", "ECU", "850", "1252"},
    {0x340a, "340a", "Spanish", "ESL", "Chile", "CHL", "850", "1252"},
    {0x380a, "380a", "Spanish", "ESY", "Uruguay", "URY", "850", "1252"},
    {0x3c0a, "3c0a", "Spanish", "ESZ", "Paraguay", "PRY", "850", "1252"},
};
static_assert(sizeof(fallbackInformation) == 27u * 0x2cu);
// Native country/language aliases are sorted name-to-inline-abbreviation rows.
// RewriteAlias returns the address of replacement[0], so each abbreviation stays
// inside its owning row rather than becoming a separately interned string.
const LocaleNameAlias countryAliases[] = {
    {"america", "USA"},
    {"britain", "GBR"},
    {"china", "CHN"},
    {"czech", "CZE"},
    {"england", "GBR"},
    {"great britain", "GBR"},
    {"holland", "NLD"},
    {"hong-kong", "HKG"},
    {"new-zealand", "NZL"},
    {"nz", "NZL"},
    {"pr china", "CHN"},
    {"pr-china", "CHN"},
    {"puerto-rico", "PRI"},
    {"slovak", "SVK"},
    {"south africa", "ZAF"},
    {"south korea", "KOR"},
    {"south-africa", "ZAF"},
    {"south-korea", "KOR"},
    {"trinidad & tobago", "TTO"},
    {"uk", "GBR"},
    {"united-kingdom", "GBR"},
    {"united-states", "USA"},
    {"us", "USA"},
};
static_assert(sizeof(countryAliases) == 23u * sizeof(LocaleNameAlias));
const LocaleNameAlias languageAliases[] = {
    {"american", "ENU"},
    {"american english", "ENU"},
    {"american-english", "ENU"},
    {"australian", "ENA"},
    {"belgian", "NLB"},
    {"canadian", "ENC"},
    {"chh", "ZHH"},
    {"chi", "ZHI"},
    {"chinese", "CHS"},
    {"chinese-hongkong", "ZHH"},
    {"chinese-simplified", "CHS"},
    {"chinese-singapore", "ZHI"},
    {"chinese-traditional", "CHT"},
    {"dutch-belgian", "NLB"},
    {"english-american", "ENU"},
    {"english-aus", "ENA"},
    {"english-belize", "ENL"},
    {"english-can", "ENC"},
    {"english-caribbean", "ENB"},
    {"english-ire", "ENI"},
    {"english-jamaica", "ENJ"},
    {"english-nz", "ENZ"},
    {"english-south africa", "ENS"},
    {"english-trinidad y tobago", "ENT"},
    {"english-uk", "ENG"},
    {"english-us", "ENU"},
    {"english-usa", "ENU"},
    {"french-belgian", "FRB"},
    {"french-canadian", "FRC"},
    {"french-luxembourg", "FRL"},
    {"french-swiss", "FRS"},
    {"german-austrian", "DEA"},
    {"german-lichtenstein", "DEC"},
    {"german-luxembourg", "DEL"},
    {"german-swiss", "DES"},
    {"irish-english", "ENI"},
    {"italian-swiss", "ITS"},
    {"norwegian", "NOR"},
    {"norwegian-bokmal", "NOR"},
    {"norwegian-nynorsk", "NON"},
    {"portuguese-brazilian", "PTB"},
    {"spanish-argentina", "ESS"},
    {"spanish-bolivia", "ESB"},
    {"spanish-chile", "ESL"},
    {"spanish-colombia", "ESO"},
    {"spanish-costa rica", "ESC"},
    {"spanish-dominican republic", "ESD"},
    {"spanish-ecuador", "ESF"},
    {"spanish-el salvador", "ESE"},
    {"spanish-guatemala", "ESG"},
    {"spanish-honduras", "ESH"},
    {"spanish-mexican", "ESM"},
    {"spanish-modern", "ESN"},
    {"spanish-nicaragua", "ESI"},
    {"spanish-panama", "ESA"},
    {"spanish-paraguay", "ESZ"},
    {"spanish-peru", "ESR"},
    {"spanish-puerto rico", "ESU"},
    {"spanish-uruguay", "ESY"},
    {"spanish-venezuela", "ESV"},
    {"swedish-finland", "SVF"},
    {"swiss", "DES"},
    {"uk", "ENG"},
    {"us", "ENU"},
    {"usa", "ENU"},
};
static_assert(sizeof(languageAliases) == 65u * sizeof(LocaleNameAlias));
volatile ResolutionState& State() {
    return LocaleNameResolutionState();
}
LocaleInfoFunction LocaleInfo() { return State().info; }
unsigned long LanguageQuery() { return State().abbreviatedLanguage != 0 ? 3ul : 0x1001ul; }
unsigned long CountryQuery() { return State().abbreviatedCountry != 0 ? 7ul : 0x1002ul; }
unsigned char ReadByte(const char* text) { return *reinterpret_cast<const volatile unsigned char*>(text); }
char* Field(LocaleNameRecord* record, unsigned offset) {
    return reinterpret_cast<char*>(reinterpret_cast<unsigned>(record) + offset);
}
using AliasWord = unsigned short __attribute__((may_alias));
void StoreId(unsigned short* ids, unsigned offset, unsigned short value) {
    *reinterpret_cast<volatile AliasWord*>(reinterpret_cast<unsigned>(ids) + offset) = value;
}
unsigned short ReadId(const unsigned short* ids) {
    return *reinterpret_cast<const volatile AliasWord*>(ids);
}
const volatile LocaleNameAlias* AliasAt(const LocaleNameAlias* table, int index) {
    return reinterpret_cast<const volatile LocaleNameAlias*>(reinterpret_cast<unsigned>(table) +
        static_cast<unsigned>(index) * 8u);
}
bool LanguageHasExactPrefixLength() {
    const unsigned length = str::bytes::Length(State().languageText);
    return length == static_cast<unsigned>(State().languagePrefix);
}
int SignedHalf(unsigned wrappedSum) { return std::bit_cast<int>(wrappedSum) / 2; }
const volatile LocaleInformationRow& InformationRow(int index) {
    return fallbackInformation[index];
}
const char* RowText(int index, unsigned offset) {
    return reinterpret_cast<const char*>(&fallbackInformation[index]) + offset;
}
} // namespace
void LocaleNameResolver::EnumerateRequestedLanguage() {
    if (State().countryText != nullptr && ReadByte(State().countryText) != 0)
        EnumerateLanguageAndCountry();
    else
        EnumerateLanguage();
}
int LocaleNameResolver::ResolveIncoming(const volatile LocaleResolutionArguments& input) {
    if (State().info == nullptr) {
        LocaleInfoFunction hook;
        if (*reinterpret_cast<const volatile int*>(NFS_AT(bss_009BAA20)) == 2)
            hook = *reinterpret_cast<LocaleInfoFunction const volatile*>(NFS_IMPORT_AT(GetLocaleInfoA));
        else
            hook = &LocaleNameResolver::TableInfo;
        State().info = hook;
    }
    if (input.request == nullptr) {
        LocaleResolution::UseUserDefault();
    } else {
        State().languageText = Field(input.request, 0);
        State().countryText = Field(input.request, 0x40);
        if (State().countryText != nullptr && ReadByte(State().countryText) != 0)
            RewriteAlias(countryAliases,
                         0x16, &State().countryText);
        State().flags = 0;
        if (State().languageText != nullptr && ReadByte(State().languageText) != 0) {
            EnumerateRequestedLanguage();
            if (State().flags == 0 && RewriteAlias(
                    languageAliases,
                    0x40, &State().languageText) != 0)
                EnumerateRequestedLanguage();
        } else if (State().countryText != nullptr && ReadByte(State().countryText) != 0) {
            EnumerateCountry();
        } else {
            LocaleResolution::UseUserDefault();
        }
    }
    if (State().flags == 0)
        return 0;
    // Addition is raw32 even when the request pointer is null.
    const int codePage = ResolveCodePage(Field(input.request, 0x80));
    if (codePage == 0 || (*reinterpret_cast<IsValidCodePageFunction const volatile*>(
            NFS_IMPORT_AT(IsValidCodePage)))(static_cast<unsigned short>(codePage)) == 0)
        return 0;
    if ((*reinterpret_cast<IsValidLocaleFunction const volatile*>(NFS_IMPORT_AT(IsValidLocale)))(
            State().language, 1) == 0)
        return 0;
    if (input.ids != nullptr) {
        StoreId(input.ids, 0, static_cast<unsigned short>(State().language));
        StoreId(input.ids, 2, static_cast<unsigned short>(State().country));
        StoreId(input.ids, 4, static_cast<unsigned short>(codePage));
    }
    if (input.answer != nullptr) {
        // The IDs pointer is required here even if its earlier publication was skipped.
        if (ReadId(input.ids) == 0x814) {
            str::bytes::Copy(Field(input.answer, 0), ResolverTokens().norwegianNynorsk);
        } else if (LocaleInfo()(State().language, 0x1001, Field(input.answer, 0), 0x40) == 0) {
            return 0;
        }
        if (LocaleInfo()(State().country, 0x1002, Field(input.answer, 0x40), 0x40) == 0)
            return 0;
        str::numbers::FormatSigned(codePage, Field(input.answer, 0x80), 10);
    }
    return 1;
}

// pointer holds, and on a hit the pointer is moved to the abbreviation stored
// beside it. Answers whether the search hit.
int LocaleNameResolver::RewriteAliasIncoming(volatile LocaleAliasArguments& input) {
    int order = 1;
    int first = 0;
    while (first <= input.last && order != 0) {
        const int middle = SignedHalf(static_cast<unsigned>(first) +
                                      static_cast<unsigned>(input.last));
        const char* const fullName = AliasAt(input.table, middle)->name;
        const char* const needle = *input.needle;
        order = str::LocaleText::CompareIgnoringCase(needle, fullName);
        if (order == 0) {
            const char* const abbreviation = reinterpret_cast<const char*>(
                reinterpret_cast<unsigned>(input.table) + static_cast<unsigned>(middle) * 8u + 4u);
            *input.needle = abbreviation;
        } else if (order < 0) {
            input.last = std::bit_cast<int>(static_cast<unsigned>(middle) - 1u);
        } else {
            first = std::bit_cast<int>(static_cast<unsigned>(middle) + 1u);
        }
    }
    return order == 0 ? 1 : 0;
}

// Enumerate locales matching both language and country.
//
// A three-letter name is an abbreviation and is matched whole; anything longer
// is matched against however many letters it opens with, which is what makes
// "Eng" find "English". The bookkeeping at the end throws the answer away
// unless the pass found a language, a country and a code page all three.
void LocaleNameResolver::EnumerateLanguageAndCountry() {
    State().abbreviatedLanguage =
        ::nfs::str::bytes::Length(
            State().languageText) == 3
            ? 1
            : 0;
    State().abbreviatedCountry =
        ::nfs::str::bytes::Length(
            State().countryText) == 3
            ? 1
            : 0;
    State().language = 0;

    int prefix;
    if (State().abbreviatedLanguage != 0) {
        prefix = 2;
    } else {
        prefix = LocaleNameText::LeadingLetters(
            State().languageText);
    }
    State().languagePrefix = prefix;

    (*reinterpret_cast<LocaleEnumeration const volatile*>(NFS_IMPORT_AT(EnumSystemLocalesA)))(
        &LocaleNameResolver::AcceptLanguageAndCountry, 1);

    if ((State().flags & 0x100) == 0 ||
        (State().flags & 0x200) == 0 ||
        (State().flags & 0x7) == 0) {
        State().flags = 0;
    }
}

// Test one enumerated locale, named by its hexadecimal ID.
//
// Three bits are what the pass is after -- 1 says a code page was accepted, 2
// says an abbreviated language matched, 4 says a full one did; 0x100 and 0x200
// say the language and the country were seen at all. The exact country match
// sets 0x304 in one go and stops the search for this candidate.
//
// A zero answer stops the enumeration, so the failure paths answer one and
// clear the flags instead.
int LocaleNameResolver::AcceptLanguageAndCountryWorker(char* name, volatile LocaleCandidateScratch& scratch) {
    char* const text = reinterpret_cast<char*>(reinterpret_cast<unsigned>(&scratch) + 4u);
    scratch.locale = static_cast<unsigned long>(
        LocaleNameText::ParseIdentifier(name));

    if (LocaleInfo()(scratch.locale, CountryQuery(), text, 0x78) == 0) {
        State().flags = 0;
        return 1;
    }

    if (::nfs::str::LocaleText::CompareIgnoringCase(
            State().countryText, text) == 0) {
        if (LocaleInfo()(scratch.locale, LanguageQuery(), text, 0x78) == 0) {
            State().flags = 0;
            return 1;
        }

        if (::nfs::str::LocaleText::CompareIgnoringCase(
                State().languageText, text) == 0) {
            State().flags = State().flags | 0x304;
            State().country = scratch.locale;
            State().language =
                State().country;
        } else if ((State().flags & 0x2) == 0) {
            if (State().languagePrefix != 0 &&
                LocaleNameText::ComparePrefix(
                    State().languageText, text,
                    State().languagePrefix) == 0) {
                State().flags = State().flags | 0x2;
                State().country = scratch.locale;
                const unsigned length = str::bytes::Length(State().languageText);
                if (length == static_cast<unsigned>(State().languagePrefix)) {
                    State().language = scratch.locale;
                }
            } else if ((State().flags & 0x1) == 0 &&
                       LocaleNameText::IsCountryCandidate(
                           static_cast<unsigned short>(scratch.locale)) != 0) {
                State().flags = State().flags | 0x1;
                State().country = scratch.locale;
            }
        }
    }

    if ((State().flags & 0x300) != 0x300) {
        if (LocaleInfo()(scratch.locale, LanguageQuery(), text, 0x78) == 0) {
            State().flags = 0;
            return 1;
        }

        if (::nfs::str::LocaleText::CompareIgnoringCase(
                State().languageText, text) == 0) {
            State().flags = State().flags | 0x200;
            if (State().abbreviatedLanguage != 0) {
                State().flags = State().flags | 0x100;
                if (State().language == 0) {
                    State().language = scratch.locale;
                }
            } else if (State().languagePrefix != 0 &&
                       LanguageHasExactPrefixLength()) {
                if (LocaleNameResolver::IsUsable(scratch.locale, 1) != 0) {
                    State().flags = State().flags | 0x100;
                    if (State().language ==
                        0) {
                        State().language = scratch.locale;
                    }
                }
            } else {
                State().flags = State().flags | 0x100;
                if (State().language == 0) {
                    State().language = scratch.locale;
                }
            }
        } else if (State().abbreviatedLanguage == 0 &&
                   State().languagePrefix != 0 &&
                   LocaleNameText::ComparePrefix(
                       State().languageText, text,
                       State().languagePrefix) ==
                       0 &&
                   LocaleNameResolver::IsUsable(scratch.locale, 0) != 0) {
            State().flags = State().flags | 0x100;
            if (State().language == 0) {
                State().language = scratch.locale;
            }
        }
    }

    return (State().flags & 0x4) == 0 ? 1 : 0;
}

// Enumerate locales when only a language was requested.
void LocaleNameResolver::EnumerateLanguage() {
    const int threeLetters =
        ::nfs::str::bytes::Length(
            State().languageText) == 3
            ? 1
            : 0;
    State().abbreviatedLanguage = threeLetters;

    int prefix;
    if (threeLetters != 0) {
        prefix = 2;
    } else {
        prefix = LocaleNameText::LeadingLetters(
            State().languageText);
    }
    State().languagePrefix = prefix;

    (*reinterpret_cast<LocaleEnumeration const volatile*>(NFS_IMPORT_AT(EnumSystemLocalesA)))(&LocaleNameResolver::AcceptLanguage,
                                                        1);

    if ((State().flags & 0x4) == 0) {
        State().flags = 0;
    }
}

//
// An exact name is taken as it stands when it was given in three letters,
// and otherwise only if the locale survives 0x007E3310 -- a full name may
// belong to a language Windows knows under an id whose own abbreviation does
// not lead back to it. A name that only matches on its opening letters is
// checked the same way with the weaker of the two rules.
int LocaleNameResolver::AcceptLanguageWorker(char* name, volatile LocaleCandidateScratch& scratch) {
    char* const text = reinterpret_cast<char*>(reinterpret_cast<unsigned>(&scratch) + 4u);
    scratch.locale = static_cast<unsigned long>(
        LocaleNameText::ParseIdentifier(name));

    if (LocaleInfo()(scratch.locale, LanguageQuery(), text, 0x78) == 0) {
        State().flags = 0;
        return 1;
    }

    if (::nfs::str::LocaleText::CompareIgnoringCase(
            State().languageText, text) == 0) {
        if (State().abbreviatedLanguage != 0 ||
            LocaleNameResolver::IsUsable(scratch.locale, 1) != 0) {
            State().country = scratch.locale;
            State().language =
                State().country;
            State().flags = State().flags | 0x4;
        }
    } else if (State().abbreviatedLanguage == 0 &&
               State().languagePrefix != 0 &&
               LocaleNameText::ComparePrefix(
                   State().languageText, text,
                   State().languagePrefix) == 0 &&
               LocaleNameResolver::IsUsable(scratch.locale, 0) != 0) {
        State().country = scratch.locale;
        State().language =
            State().country;
        State().flags = State().flags | 0x4;
    }

    return (State().flags & 0x4) == 0 ? 1 : 0;
}

// Country matching always compares the whole name.
void LocaleNameResolver::EnumerateCountry() {
    State().abbreviatedCountry =
        ::nfs::str::bytes::Length(
            State().countryText) == 3
            ? 1
            : 0;

    (*reinterpret_cast<LocaleEnumeration const volatile*>(NFS_IMPORT_AT(EnumSystemLocalesA)))(&LocaleNameResolver::AcceptCountry,
                                                        1);

    if ((State().flags & 0x4) == 0) {
        State().flags = 0;
    }
}

// Country callbacks apply the native locale-identifier preference list.
int LocaleNameResolver::AcceptCountryWorker(char* name, volatile LocaleCandidateScratch& scratch) {
    char* const text = reinterpret_cast<char*>(reinterpret_cast<unsigned>(&scratch) + 4u);
    scratch.locale = static_cast<unsigned long>(
        LocaleNameText::ParseIdentifier(name));

    if (LocaleInfo()(scratch.locale, CountryQuery(), text, 0x78) == 0) {
        State().flags = 0;
        return 1;
    }

    if (::nfs::str::LocaleText::CompareIgnoringCase(
            State().countryText, text) == 0 &&
        LocaleNameText::IsCountryCandidate(
            static_cast<unsigned short>(scratch.locale)) != 0) {
        State().country = scratch.locale;
        State().language =
            State().country;
        State().flags = State().flags | 0x4;
    }

    return (State().flags & 0x4) == 0 ? 1 : 0;
}

// Resolve the code-page clause. An empty clause and the word "ACP" both mean the machine's ANSI
// code page, "OCP" its OEM one, and anything else is already a number.
int LocaleNameResolver::ResolveCodePageIncoming(char* volatile& text, char* buffer) {
    if (text == nullptr || ReadByte(text) == 0 ||
        str::bytes::Compare(text, ResolverTokens().ansiPage) == 0) {
        if (LocaleInfo()(State().country, 0x1004, buffer, 8) == 0)
            return 0;
        text = buffer;
    } else if (str::bytes::Compare(text, ResolverTokens().oemPage) == 0) {
        if (LocaleInfo()(State().country, 0x0b, buffer, 8) == 0)
            return 0;
        text = buffer;
    }
    return str::numbers::IntegerParser::Decimal32(text);
}

//
// The id is reduced to its primary language with the neutral sublanguage --
// `(id & 0x3ff) | 0x400` -- and the abbreviation of that neutral locale is
// read back. An id that leads back to itself is good. One that does not is
// still good unless the caller insisted, and even then it is good when the
// language name it came from is not all letters: a name like "chinese-simple"
// carries a qualifier past the letters, and the qualifier is exactly what the
// neutral id has lost.
int LocaleNameResolver::IsUsableIncoming(const volatile LocaleUsabilityArguments& input,
                                         volatile LocaleCandidateScratch& scratch) {
    char* const text = reinterpret_cast<char*>(reinterpret_cast<unsigned>(&scratch) + 4u);
    scratch.locale = static_cast<unsigned short>((input.locale & 0x3ffu) | 0x400u);
    if (LocaleInfo()(scratch.locale, 1, text, 0x78) == 0)
        return 0;
    const unsigned long parsed = static_cast<unsigned long>(LocaleNameText::ParseIdentifier(text));
    if (input.locale != parsed && input.strict != 0) {
        const unsigned prefix = static_cast<unsigned>(LocaleNameText::LeadingLetters(
            State().languageText));
        if (prefix == str::bytes::Length(State().languageText))
            return 0;
    }
    return 1;
}

// Fallback locale information uses the table at 0x008BE0D0 --
// twenty-seven rows of 0x2C bytes, sorted by the locale id in the first dword
// -- for the seven queries the resolver above ever asks. A row holds four of
// the answers inline and two behind pointers, and the layout was read off the
// six load sites rather than assumed:
//
//   LCTYPE 1      +0x04, inline ("040a" at 0x008BE0D4 for the first row)
//   LCTYPE 0x1001 +0x0C, pointer
//   LCTYPE 3      +0x10, inline
//   LCTYPE 0x1002 +0x14, pointer
//   LCTYPE 7      +0x18, inline
//   LCTYPE 0x0B   +0x1C, inline
//   LCTYPE 0x1004 +0x24, inline ("1252" at 0x008BE0F4)
//
// Anything the table does not answer -- another query, a locale that is not
// in it, or a buffer that cannot hold at least one byte -- falls through to
// the real import.
int LocaleNameResolver::TableInfoIncoming(const volatile LocaleTableArguments& input) {
    int first = 0, last = 0x1a;
    const char* answer = nullptr;
    while (first <= last) {
        const int middle = (first + last) / 2;
        const volatile LocaleInformationRow& row = InformationRow(middle);
        if (input.locale != row.locale) {
            if (input.locale < row.locale) last = middle - 1;
            else first = middle + 1;
            continue;
        }
        switch (input.query) {
            case 1: answer = RowText(middle, 4); break;
            case 0x1001: answer = row.language; break;
            case 3: answer = RowText(middle, 0x10); break;
            case 0x1002: answer = row.country; break;
            case 7: answer = RowText(middle, 0x18); break;
            case 0x0b: answer = RowText(middle, 0x1c); break;
            case 0x1004: answer = RowText(middle, 0x24); break;
        }
        if (answer == nullptr || input.size < 1)
            break;
        str::bytes::CopyPadded(input.buffer, answer, static_cast<unsigned>(input.size) - 1u);
        // The callback may change either true incoming cell, including by buffer alias.
        *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned>(input.buffer) +
            static_cast<unsigned>(input.size) - 1u) = 0;
        return 1;
    }
    return (*reinterpret_cast<LocaleInfoFunction const volatile*>(NFS_IMPORT_AT(GetLocaleInfoA)))(
        input.locale, input.query, input.buffer, input.size);
}


} // namespace nfs::runtime
