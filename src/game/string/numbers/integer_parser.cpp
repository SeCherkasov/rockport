#include "game/runtime/locale/character_encoding.h"
#include "game/runtime/locale/characters.h"
#include "game/string/numbers/integer_parser.h"
#include "game/runtime/locale/state.h"
#include "game/runtime/thread_errors.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include <bit>

namespace nfs::str::numbers {
namespace {
runtime::LocaleRecord* CurrentLocale() {
    runtime::LocaleRecord* locale = runtime::LocaleState::ThreadSnapshot().locale;
    if (locale != runtime::LocaleState::Published()) {
        locale = runtime::LocaleState::Refresh();
    }
    return locale;
}

int IsSpace(runtime::LocaleRecord* locale, unsigned char character) {
    // This classification-mode field remains owned by the locale providers.
    // Read it again on each test, after any preceding classification call.
    if (*OpaqueAt<const int>(reinterpret_cast<unsigned>(locale) + 0x28) > 1) {
        return ::nfs::runtime::LocaleCharacterEncoding::ClassifyMultibyte(locale, character, 8);
    }
    return ::nfs::runtime::LocaleCharacterEncoding::ClassifySingleByte(locale, character, 8);
}

unsigned ReadDecimal(const char* text) {
    runtime::LocaleRecord* locale = CurrentLocale();
    while (IsSpace(locale, static_cast<unsigned char>(*text)) != 0) {
        ++text;
    }
    int character = static_cast<unsigned char>(*text);
    ++text;
    const int sign = character;
    if (character == '-' || character == '+') {
        character = static_cast<unsigned char>(*text);
        ++text;
    }
    unsigned number = 0;
    for (;;) {
        const int digit =
            (character >= '0' && character <= '9') ? character - '0' : -1;
        if (digit == -1) {
            break;
        }
        // The original multiply/add wraps at the accumulator's word width.
        number = number * 10u + static_cast<unsigned>(digit);
        character = static_cast<unsigned char>(*text);
        ++text;
    }
    return sign == '-' ? 0u - number : number;
}

}  // namespace

unsigned IntegerParser::Parse(const char* text, const char** stop, int radix,
                                 unsigned flags) {
    runtime::LocaleRecord* locale = CurrentLocale();

    const char* cursor = text;
    unsigned number = 0;

    char character = *cursor;
    ++cursor;
    while (IsSpace(locale, static_cast<unsigned char>(character)) != 0) {
        character = *cursor;
        ++cursor;
    }

    if (character == '-') {
        flags |= 2u;
        character = *cursor;
        ++cursor;
    } else if (character == '+') {
        character = *cursor;
        ++cursor;
    }

    // 0x0085E861: a radix below nought, equal to one or above thirty-six is
    // refused outright, and the stopping place is put back at the start.
    if (radix < 0 || radix == 1 || radix > 36) {
        if (stop != nullptr) {
            *stop = text;
        }
        return 0;
    }

    if (radix == 0) {
        if (character != '0') {
            radix = 10;
        } else if (*cursor == 'x' || *cursor == 'X') {
            radix = 16;
        } else {
            radix = 8;
        }
    }

    // 0x0085E8C6: a leading "0x" is stepped over whenever the radix is sixteen,
    // whether the radix was given or read off the text.
    if (radix == 16 && character == '0' && (*cursor == 'x' || *cursor == 'X')) {
        ++cursor;
        character = *cursor;
        ++cursor;
    }

    const unsigned limit = 0xffffffffu / static_cast<unsigned>(radix);

    for (;;) {
        unsigned digit;
        if (::nfs::runtime::LocaleCharacters::ClassifyProcessCharacter(
                static_cast<unsigned char>(character), 4) != 0) {
            digit = static_cast<unsigned>(character - '0');
        } else if (::nfs::runtime::LocaleCharacters::ClassifyProcessCharacter(
                       static_cast<unsigned char>(character), 0x103) != 0) {
            int folded;
            if (character >= 'a' && character <= 'z') {
                folded = character - 0x20;
            } else {
                folded = character;
            }
            digit = static_cast<unsigned>(folded - 0x37);
        } else {
            break;
        }

        if (digit >= static_cast<unsigned>(radix)) {
            break;
        }

        flags |= 8u;
        if (number < limit ||
            (number == limit &&
             digit <= 0xffffffffu % static_cast<unsigned>(radix))) {
            number = number * static_cast<unsigned>(radix) + digit;
        } else {
            flags |= 4u;
        }

        character = *cursor;
        ++cursor;
    }

    --cursor;

    if ((flags & 8u) == 0) {
        // Nothing was read. The stopping place goes back to the start, but only
        // when there is somewhere to put it.
        if (stop != nullptr) {
            cursor = text;
        }
        number = 0;
    } else if ((flags & 4u) != 0 ||
               ((flags & 1u) == 0 &&
                (((flags & 2u) != 0 && number > 0x80000000u) ||
                 ((flags & 2u) == 0 && number > 0x7fffffffu)))) {
        ::nfs::runtime::ThreadErrors::Number() = 34;
        if ((flags & 1u) != 0) {
            number = 0xffffffffu;
        } else if ((flags & 2u) != 0) {
            number = 0x80000000u;
        } else {
            number = 0x7fffffffu;
        }
    }

    if (stop != nullptr) {
        *stop = cursor;
    }
    if ((flags & 2u) != 0) {
        number = 0u - number;
    }
    return number;
}

int IntegerParser::Decimal32(const char* text) {
    return std::bit_cast<int>(ReadDecimal(text));
}
}  // namespace nfs::str::numbers

NFS_DIAGNOSTIC_CODE(0x007c6270, nfs::str::numbers::IntegerParser::Decimal32);
NFS_DIAGNOSTIC_CODE(0x0085e790, nfs::str::numbers::IntegerParser::Parse);
