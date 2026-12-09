#include "core/fill.h"
#include "game/string/parameter_byte_maps.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// One body: 0x0083B8A0, the reader that turns the text of a server field into
// the bytes a structure wants. Seventeen call sites reach it and it calls
// nothing at all -- the only address in it is the table at 0x008C6408, which
// maps a character to its value as a hexadecimal digit and answers 0x10 or more
// for anything that is not one.
//
// It takes four arguments: the text, the buffer to fill, how many bytes that
// buffer holds, and a format. The format is a string of one-letter fields,
// optionally with a decimal count in front:
//
//   l -- eight hexadecimal digits of the text into four bytes;
//   w -- four of them into two bytes;
//   b -- two of them into one byte;
//   Ns -- up to N-1 characters of the text copied straight, then zeroes to N.
//         `%` in the text is an escape: the two characters after it are one
//         byte in hexadecimal;
//   Na -- step N bytes of the buffer over without writing (N missing means 1);
//   *  -- after any of the above, repeat that field until the text runs out.
//
// A field is separated in the text by a comma, which is stepped over where the
// field itself did not consume it. A leading '-' in the text negates the whole
// number of an l, w or b field -- the sign is taken from the first character of
// the text at the head of every round, before the field letter is even looked
// at, which is why a text that starts with a space or with anything below it
// ends the whole walk.
//
// Two quirks of the original are reproduced here on purpose because callers can
// see them.
//
// The first: a null buffer is answered with a scratch block of the frame, but
// the ceiling the walk stops at has already been worked out from the null --
// it is `size` counted from address zero. Every real scratch address is above
// it, so the round that follows the first field ends the walk. One field is
// written into the scratch and thrown away.
//
// The second: the ceiling is checked after a field has been written, not
// before, so the last field of a full buffer may pass it. The buffer that comes
// back is the caller's problem; the original does not make it ours.
//
// What comes back is how many bytes were written, and everything from there to
// the end of the buffer is zeroed before the return -- with `size` taken as a
// signed number, so a negative one fills nothing.
//
// The original wraps the body in a /GS stack cookie -- `mov eax,ds:0x906980`
// into the slot below the frame and `call 0x007D6CB0` before the return. We do
// not reproduce it, the same choice as src/game/net/legacy/hostlist.cpp.

namespace nfs::net {
namespace {

constexpr auto kEmptyText = NFS_DATA_LOCATION(sharedZeroSentinel);  // ""

// The frame the original leaves for a null buffer: 0x410 bytes less the two
// words it keeps for itself and the cookie slot at the top.
constexpr unsigned kScratchBytes = 0x404u;

}  // namespace

// 0x0083B8A0. cdecl, four stack words, plain `ret`, answers the byte count.
int UnpackFields_83b8a0(const char* text, void* buffer, int size,
                        const char* format) {
    unsigned char scratch[kScratchBytes];

    const unsigned char* const digits = ::nfs::str::parameter_bytes::HexValues();

    // The ceiling is worked out from the buffer as it was given, before the
    // scratch stands in for a null one. That is the original's order and the
    // first of the two quirks described above.
    unsigned const ceiling =
        size < 0 ? reinterpret_cast<unsigned>(buffer) + 0xffffu
                 : reinterpret_cast<unsigned>(buffer) +
                       static_cast<unsigned>(size);

    const unsigned char* source = reinterpret_cast<const unsigned char*>(text);
    if (text == nullptr) {
        source = reinterpret_cast<const unsigned char*>(NFS_LOCATION_ADDRESS(kEmptyText));
    }

    unsigned char* base = static_cast<unsigned char*>(buffer);
    if (buffer == nullptr) {
        base = scratch;
    }
    unsigned char* out = base;

    const unsigned char* run = reinterpret_cast<const unsigned char*>(format);
    if (*run != 0) {
        for (;;) {
            unsigned char const lead = *source;
            if (lead <= 0x20) {
                break;
            }

            int count = 0;
            if (static_cast<signed char>(*run) >= '0') {
                while (static_cast<signed char>(*run) >= '0') {
                    if (static_cast<signed char>(*run) > '9') {
                        break;
                    }
                    count = count * 10 + (*run & 0xf);
                    ++run;
                }
            }

            unsigned char const kind = *run;

            if (kind == 'l' || kind == 'b' || kind == 'w') {
                int width = kind == 'l' ? 8 : (kind == 'b' ? 2 : 4);
                if (lead == '-') {
                    ++source;
                }
                unsigned value = 0;
                for (;;) {
                    unsigned const digit = digits[*source];
                    if (digit >= 0x10u) {
                        // The field ended early. A comma right here belongs to
                        // the separator and not to the next field.
                        if (width > 0 && *source == ',') {
                            ++source;
                        }
                        break;
                    }
                    value = (value << 4) | digit;
                    --width;
                    ++source;
                    if (width <= 0) {
                        break;
                    }
                }
                if (lead == '-') {
                    value = 0u - value;
                }
                if (kind == 'l') {
                    __builtin_memcpy(out, &value, 4);
                    out += 4;
                } else if (kind == 'b') {
                    out[0] = static_cast<unsigned char>(value);
                    out += 1;
                } else {
                    unsigned short const half =
                        static_cast<unsigned short>(value);
                    __builtin_memcpy(out, &half, 2);
                    out += 2;
                }
            } else if (kind == 's' && count > 0) {
                unsigned char* cursor = out;
                int written = 0;
                for (;;) {
                    unsigned char const ch = *source;
                    if (ch < '0' && ch != '%') {
                        break;
                    }
                    if (static_cast<int>(cursor - out) + 1 >= count) {
                        break;
                    }
                    if (ch == '%') {
                        unsigned char byte =
                            static_cast<unsigned char>(digits[source[1]] << 4);
                        byte = static_cast<unsigned char>(
                            byte | digits[source[2]]);
                        source += 3;
                        *cursor = byte;
                    } else {
                        ++source;
                        *cursor = ch;
                    }
                    ++written;
                    ++cursor;
                }
                if (written < count) {
                    ::nfs::FillBlock(out + written, 0u,
                                     static_cast<unsigned>(count - written));
                    written = count;
                }
                out += written;
                if (*source == ',') {
                    ++source;
                }
            } else if (kind == 'a') {
                if (count == 0) {
                    count = 1;
                }
                out += count;
            }

            if (reinterpret_cast<unsigned>(out) >= ceiling) {
                break;
            }
            ++run;
            if (*run == '*') {
                --run;
            }
            if (*run == 0) {
                break;
            }
        }
    }

    int const written = static_cast<int>(out - base);
    if (written < size) {
        ::nfs::FillBlock(out, 0u, static_cast<unsigned>(size - written));
    }
    return written;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083b8a0, nfs::net::UnpackFields_83b8a0);
NFS_DIAGNOSTIC_CODE(0x0083b8a0, nfs::net::UnpackFields_83b8a0);
