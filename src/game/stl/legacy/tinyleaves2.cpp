#include "core/hook.h"
#include "core/original.h"

// More copies of the shared leaves of stl/tinyleaves.cpp, found among the
// bodies whose database range was split on 27.09. Each address below is
// the same function as the body it is registered with; the bytes were
// compared over the whole range.

namespace nfs::stl {

// Ours in stl/tinyleaves.cpp.
unsigned* NFS_THISCALL ClearTwo(unsigned* self);
unsigned* NFS_THISCALL ClearThree(unsigned* self);
unsigned NFS_THISCALL ReturnZero(void* /*self*/, unsigned);

}  // namespace nfs::stl

// 0x005AD860, 16 bytes (zFe2.obj): the bytes of 0x00408F90. No reference
// to it in the image.
NFS_BIND_CODE(0x005ad860, nfs::stl::ClearTwo);
NFS_DIAGNOSTIC_CODE(0x005ad860, nfs::stl::ClearTwo);
// 0x007F40D8, 13 bytes: the bytes of 0x00402660. No reference to it.
NFS_BIND_CODE(0x007f40d8, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x007f40d8, nfs::stl::ClearThree);
// 0x007EFE46 and 0x007F9B4D, 13 bytes each: `mov eax,ecx; xor ecx,ecx`
// and three stores of ecx to +0, +4 and +8 in another order (+4, +0, +8
// and +4, +8, +0); the three words are distinct, so the order is not
// observable. 0x007F9B4D is the element constructor 0x007F7DD0 pushes for
// the vector constructor iterator; 0x007EFE46 has no reference.
NFS_BIND_CODE(0x007efe46, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x007efe46, nfs::stl::ClearThree);
NFS_BIND_CODE(0x007f9b4d, nfs::stl::ClearThree);
NFS_DIAGNOSTIC_CODE(0x007f9b4d, nfs::stl::ClearThree);
// 0x007F20B8 (slot 0x1C of the device tables 0x008C2280, 0x008C22C0,
// 0x008C2308 and 0x008C2328) and 0x007F7722 (at 0x008C26D0), 5 bytes
// each: `xor eax,eax; ret 4`, the bytes of 0x00447AB0.
NFS_BIND_CODE(0x007f20b8, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x007f20b8, nfs::stl::ReturnZero);
NFS_BIND_CODE(0x007f7722, nfs::stl::ReturnZero);
NFS_DIAGNOSTIC_CODE(0x007f7722, nfs::stl::ReturnZero);
