#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/text/fe_escape_tags.h"

// 0x005B3300 -- write a wide string out as bytes, turning every tagged unit
// back into the text that names it.
//
// Like FEWideString::ExpandTags, it looks up encoded units and formats their
// tags. Ordinary units emit only their low byte, with no carriage return
// inserted before a line feed.

namespace nfs::frontend {
void NFS_REGPARM3 FormatTagged_5b30e0(unsigned value, char* destination,
                                      const char* tag);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The original inlines its own strlen right after the call. Written as a loop
// it would come back at -O3 as a call to the CRT's, and there is no CRT beside
// the game, so the scan is the instruction the original would have used.
unsigned ByteLength(const char* text) {
    unsigned left = 0xffffffffu;
    const char* scan = text;
    __asm__ volatile("repne scasb"
                     : "+D"(scan), "+c"(left)
                     : "a"(0)
                     : "cc", "memory");
    return ~left - 1u;
}

// The original tests the first entry's name before starting the search.
//
// The key a unit is looked up by is not the unit: the original masks it with
// 0xFFFFFF01, so only the high byte and bit zero survive into the sixteen-bit
// comparison against the entry.
const char* TagForUnit(unsigned unit) {
    const text_detail::EscapeTag* entry = text_detail::escapeTags;
    if (entry->name == nullptr) {
        return nullptr;
    }
    const unsigned short key = static_cast<unsigned short>(unit & 0xff01u);
    for (;;) {
        if (entry->code == key) {
            return entry->name;
        }
        ++entry;
        if (entry->name == nullptr) {
            return nullptr;
        }
    }
}

}  // namespace

// 0x005B3300 -- this in ecx, one word on the stack, `ret 4`.
//
// A null source writes the terminator and nothing else. Otherwise the walk is
// a do-while over the units, and its condition re-reads the source pointer out
// of the object every turn: 0x005B30E0 is called in between, and the output it
// is given may well be the buffer the object itself is pointing at.
//
// A tagged unit whose key is not in the table produces nothing at all -- the
// cursor does not move -- and neither does one that arrives while the table is
// empty. The bytes a tag does produce are counted after the fact, by measuring
// what 0x005B30E0 left at the cursor, rather than by anything the call
// returned.
void NFS_THISCALL WriteEscaped_5b3300(void* self, char* out) {
    const unsigned short* text = At<const unsigned short*>(self, 0x0);
    if (text == nullptr) {
        out[0] = '\0';
        return;
    }

    unsigned written = 0;
    if (text[0] != 0) {
        unsigned offset = 0;
        for (;;) {
            const unsigned char* base =
                reinterpret_cast<const unsigned char*>(text);
            const unsigned unit =
                *reinterpret_cast<const unsigned short*>(base + offset);
            if ((unit & 0x8000u) != 0u) {
                const char* const tag = TagForUnit(unit);
                if (tag != nullptr) {
                    char* const cursor = out + written;
                    ::nfs::frontend::FormatTagged_5b30e0(unit & 0xffu, cursor,
                                                         tag);
                    written += ByteLength(cursor);
                }
            } else {
                out[written] = static_cast<char>(unit & 0xffu);
                ++written;
            }

            offset += 2;
            text = At<const unsigned short*>(self, 0x0);
            base = reinterpret_cast<const unsigned char*>(text);
            if (*reinterpret_cast<const unsigned short*>(base + offset) == 0) {
                break;
            }
        }
    }
    out[written] = '\0';
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b3300, nfs::frontend::WriteEscaped_5b3300);
NFS_DIAGNOSTIC_CODE(0x005b3300, nfs::frontend::WriteEscaped_5b3300);
