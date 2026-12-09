#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep02 {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x006BEBE0 and 0x006BECC0: byte-identical bodies (another duplicated
// instantiation). cdecl, two float stack arguments. Stores v1 into slot n's
// field at +0x14 of a 24-byte record array (base pointer at 0x00982AC4,
// index at 0x00982AD4), and v2 into byte 0 of slot n+1 -- read directly off
// the address arithmetic (base + n*24 + 0x14, base + (n+1)*24) rather than
// restructured into a named field layout the disassembly doesn't show.
void AppendEdgePair(float v1, float v2) {
    int n = *reinterpret_cast<int*>(NFS_AT_INT(bss_00982AD4));
    unsigned char* base = *reinterpret_cast<unsigned char**>(NFS_AT_INT(bss_00982AC4));
    *reinterpret_cast<float*>(base + n * 24 + 0x14) = v1;
    *reinterpret_cast<float*>(base + (n + 1) * 24) = v2;
    *reinterpret_cast<int*>(NFS_AT_INT(bss_00982AD4)) = n + 1;
}

// 0x006C29A0: cdecl, no arguments, no `this`. True when the global at
// 0x00901830 is less than 2.
bool GlobalStateBelow2() {
    return static_cast<int>(NFS_OBJ(data_00901830, .field_00)) < 2;
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006bebe0, nfs::sweep02::AppendEdgePair);
NFS_DIAGNOSTIC_CODE(0x006bebe0, nfs::sweep02::AppendEdgePair);
NFS_BIND_CODE(0x006becc0, nfs::sweep02::AppendEdgePair);
NFS_DIAGNOSTIC_CODE(0x006becc0, nfs::sweep02::AppendEdgePair);
NFS_BIND_CODE(0x006c29a0, nfs::sweep02::GlobalStateBelow2);
NFS_DIAGNOSTIC_CODE(0x006c29a0, nfs::sweep02::GlobalStateBelow2);
