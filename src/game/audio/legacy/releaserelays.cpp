#include "core/hook.h"
#include "core/original.h"

// Byte copies of Relay_4dd320 (audio/sfxobjcollision2.cpp): `mov eax,[ecx];
// jmp [eax+0x20]`. They sit in the same stretch of audio objects
// (0x004DA000..0x004E1000). The built Relay_4dd320 is the same tail jump
// (`mov (%ecx),%eax; jmp *0x20(%eax)`), so whatever the slot takes goes
// through untouched and the copies need no arity of their own.

namespace nfs::audio {

// audio/sfxobjcollision2.cpp.
void NFS_THISCALL Relay_4dd320(void* self);

}  // namespace nfs::audio

// 0x004DAA50, 0x004DFD80 and 0x004E0EA0, 5 bytes each.
NFS_BIND_CODE(0x004daa50, nfs::audio::Relay_4dd320);
NFS_DIAGNOSTIC_CODE(0x004daa50, nfs::audio::Relay_4dd320);
