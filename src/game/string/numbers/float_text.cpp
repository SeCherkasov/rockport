#include "game/string/numbers/float_text.h"
#include "game/runtime/locale/conversion_category.h"
#include "core/hook.h"
#include "game/memory/byte_memory.h"
#include "game/string/byte_string.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::str::numbers {
namespace {
const char* Text(unsigned address) { return ::nfs::OpaqueAt<const char>(address); }
}

char* FloatText::Exponent(const unsigned* value, char* out, int precision, int capital) {
    DecimalDigits number;
    char buffer[0x18];
    DecimalDigits::Split(value[0], value[1], &number, buffer);
    number.Round(
        out + (number.sign == 0x2d ? 1 : 0) + (precision > 0 ? 1 : 0),
        precision + 1);
    number.LayoutExponent(out, precision, capital, 0);
    return out;
}

char* FloatText::Fixed(const unsigned* value, char* out, int precision) {
    DecimalDigits number;
    char buffer[0x18];
    DecimalDigits::Split(value[0], value[1], &number, buffer);
    DecimalDigits* const parsed = &number;
    parsed->Round(out + (parsed->sign == 0x2d ? 1 : 0),
                  precision + parsed->exponent);
    parsed->LayoutFixed(out, precision, 0);
    return out;
}

char* FloatText::General(const unsigned* value, char* out, int precision, int capital) {
    DecimalDigits number;
    char buffer[0x18];
    DecimalDigits::Split(value[0], value[1], &number, buffer);
    const int before = number.exponent - 1;
    char* digits = out + (number.sign == 0x2d ? 1 : 0);
    number.Round(digits, precision);
    const bool grown = before < number.exponent - 1;
    const int magnitude = number.exponent - 1;
    if (magnitude < -4 || magnitude >= precision) {
        return number.LayoutExponent(out, precision, capital, 1);
    }
    if (grown) {
        while (*digits++ != 0) {
        }
        digits[-2] = 0;
    }
    return number.LayoutFixed(out, precision, 1);
}

char* FloatText::Convert(const unsigned* value, char* text, int format,
                         int precision, int caps) {
    if (format == 0x65 || format == 0x45) return Exponent(value, text, precision, caps);
    if (format == 0x66) return Fixed(value, text, precision);
    return General(value, text, precision, caps);
}

void FloatText::StripTrailingZeros(char* text) {
    const auto point = static_cast<signed char>(::nfs::runtime::LocaleConversionCategory::DecimalPointByte());

    char* at = text;
    while (*at != '\0' && static_cast<signed char>(*at) != point) {
        at += 1;
    }

    const char stopped = *at;
    at += 1;
    if (stopped == '\0') {
        return;
    }

    while (*at != '\0' && *at != 'e' && *at != 'E') {
        at += 1;
    }

    char* exponent = at;
    at -= 1;
    while (*at == '0') {
        at -= 1;
    }
    if (static_cast<signed char>(*at) == point) {
        at -= 1;
    }

    do {
        at += 1;
        *at = *exponent;
        exponent += 1;
    } while (*at != '\0');
}

void FloatText::OpenGap(char* text, unsigned shift) {
    if (shift == 0) {
        return;
    }
    const unsigned length = ::nfs::str::bytes::Length(text);
    ::nfs::memory::Copy(text + shift, text, length + 1);
}

char* DecimalDigits::LayoutExponent(char* buffer, int decimals, int upper, char rounded) const {
    char* p;
    if (rounded != 0) {
        p = buffer + (sign == '-' ? 1 : 0);
        FloatText::OpenGap(p, decimals > 0);
    }

    p = buffer;
    if (sign == '-') {
        *p = '-';
        p += 1;
    }
    if (decimals > 0) {
        p[0] = p[1];
        p += 1;
        *p = ::nfs::runtime::LocaleConversionCategory::DecimalPointByte();
    }

    p = ::nfs::str::bytes::Copy(
        p + decimals + (rounded != 0 ? 0 : 1), Text(NFS_AT(rdata_008B91C0)));
    if (upper != 0) *p = 'E';
    p += 1;

    if (*digits != '0') {
        int exponent = this->exponent - 1;
        if (exponent < 0) {
            exponent = -exponent;
            *p = '-';
        }
        p += 1;
        if (exponent >= 100) {
            *p = static_cast<char>(*p + static_cast<signed char>(exponent / 100));
            exponent %= 100;
        }
        p += 1;
        if (exponent >= 10) {
            *p = static_cast<char>(*p + static_cast<signed char>(exponent / 10));
            exponent %= 10;
        }
        p += 1;
        *p = static_cast<char>(*p + static_cast<signed char>(exponent));
    }
    return buffer;
}

char* DecimalDigits::LayoutFixed(char* text, int after, char exact) const {
    const DecimalDigits* const record = this;
    const int exponent = record->exponent - 1;

    if (exact != 0) {
        char* end = text + ((record->sign == '-') ? 1 : 0);
        // A number whose last wanted digit falls exactly where the digits end
        // gets one more zero, so that the rounding the caller did is visible.
        if (exponent == after) {
            end += exponent;
            *end = '0';
            end += 1;
            *end = '\0';
        }
    }

    char* write = text;
    if (record->sign == '-') {
        *write = '-';
        write += 1;
    }

    if (record->exponent <= 0) {
        FloatText::OpenGap(write, 1);
        *write = '0';
        write += 1;
    } else {
        write += record->exponent;
    }

    if (after > 0) {
        FloatText::OpenGap(write, 1);
        *write = ::nfs::runtime::LocaleConversionCategory::DecimalPointByte();
        write += 1;
        if (record->exponent < 0) {
            if (exact != 0) {
                after = -record->exponent;
            } else if (after >= -record->exponent) {
                after = -record->exponent;
            }
            FloatText::OpenGap(write, after);
            ::nfs::memory::Fill(write, '0', after);
        }
    }
    return text;
}
}  // namespace nfs::str::numbers

NFS_DIAGNOSTIC_CODE(0x007cdc40, nfs::str::numbers::FloatText::Exponent);
NFS_DIAGNOSTIC_CODE(0x007cde40, nfs::str::numbers::FloatText::Fixed);
NFS_DIAGNOSTIC_CODE(0x007ce000, nfs::str::numbers::FloatText::General);
NFS_DIAGNOSTIC_CODE(0x007ce100, nfs::str::numbers::FloatText::Convert);
NFS_DIAGNOSTIC_CODE(0x007ce160, nfs::str::numbers::FloatText::OpenGap);
NFS_DIAGNOSTIC_CODE(0x007cdae0, nfs::str::numbers::FloatText::StripTrailingZeros);
