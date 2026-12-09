#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// A UTF-8 text widened to sixteen-bit code units for the front-end package
// code (the one caller is 0x005BCC10, frontend/fepackage.cpp), through the
// decoder net/utf8char.cpp replaces.

namespace nfs::frontend {
namespace {

// 0x0083DB90 -- one UTF-8 sequence: the source in ecx, the code unit
// written through esi; answers the bytes used (1..3, 4 for a lead it does
// not know, and then writes nothing). cdecl, no stack words, bare `ret`
// (net/utf8char.cpp, NFS_TAKE_ECX_ESI_CDECL_R(0)).
NFS_PASS_ECX_ESI_CDECL_R(0, int, DecodeOne_83de40Call,
                         ([[maybe_unused]] const char* source,
                          [[maybe_unused]] unsigned short* out),
                         0x0083db90u)

}  // namespace

// 0x0083DE40, 81 bytes. The capacity is decremented once on entry (and
// written back over its argument slot); while the count of code units is
// below it (signed, `jge` out) the sequence at source + consumed is decoded
// into the next unit, which counts, and the cursor moves on, only when the
// decoder answered 3 or less (signed, `jg`); the bytes it answered are
// consumed either way, and the walk stops at a zero byte there. An empty
// source is not decoded at all. A zero unit ends the output and the answer
// is the count plus one. cdecl, three words, bare `ret`.
int Widen_83de40(unsigned short* out, int capacity, const char* source) {
    capacity -= 1;
    int count = 0;
    int consumed = 0;
    if (*source != 0) {
        unsigned short* cursor = out;
        while (count < capacity) {
            const int used = DecodeOne_83de40Call(source + consumed, cursor);
            if (used <= 3) {
                ++count;
                ++cursor;
            }
            consumed += used;
            if (source[consumed] == 0) {
                break;
            }
        }
    }
    out[count] = 0;
    return count + 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0083de40, nfs::frontend::Widen_83de40);
NFS_DIAGNOSTIC_CODE(0x0083de40, nfs::frontend::Widen_83de40);
