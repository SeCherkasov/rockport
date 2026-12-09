#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Leaves packed in front of Poison3_7fa220 (video/codecrings.cpp),
// next to video/codecslots.cpp. None has a caller or a reference in the
// image; the database glued them onto 0x007FA1xx until the boundary seeds
// of 27.09.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// Ours in video/codecrings.cpp: both words of `this` set to 7, the 7
// answered.
unsigned NFS_THISCALL Poison7_7faa39(void* self);

// 0x007FA20E, 9 bytes. Puts the codec table 0x008C27A8 at +0 and answers
// the object (`mov eax,ecx` first), where SetTable_7f9ce1
// (video/codecslots.cpp) leaves eax alone. Thiscall, no stack words, `ret`.
void* NFS_THISCALL SetTable_7fa20e(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008C279C, 0xc);
    return self;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fa20e, nfs::video::SetTable_7fa20e);
NFS_DIAGNOSTIC_CODE(0x007fa20e, nfs::video::SetTable_7fa20e);
// 0x007FA217, 9 bytes: `push 7; pop eax; mov [ecx],eax; mov [ecx+4],eax;
// ret`, the bytes of 0x007FA22B, which codecleaves.cpp registers on the
// same body.
NFS_BIND_CODE(0x007fa217, nfs::video::Poison7_7faa39);
NFS_DIAGNOSTIC_CODE(0x007fa217, nfs::video::Poison7_7faa39);
