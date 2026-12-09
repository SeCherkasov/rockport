#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// EncodeText, zFe2.obj.

namespace nfs::frontend {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

// A read of a fixed address of the game, kept opaque so that -O3 cannot fold
// a walk over neighbouring words into addresses the original never names.
template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

}  // namespace

// 0x0056BE80. Turns a run of sixteen-bit characters into bytes, using the table
// the object carries from +0x104 on, and answers whether every character in it
// was found. It stops on a nought character or on the room running out,
// whichever comes first, and does not close the answer with a nought of its
// own.
//
// The rules, in the order the original asks them:
//
//   - a character at 0xFF80 or above has 0x100 added to it, which brings the
//     top of the sixteen-bit range down onto 0x80..0xFF. The addition is made
//     to the whole word and the tests below look at the low half of it, so the
//     value that goes on to the table is not the value that is written out;
//   - below 0x80 the character is its own byte;
//   - with the word at 0x0091CF88 standing, so is anything below 0x100, and
//     anything above it is dropped without a word;
//   - otherwise the table decides. It is searched from its 0x80'th entry to the
//     count at +0x0 of the object; not finding the character is what makes the
//     answer no. A place below 0x100 is one byte. A place at or above it is
//     two: the place divided by 128 is looked up in the same table over its
//     first 0x100 entries and the place found there is the first byte, and the
//     low seven bits of the original place with 0x80 over them are the second.
//     Not finding the divided place is the same no as before, and nothing is
//     written.
//
// The sign of the division and the `and 0x8000007F` under it are written out as
// they stand. Neither can fire -- the place is at least 0x100 by then -- and
// both are what the bytes hold.
template <bool Terminate>
int EncodeUnits(void* self, char* out, int room,
                const unsigned short* text) {
    bool absent = false;
    int written = 0;

    if (room > 0) {
        const unsigned short* source = text;
        for (;;) {
            if (Terminate && written >= room - 1) { break; }
            unsigned code = *source++;
            if (static_cast<unsigned short>(code) >= 0xff80u) {
                code += 0x100u;
            }

            if (static_cast<unsigned short>(code) < 0x80u) {
                out[written++] = static_cast<char>(code);
            } else if (Global<unsigned>(NFS_AT(bss_0091CF88)) != 0) {
                if (static_cast<unsigned short>(code) < 0x100u) {
                    out[written++] = static_cast<char>(code);
                }
            } else {
                const int count = At<int>(self, 0x0);
                int place = 0x80;
                if (count > 0x80) {
                    const unsigned short* walk =
                        reinterpret_cast<const unsigned short*>(
                            static_cast<unsigned char*>(self) + 0x104);
                    while (*walk != static_cast<unsigned short>(code)) {
                        ++place;
                        ++walk;
                        if (place >= count) { break; }
                    }
                }

                if (place == count) {
                    absent = true;
                } else if (place < 0x100) {
                    out[written++] = static_cast<char>(place);
                } else {
                    const int lead = place / 128;
                    const unsigned short* walk =
                        reinterpret_cast<const unsigned short*>(
                            static_cast<unsigned char*>(self) + 0x104);
                    int found = 0x80;
                    while (static_cast<int>(*walk) != lead) {
                        ++found;
                        ++walk;
                        if (found >= 0x100) { break; }
                    }
                    if (found == 0x100) {
                        absent = true;
                    } else {
                        if (Terminate && room - written <= 2) { break; }
                        out[written++] = static_cast<char>(found);
                        int rest = place & 0x8000007f;
                        if (rest < 0) {
                            rest = ((rest - 1) |
                                    static_cast<int>(0xffffff80u)) +
                                   1;
                        }
                        out[written++] = static_cast<char>(
                            static_cast<unsigned char>(rest) + 0x80);
                    }
                }
            }

            if (static_cast<unsigned short>(code) == 0) { break; }
            if (written >= room) { break; }
        }
    }

    if (Terminate && room > 0) {
        // A source NUL was already emitted when the last character was zero.
        if (written == 0 || out[written - 1] != 0) { out[written] = 0; }
    }
    return absent ? 0 : 1;
}

int NFS_THISCALL EncodeText_56be80(void* self, char* out, int room,
                                   const unsigned short* text) {
    return EncodeUnits<false>(self, out, room, text);
}

// The tracker owns byte strings, so reserve NUL and never split a table pair.
int NFS_THISCALL EncodeTextInput(void* self, char* out, int capacity,
                                 const unsigned short* text) {
    return EncodeUnits<true>(self, out, capacity, text);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056be80, nfs::frontend::EncodeText_56be80);
NFS_DIAGNOSTIC_CODE(0x0056be80, nfs::frontend::EncodeText_56be80);
