#include "core/hook.h"
#include "core/original.h"

// Byte copies of the ring leaves of audio/speechrings.cpp found in other
// units, registered against the existing functions. None is referenced.

namespace nfs::audio {

// audio/speechrings.cpp.
void NFS_THISCALL Clear_703200(void* self);
unsigned long long NFS_THISCALL Pair_703220(void* self);
void* NFS_THISCALL Assign_7032e0(void* self, unsigned high, unsigned low);
void* NFS_THISCALL Construct_703300(void* self);
// audio/eaxleaves.cpp.
unsigned NFS_THISCALL Create_4ac110(void* self);

}  // namespace nfs::audio

// 0x006557E0, 17 bytes, zMisc.obj: words +0/+4 zero, +8 at itself.
NFS_BIND_CODE(0x006557e0, nfs::audio::Clear_703200);
NFS_DIAGNOSTIC_CODE(0x006557e0, nfs::audio::Clear_703200);
// 0x00655800, 18 bytes, zMisc.obj: edx:eax the pair, or zero.
NFS_BIND_CODE(0x00655800, nfs::audio::Pair_703220);
NFS_DIAGNOSTIC_CODE(0x00655800, nfs::audio::Pair_703220);
// 0x00655AB0, 16 bytes, zMisc.obj: the constructor answering this.
NFS_BIND_CODE(0x00655ab0, nfs::audio::Construct_703300);
NFS_DIAGNOSTIC_CODE(0x00655ab0, nfs::audio::Construct_703300);
// 0x006C7010, 18 bytes, zPlatform.obj: +0 the second word, +4 the first,
// `ret 0x8`, answers this.
NFS_BIND_CODE(0x006c7010, nfs::audio::Assign_7032e0);
NFS_DIAGNOSTIC_CODE(0x006c7010, nfs::audio::Assign_7032e0);
// 0x0045CFE0, 8 bytes, zBWare.obj: `call 0x007EC1A7; mov al,1; ret`.
NFS_BIND_CODE(0x0045cfe0, nfs::audio::Create_4ac110);
NFS_DIAGNOSTIC_CODE(0x0045cfe0, nfs::audio::Create_4ac110);
