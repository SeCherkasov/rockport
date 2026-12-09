#include "game/runtime/locale/character_encoding.h"
#include "game/runtime/locale/collation.h"
#include "game/string/byte_string.h"
#include "game/string/locale/text.h"
#include "game/runtime/locale/state.h"
#include "core/original.h"
#include "core/opaque.h"

namespace nfs::str {
namespace {
runtime::CodePageRecord* CurrentCodePage() {
    auto* data = runtime::LocaleState::ThreadSnapshot().codePage;
    if (data != runtime::MultibyteState::PublishedCodePage())
        data = runtime::LocaleState::RefreshCodePage();
    return data;
}
runtime::LocaleRecord* CurrentCharacterLocale() {
    auto* data = runtime::LocaleState::ThreadSnapshot().locale;
    if (data != runtime::LocaleState::PublishedSnapshot())
        data = runtime::LocaleState::Refresh();
    return data;
}
}

int LocaleText::CompareBounded(const char* left, const char* right,
                                unsigned count) {
    const runtime::CodePageRecord* const data = CurrentCodePage();
    if (count == 0) {
        return 0;
    }
    const int answer =
        runtime::LocaleCollation::Compare(
            data->locale, 1u, left, static_cast<int>(count), right,
            static_cast<int>(count), data->codePage);
    if (answer == 0) {
        return 0x7fffffff;
    }
    return answer - 2;
}

int LocaleText::CompareIgnoringCase(const char* left, const char* right) {
    runtime::LocaleRecord* const data = CurrentCharacterLocale();
    if (data->caseMapping == 0) {
        return bytes::CompareAsciiNoCase(left, right);
    }
    int a = 0;
    int b = 0;
    for (;;) {
        a = ::nfs::runtime::LocaleCharacterEncoding::ToLower(data, static_cast<unsigned char>(*left));
        ++left;
        b = ::nfs::runtime::LocaleCharacterEncoding::ToLower(data, static_cast<unsigned char>(*right));
        ++right;
        if (a == 0 || a != b) {
            break;
        }
    }
    return a - b;
}

char* LocaleText::FindCharacter(const char* text, int character) {
    const runtime::CodePageRecord* const info = CurrentCodePage();
    if (info->multibyte == 0) {
        return bytes::Find(text, character);
    }

    unsigned short current;
    for (;;) {
        current = static_cast<unsigned char>(*text);
        if (current == 0) {
            break;
        }

        if (info->IsLeadByte(static_cast<unsigned char>(current))) {
            ++text;
            if (static_cast<unsigned char>(*text) == 0) {
                return nullptr;
            }
            const int pair = static_cast<int>(current) * 0x100 +
                             static_cast<unsigned char>(*text);
            if (character == pair) {
                return const_cast<char*>(text - 1);
            }
        } else if (character == static_cast<int>(current)) {
            break;
        }
        ++text;
    }

    if (character == static_cast<int>(current)) {
        return const_cast<char*>(text);
    }
    return nullptr;
}
}
