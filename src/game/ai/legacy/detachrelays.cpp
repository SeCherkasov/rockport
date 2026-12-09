#include "core/hook.h"
#include "core/original.h"

// A byte copy of the adjustor Relay_4338b0 (ai/aipursuit3.cpp): `add ecx,
// -0x1C; mov eax,[ecx]; jmp [eax+0xC]`. The built Relay_4338b0 ends on the
// same tail jump (`jmp *%eax` with ecx moved down 0x1C and the stack
// untouched), so the copy's slot gets its words as they came.

namespace nfs::ai {

// ai/aipursuit3.cpp.
unsigned char NFS_THISCALL Relay_4338b0(void* self, void* object);

}  // namespace nfs::ai

// 0x0040B060, 8 bytes.
NFS_BIND_CODE(0x0040b060, nfs::ai::Relay_4338b0);
NFS_DIAGNOSTIC_CODE(0x0040b060, nfs::ai::Relay_4338b0);
