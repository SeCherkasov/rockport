#include "core/hook.h"
#include "core/original.h"

// Bodies of the video player shorter than a jump (NFS_BIND_ENTRY,
// core/hook.h): the ASI module leaves them to the original, the self-boot
// executable calls these. A slot of a table takes `this` in ecx and a
// stack word for every four bytes of its `ret` operand; the rest follow
// whoever names them.

namespace nfs::video {

// The player's table at 0x008C2670: slots 2..19 do nothing with however
// many words they are handed.
void NFS_THISCALL Nothing_7f76c3(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76c6(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76c9(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76cc(void*, unsigned, unsigned) {}  // ret 8
void NFS_THISCALL Nothing_7f76cf(void*, unsigned, unsigned, unsigned,
                                 unsigned, unsigned) {}  // ret 0x14
void NFS_THISCALL Nothing_7f76d2(void*, unsigned, unsigned) {}  // ret 8
void NFS_THISCALL Nothing_7f76d5(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76d8(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76db(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76de(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76e1(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76e4(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76e7(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76ea(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76ed(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc
void NFS_THISCALL Nothing_7f76f0(void*, unsigned) {}  // ret 4
void NFS_THISCALL Nothing_7f76f3(void*, unsigned, unsigned, unsigned,
                                 unsigned) {}  // ret 0x10
void NFS_THISCALL Nothing_7f76f6(void*, unsigned, unsigned,
                                 unsigned) {}  // ret 0xc

// Slots 0x15, 0x16, 0x19, 0x1B and 0x1C of the same table.
void NFS_THISCALL Nothing_7f7719(void*, unsigned, unsigned) {}  // ret 8

// `xor al,al; ret`: only the low byte is the answer, and the callers
// read only it; clearing all of eax says the same.
bool NFS_THISCALL Nothing_7f771f(void*) { return false; }

int NFS_THISCALL Nothing_7f7727(void*) { return 0; }  // xor eax,eax; ret
void NFS_THISCALL Nothing_7f7653(void*) {}           // ret
void NFS_THISCALL Nothing_7f771c(void*, unsigned) {}  // ret 4

// Slots 3 and 4 of the codec tables at 0x008C2850 and 0x008C2930: a word
// and a float of the codec. The float goes back on the register stack
// as it was stored, 32 bits wide.
unsigned NFS_THISCALL Field20_7f9d7e(void* self) {  // mov eax,[ecx+0x20]
    return *reinterpret_cast<unsigned*>(static_cast<char*>(self) + 0x20);
}
float NFS_THISCALL Field18_7f9d82(void* self) {  // fld dword [ecx+0x18]
    return *reinterpret_cast<float*>(static_cast<char*>(self) + 0x18);
}
unsigned NFS_THISCALL Field1c_7fa44d(void* self) {  // mov eax,[ecx+0x1C]
    return *reinterpret_cast<unsigned*>(static_cast<char*>(self) + 0x1c);
}
float NFS_THISCALL Field4_7fa451(void* self) {  // fld dword [ecx+0x4]
    return *reinterpret_cast<float*>(static_cast<char*>(self) + 0x4);
}

// The empty element destructor video/edsubtitletable2.cpp hands the
// vector iterator 0x007F1BF7; the element comes in ecx. `ret`.
void NFS_THISCALL Nothing_7f84e4(void*) {}

// The empty body video/codecs.cpp calls; `ret`.
void Nothing_7fbb7b() {}

// The tick hooks video/blockroutines.cpp stores at 0x009C6810: nothing,
// or `emms` to leave MMX for x87 after an MMX block routine.
void Nothing_7fd579() {}
void LeaveMmx_81681d() { asm volatile("emms"); }

// The row filler video/scaleplane.cpp picks for a four-to-four scale:
// nothing to fill. `ret`.
void Nothing_7fe912(unsigned char*, int, int) {}

}  // namespace nfs::video

NFS_BIND_ENTRY(0x007f76c3, nfs::video::Nothing_7f76c3);
NFS_BIND_ENTRY(0x007f76c6, nfs::video::Nothing_7f76c6);
NFS_BIND_ENTRY(0x007f76c9, nfs::video::Nothing_7f76c9);
NFS_BIND_ENTRY(0x007f76cc, nfs::video::Nothing_7f76cc);
NFS_BIND_ENTRY(0x007f76cf, nfs::video::Nothing_7f76cf);
NFS_BIND_ENTRY(0x007f76d2, nfs::video::Nothing_7f76d2);
NFS_BIND_ENTRY(0x007f76d5, nfs::video::Nothing_7f76d5);
NFS_BIND_ENTRY(0x007f76d8, nfs::video::Nothing_7f76d8);
NFS_BIND_ENTRY(0x007f76db, nfs::video::Nothing_7f76db);
NFS_BIND_ENTRY(0x007f76de, nfs::video::Nothing_7f76de);
NFS_BIND_ENTRY(0x007f76e1, nfs::video::Nothing_7f76e1);
NFS_BIND_ENTRY(0x007f76e4, nfs::video::Nothing_7f76e4);
NFS_BIND_ENTRY(0x007f76e7, nfs::video::Nothing_7f76e7);
NFS_BIND_ENTRY(0x007f76ea, nfs::video::Nothing_7f76ea);
NFS_BIND_ENTRY(0x007f76ed, nfs::video::Nothing_7f76ed);
NFS_BIND_ENTRY(0x007f76f0, nfs::video::Nothing_7f76f0);
NFS_BIND_ENTRY(0x007f76f3, nfs::video::Nothing_7f76f3);
NFS_BIND_ENTRY(0x007f76f6, nfs::video::Nothing_7f76f6);
NFS_BIND_ENTRY(0x007f7719, nfs::video::Nothing_7f7719);
NFS_BIND_ENTRY(0x007f771f, nfs::video::Nothing_7f771f);
NFS_BIND_ENTRY(0x007f7727, nfs::video::Nothing_7f7727);
NFS_BIND_ENTRY(0x007f7653, nfs::video::Nothing_7f7653);
NFS_BIND_ENTRY(0x007f771c, nfs::video::Nothing_7f771c);
NFS_BIND_ENTRY(0x007f9d7e, nfs::video::Field20_7f9d7e);
NFS_BIND_ENTRY(0x007f9d82, nfs::video::Field18_7f9d82);
NFS_BIND_ENTRY(0x007fa44d, nfs::video::Field1c_7fa44d);
NFS_BIND_ENTRY(0x007fa451, nfs::video::Field4_7fa451);
NFS_BIND_ENTRY(0x007f84e4, nfs::video::Nothing_7f84e4);
NFS_BIND_ENTRY(0x007fbb7b, nfs::video::Nothing_7fbb7b);
NFS_BIND_ENTRY(0x007fd579, nfs::video::Nothing_7fd579);
NFS_BIND_ENTRY(0x0081681d, nfs::video::LeaveMmx_81681d);
NFS_BIND_ENTRY(0x007fe912, nfs::video::Nothing_7fe912);
