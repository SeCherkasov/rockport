#include "game/frontend/language/text_encoding.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str



// ResolveMarkerLine, zFe2.obj.

namespace nfs::frontend {
namespace {
// The zero fill the original does with `rep stos`. Written as a C loop or as
// an initialiser it would turn into a call to memset at -O3, and the original makes
// no call there.
inline void ZeroWords(void* base, unsigned words) {
    unsigned* d = static_cast<unsigned*>(base);
    __asm__ volatile("rep stosl" : "+D"(d), "+c"(words) : "a"(0) : "memory");
}

// 0x00460D20 -- bStrCmp. cdecl, two stack arguments, bare `ret`.
using StringCompareFn = int(const char* a, const char* b);
// 0x00503400 -- cdecl, three stack arguments, bare `ret`, answer in eax; the
// callers of the body below test it against zero.
using OpenFn = void*(void* a, int b, int c);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00572210 -- decide whether a marker line opens something. stdcall, one
// stack argument, `ret 4`; ecx is never read.
//
// The argument is a wide string. When it starts with '$' the body copies out
// everything between that '$' and the next one -- at most 64 characters into a
// 128-byte buffer that is zeroed first -- narrows it into a second 128-byte
// buffer and compares it against "ICON_SPACER" at 0x008A0B8C.
//
// And then throws the answer away. Nothing reads the result of the compare;
// the tail runs the same call on every path, `0x00503400(0, 1, 0)`, and its
// answer is the function's. This is dead code that survived into the shipped
// build, and it is transcribed rather than dropped: the two calls it makes are
// into the game and may do whatever they do.
//
// The copy has no terminator of its own. It relies on the buffer being zero,
// and a line of 64 characters or more fills it exactly and leaves it
// unterminated -- which is why the narrowing call is given the length 0x80
// rather than being left to find the end.
//
// The three callers all test eax, so the answer is returned.
void* NFS_STDCALL ResolveMarkerLine_572210(const unsigned short* text) {
    if (text[0] == 0x24) {
        const unsigned short* source = text + 1;

        unsigned short wide[64];
        ZeroWords(wide, 32);

        unsigned short ch = source[0];
        unsigned index = 0;
        if (ch != 0x24) {
            for (;;) {
                if (ch == 0) break;
                if (index >= 64) break;
                wide[index] = ch;
                ++source;
                ch = source[0];
                ++index;
                if (ch == 0x24) break;
            }
        }

        char narrow[128];
        ::nfs::frontend::language::TextEncoding::Narrow(narrow, 0x80, wide);
        ::nfs::Named<StringCompareFn>(&::nfs::str::Compare)(
            narrow, reinterpret_cast<const char*>(NFS_AT(rdata_008A0B8C)));
    }

    return ::nfs::CodeAt<OpenFn>(0x00503400u)(nullptr, 1, 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00572210, nfs::frontend::ResolveMarkerLine_572210);
NFS_DIAGNOSTIC_CODE(0x00572210, nfs::frontend::ResolveMarkerLine_572210);
