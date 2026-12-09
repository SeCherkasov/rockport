#include "game/net/parameters/parameter_text_editor.h"
#include "game/string/formatting/formatter.h"
#include "game/net/parameters/binary_parameter.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/time_parameter.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/quoted_parameter.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep17 {
int PutDottedQuad_83adc0(char* text, int capacity, const char* name, unsigned value);
}  // namespace nfs::sweep17



// Batch 15, twenty-sixth file.
//
// Both functions here work on the same kind of text: a line of `key=value`
// fields laid one after another and held apart by whatever single character
// stands in the byte at 0x0090D310. Neither knows anything about the game; both
// are pure text, and both were read straight off the disassembler.

namespace nfs::net {
namespace {

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

inline const char* Text(unsigned address) {
    const char* place = reinterpret_cast<const char*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0083A670 answers the address just past the `=` of the named field inside a
// line, or nothing when the line does not carry it. Its two arguments are the
// line and the name, and its answer is a pointer -- `lea eax,[esi+0x1]` on the
// one path that finds anything -- not the flag its shape first suggests.

}  // namespace

// ---------------------------------------------------------------------------
// 0x0083C650 -- drop from a line every field the new text also carries, then
// put the new text on the end.
//
// cdecl, bare `ret`, three stack arguments: the line, how much room it has, and
// the text to fold into it. The fourth slot the frame seems to reach is the
// second argument's own slot after the end pointer has been written into it --
// MSVC 7.1 spends argument slots as locals, and both the first and the second
// are spent here, the first on the text and the second on `line + room`.
//
// Nothing happens at all when the text is empty: zero is answered and the line
// is left alone. Otherwise the line is walked once, copying every character
// forward over itself and reading each `=` as the end of a name. A name the new
// text also carries is thrown out along with its value and the space behind it,
// which is what the two rewinds are: the output goes back over the name just
// copied, and the reading goes forward to the next `=` and then back over the
// run of spaces in front of it.
//
// The answer is 1 when the whole text fitted, -1 when it did not. On -1 the
// line is still closed properly: at the very end of the room by hand, and in
// the middle by walking back to the last control character, keeping a newline
// if that is what it was.
int MergeFields_83c650(char* line, int room, const char* text) {
    char* const limit = line + room;

    if (text == nullptr || *text == 0) {
        return 0;
    }

    char* out = line;
    char* scan = line;
    char* name = line;

    if (*line != 0) {
        for (;;) {
            const unsigned char c = static_cast<unsigned char>(*scan);
            if (c <= 0x20u) {
                *out = static_cast<char>(c);
                ++out;
                ++scan;
                name = scan;
            } else if (c != '=') {
                *out = static_cast<char>(c);
                ++out;
                ++scan;
            } else if (scan == name) {
                // An `=` with no name in front of it ends the walk.
                *out = 0;
                break;
            } else {
                // The name is closed in place so that it can be looked up, and
                // put back again when the new text does not carry it.
                *scan = 0;
                const char* const carried =
                    ::nfs::net::ParameterLookup::Find(text, name);
                if (carried == nullptr) {
                    *scan = '=';
                    *out = '=';
                    ++out;
                    ++scan;
                } else {
                    out -= (scan - name);
                    unsigned char c2 = static_cast<unsigned char>(scan[1]);
                    ++scan;
                    if (c2 != 0) {
                        while (c2 != '=') {
                            c2 = static_cast<unsigned char>(scan[1]);
                            ++scan;
                            if (c2 == 0) {
                                break;
                            }
                        }
                        if (c2 == '=' && *scan != 0 &&
                            static_cast<unsigned char>(scan[-1]) > 0x20u) {
                            do {
                                c2 = static_cast<unsigned char>(scan[-2]);
                                --scan;
                            } while (c2 > 0x20u);
                        }
                    }
                    name = scan;
                }
            }
            if (*scan == 0) {
                break;
            }
        }
    }

    if (out != line) {
        while (static_cast<unsigned char>(out[-1]) <= 0x20u) {
            --out;
            if (out == line) {
                break;
            }
        }
    }

    char* const last = limit - 1;
    if (out >= limit - 2) {
        // No room for even the shortest field. The line is closed where it
        // stands, and once more behind the separator when there is a byte for
        // one and 0x0090D314 says a separator is wanted at all.
        char* const behind = out + 1;
        *out = 0;
        if (behind < limit) {
            char* end = out;
            if (Global<int>(NFS_AT(data_0090D314)) != 0) {
                *out = Global<char>(NFS_AT(data_0090D2D0, 0x40));
                end = behind;
            }
            *end = 0;
        }
        return -1;
    }

    if (out != line) {
        *out = Global<char>(NFS_AT(data_0090D2D0, 0x40));
        ++out;
    }

    const char* from = text;
    if (*from != 0) {
        while (out < last) {
            *out = *from;
            const char next = from[1];
            ++out;
            ++from;
            if (next == 0) {
                *out = 0;
                return 1;
            }
        }
    }

    if (*from == 0) {
        *out = 0;
        return 1;
    }

    char* back = out;
    if (out != line) {
        for (;;) {
            const unsigned char c = static_cast<unsigned char>(back[-1]);
            --back;
            if (c < 0x20u) {
                if (*back == '\n') {
                    ++back;
                }
                break;
            }
            if (back == line) {
                break;
            }
        }
    }
    *back = 0;
    return -1;
}

// ---------------------------------------------------------------------------
// 0x0083C9B0 -- write one line of fields into a buffer from a format and the
// arguments behind it.
//
// cdecl, bare `ret`, three named stack arguments -- the buffer, its room and
// the format -- and everything after them read as a variable list. That list is
// walked the way MSVC walks it: `lea ebp,[esp+0x20]` lands on the format's own
// slot and every read is `[ebp+4]` followed by `add ebp,4`, which is exactly
// what the built-in list does on this target.
//
// Two characters at the very front of the format are not format at all but say
// what to do with whatever the buffer already holds. A `~` puts the separator
// behind it so the new fields follow on; a `,` walks back over the trailing
// spaces and, if what is left ends in `=`, drops the comma so the fields run
// straight on from a name.
//
// The rest is a small set of directives, each handing one argument to a writer
// of its own: `%s`, `%d`, `%t`, `%a`, `%f` and `%e` write the argument, `%i`
// remembers a name for `%x` to look up, `%x` writes the field that name stands
// for, `%r` copies raw text, and `#` writes a number through the general
// formatter with `%d`. A run of spaces in the format collapses into one
// separator. Anything else goes through as itself.
//
// The answer is how much of the room was used, and a newline is put on the end
// when the separator itself is a newline and anything at all was written.
int FormatLine_83c9b0(char* buffer, int room, const char* format, ...) {
    using WriteFn = int(char*, int, const char*, unsigned);

    char* out = buffer;              // esi
    int left = room;                 // edi
    const int whole = room;          // edx
    const char* fmt = format;        // ebx
    const char* named = Text(NFS_AT(sharedZeroSentinel));

    const unsigned char head = static_cast<unsigned char>(*fmt);
    if (head == '~') {
        ++fmt;
        bool joined = true;
        if (*out != 0) {
            for (;;) {
                if (left <= 1) {
                    joined = false;
                    break;
                }
                const char c = out[1];
                ++out;
                --left;
                if (c == 0) {
                    break;
                }
            }
        }
        if (joined && left > 1 && left < whole &&
            static_cast<signed char>(out[-1]) >= 0x20) {
            *out = Global<char>(NFS_AT(data_0090D2D0, 0x40));
            ++out;
            --left;
        }
    } else if (head == ',') {
        if (*out != 0) {
            while (left > 1) {
                const char c = out[1];
                ++out;
                --left;
                if (c == 0) {
                    break;
                }
            }
            if (left < whole) {
                for (;;) {
                    if (static_cast<signed char>(out[-1]) > 0x20) {
                        if (left < whole && out[-1] == '=') {
                            ++fmt;
                        }
                        break;
                    }
                    --out;
                    ++left;
                    if (left >= whole) {
                        break;
                    }
                }
            }
        }
    }

    unsigned char c = static_cast<unsigned char>(*fmt);
    if (c != 0) {
        __builtin_va_list rest;
        __builtin_va_start(rest, format);
        do {
            ++fmt;
            if (left <= 1) {
                break;
            }
            if (c > 0x20u) {
                if (c == '#') {
                    const unsigned value = __builtin_va_arg(rest, unsigned);
                    const int put = ::nfs::str::format::PrintfFormatter::PrintBounded(
                        out, left, Text(NFS_AT(rdata_0089D748, 0x1c)), value);
                    out += put;
                    left -= put;
                } else if (c != '%') {
                    *out = static_cast<char>(c);
                    ++out;
                    --left;
                } else {
                    c = static_cast<unsigned char>(*fmt);
                    if (c != 0) {
                        ++fmt;
                        *out = 0;
                        int put = 0;
                        bool wrote = false;
                        switch (c) {
                            case 's':
                                put = ::nfs::net::PutEscapedParameter(
                                    out, left, nullptr,
                                    reinterpret_cast<const char*>(__builtin_va_arg(rest, unsigned)));
                                wrote = true;
                                break;
                            case 'd':
                                put = ::nfs::net::ParameterTextEditor::PutInteger(
                                    out, left, nullptr,
                                    __builtin_bit_cast(int, __builtin_va_arg(rest, unsigned)));
                                wrote = true;
                                break;
                            case 't':
                                put = ::nfs::net::BinaryParameter::WriteEscapedWord(
                                    out, left, nullptr,
                                    __builtin_va_arg(rest, unsigned));
                                wrote = true;
                                break;
                            case 'a':
                                put = ::nfs::Named<WriteFn>(&::nfs::sweep17::PutDottedQuad_83adc0)(
                                    out, left, nullptr,
                                    __builtin_va_arg(rest, unsigned));
                                wrote = true;
                                break;
                            case 'f':
                                put = ::nfs::net::BinaryParameter::WriteFlagLetters(
                                    out, left, nullptr,
                                    __builtin_bit_cast(int, __builtin_va_arg(rest, unsigned)));
                                wrote = true;
                                break;
                            case 'e':
                                put = ::nfs::net::TimeParameter::WriteEpoch(
                                    out, left, nullptr,
                                    __builtin_va_arg(rest, unsigned));
                                wrote = true;
                                break;
                            case 'i':
                                named = __builtin_va_arg(rest, const char*);
                                break;
                            case 'x': {
                                const char* const line =
                                    __builtin_va_arg(rest, const char*);
                                const char* const found =
                                    ::nfs::net::ParameterLookup::Find(
                                        named, line);
                                put = ::nfs::net::PutQuotedParameter(
                                    out, left, nullptr, found);
                                wrote = true;
                                break;
                            }
                            case 'r': {
                                const char* from =
                                    __builtin_va_arg(rest, const char*);
                                char raw = *from;
                                if (raw != 0) {
                                    while (left > 0) {
                                        *out = raw;
                                        raw = from[1];
                                        ++out;
                                        ++from;
                                        --left;
                                        if (raw == 0) {
                                            break;
                                        }
                                    }
                                }
                                break;
                            }
                            default:
                                break;
                        }
                        if (wrote && put > 0) {
                            out += put;
                            left -= put;
                        }
                    }
                }
            } else {
                *out = Global<char>(NFS_AT(data_0090D2D0, 0x40));
                ++out;
                --left;
                c = static_cast<unsigned char>(*fmt);
                while (c != 0 && static_cast<signed char>(c) <= 0x20) {
                    c = static_cast<unsigned char>(fmt[1]);
                    ++fmt;
                }
            }
            c = static_cast<unsigned char>(*fmt);
        } while (c != 0);
        __builtin_va_end(rest);
    }

    if (Global<char>(NFS_AT(data_0090D2D0, 0x40)) == '\n' && whole != left && left > 1) {
        *out = '\n';
        ++out;
        --left;
    }
    if (left > 0) {
        *out = 0;
    }
    return whole - left;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083c650, nfs::net::MergeFields_83c650);
NFS_DIAGNOSTIC_CODE(0x0083c650, nfs::net::MergeFields_83c650);
NFS_BIND_CODE(0x0083c9b0, nfs::net::FormatLine_83c9b0);
NFS_DIAGNOSTIC_CODE(0x0083c9b0, nfs::net::FormatLine_83c9b0);
