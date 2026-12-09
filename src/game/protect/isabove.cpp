#include <string.h>
#include "core/hook.h"
#include "core/original.h"

namespace nfs::protect {

// 0x006CC830, 0x006CCED0 and 0x006CDEB0 all end on `ret 0x8`: two stack
// words, taken off by the callee. Written cdecl they leak eight bytes at
// every call, and the fall comes later and elsewhere.
// 0x006CC830. Order two half-words, signed. The answer is a whole word, as
// the original's `xor eax,eax; setg al`: its caller at 0x006E5750 widens ax
// with `movsx`, and a bool left the second operand's high byte in ah.
int NFS_STDCALL IsAbove_6cc830(short first, short second) {
    return first > second ? 1 : 0;
}

// 0x006CCED0 and 0x006CDEB0. The second and the first of two half-words. Only
// ax is written, so the type is `short`.
short NFS_STDCALL Second_6cced0(short, short second) {
    return second;
}

short NFS_STDCALL First_6cdeb0(short first, short) {
    return first;
}

}  // namespace nfs::protect

NFS_BIND_CODE(0x006cc830, nfs::protect::IsAbove_6cc830);
NFS_DIAGNOSTIC_CODE(0x006cc830, nfs::protect::IsAbove_6cc830);
NFS_BIND_CODE(0x006cced0, nfs::protect::Second_6cced0);
NFS_DIAGNOSTIC_CODE(0x006cced0, nfs::protect::Second_6cced0);
NFS_BIND_CODE(0x006cdeb0, nfs::protect::First_6cdeb0);
NFS_DIAGNOSTIC_CODE(0x006cdeb0, nfs::protect::First_6cdeb0);
