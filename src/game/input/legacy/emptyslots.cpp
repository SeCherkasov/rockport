#include "core/hook.h"
#include "core/original.h"

// Slots of the DirectInput wrapper tables that do nothing or answer a
// constant, each shorter than a jump (NFS_BIND_ENTRY, core/hook.h): the ASI
// module leaves them to the original, the self-boot executable calls
// these. Every one is reached only through its table cell, so the
// convention is the table's -- `this` in ecx, and a stack word for every
// four bytes of the `ret` operand.

namespace nfs::input {

// The table at 0x008C2240, slots 0..6.
int NFS_THISCALL Nothing_7f18c4(void*) { return 0; }  // xor eax,eax; ret
int NFS_THISCALL Nothing_7f18c7(void*) { return 0; }  // xor eax,eax; ret
void NFS_THISCALL Nothing_7f18ca(void*) {}            // ret
int NFS_THISCALL Nothing_7f18cb(void*) { return 0; }  // xor eax,eax; ret
int NFS_THISCALL Nothing_7f18ce(void*) { return 0; }  // xor eax,eax; ret
int NFS_THISCALL Nothing_7f18d1(void*) { return 0; }  // xor eax,eax; ret
int NFS_THISCALL Nothing_7f18d4(void*) { return 0; }  // xor eax,eax; ret

// Cells 0x008C2298, 0x008C22B8, 0x008C2320, 0x008C2340 and 0x008C2388 of
// the device tables; `xor eax,eax; ret`.
int NFS_THISCALL Nothing_7f20b5(void*) { return 0; }

// Cell 0x008C2380; `xor eax,eax; ret`.
int NFS_THISCALL Nothing_7f3203(void*) { return 0; }

// Cells 0x008C2310, 0x008C2314 and 0x008C2318; `xor eax,eax; ret` each.
int NFS_THISCALL Nothing_7f3238(void*) { return 0; }
int NFS_THISCALL Nothing_7f323b(void*) { return 0; }
int NFS_THISCALL Nothing_7f323e(void*) { return 0; }

// Cell 0x008C2338; `xor eax,eax; ret`.
int NFS_THISCALL Nothing_7f33d6(void*) { return 0; }

// The table at 0x008C234C, slots 1..6 but 5.
void NFS_THISCALL Nothing_7f34da(void*) {}  // ret
void NFS_THISCALL Nothing_7f34db(void*) {}  // ret


void NFS_THISCALL Nothing_7f3502(void*, unsigned) {}  // ret 4

// Cells 0x008C2378 and 0x008C237C; `xor eax,eax; ret` each.
int NFS_THISCALL Nothing_7f3599(void*) { return 0; }
int NFS_THISCALL Nothing_7f359c(void*) { return 0; }

// The table at 0x008C2390, slots 1..6.
void NFS_THISCALL Nothing_7f35d5(void*) {}              // ret
void NFS_THISCALL Nothing_7f35d6(void*) {}              // ret
int NFS_THISCALL Nothing_7f35d7(void*) { return 0; }    // xor eax,eax; ret
int NFS_THISCALL Nothing_7f35da(void*) { return 0; }    // xor eax,eax; ret
void NFS_THISCALL Nothing_7f35dd(void*, unsigned) {}    // ret 4
void NFS_THISCALL Nothing_7f35e0(void*, unsigned) {}    // ret 4

}  // namespace nfs::input

NFS_BIND_ENTRY(0x007f18c4, nfs::input::Nothing_7f18c4);
NFS_BIND_ENTRY(0x007f18c7, nfs::input::Nothing_7f18c7);
NFS_BIND_ENTRY(0x007f18ca, nfs::input::Nothing_7f18ca);
NFS_BIND_ENTRY(0x007f18cb, nfs::input::Nothing_7f18cb);
NFS_BIND_ENTRY(0x007f18ce, nfs::input::Nothing_7f18ce);
NFS_BIND_ENTRY(0x007f18d1, nfs::input::Nothing_7f18d1);
NFS_BIND_ENTRY(0x007f18d4, nfs::input::Nothing_7f18d4);
NFS_BIND_ENTRY(0x007f20b5, nfs::input::Nothing_7f20b5);
NFS_BIND_ENTRY(0x007f3203, nfs::input::Nothing_7f3203);
NFS_BIND_ENTRY(0x007f3238, nfs::input::Nothing_7f3238);
NFS_BIND_ENTRY(0x007f323b, nfs::input::Nothing_7f323b);
NFS_BIND_ENTRY(0x007f323e, nfs::input::Nothing_7f323e);
NFS_BIND_ENTRY(0x007f33d6, nfs::input::Nothing_7f33d6);
NFS_BIND_ENTRY(0x007f34da, nfs::input::Nothing_7f34da);
NFS_BIND_ENTRY(0x007f34db, nfs::input::Nothing_7f34db);
NFS_BIND_ENTRY(0x007f3502, nfs::input::Nothing_7f3502);
NFS_BIND_ENTRY(0x007f3599, nfs::input::Nothing_7f3599);
NFS_BIND_ENTRY(0x007f359c, nfs::input::Nothing_7f359c);
NFS_BIND_ENTRY(0x007f35d5, nfs::input::Nothing_7f35d5);
NFS_BIND_ENTRY(0x007f35d6, nfs::input::Nothing_7f35d6);
NFS_BIND_ENTRY(0x007f35d7, nfs::input::Nothing_7f35d7);
NFS_BIND_ENTRY(0x007f35da, nfs::input::Nothing_7f35da);
NFS_BIND_ENTRY(0x007f35dd, nfs::input::Nothing_7f35dd);
NFS_BIND_ENTRY(0x007f35e0, nfs::input::Nothing_7f35e0);
