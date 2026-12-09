#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// TestGlobals, zEAXSound.obj.

namespace nfs::leaf18 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// --------------------------------------------------------------- 0x004B8C40

// Four globals asked in a row, and the answer is in al alone.
//
// The last of the four is a signed comparison against a count less one, and
// `jl` there means "true", not "false": the run of three `jne` before it all
// land on the same `mov al,0x1`.
bool TestGlobals_4b8c40() {
    if (NFS_OBJ(bss_00912270, .field_FC) != nullptr) {
        return true;
    }
    if (NFS_OBJ(bss_00912270, .field_108) != 0) {
        return true;
    }
    if (NFS_OBJ(bss_00912270, .field_10D) != 0) {
        return true;
    }
    if (NFS_OBJ(bss_00912270, .field_9C) < NFS_OBJ(bss_00912270, .field_A0) - 1) {
        return true;
    }
    return false;
}

}  // namespace nfs::leaf18

NFS_BIND_CODE(0x004b8c40, nfs::leaf18::TestGlobals_4b8c40);
NFS_DIAGNOSTIC_CODE(0x004b8c40, nfs::leaf18::TestGlobals_4b8c40);
