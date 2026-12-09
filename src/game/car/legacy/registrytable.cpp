#include "game/sim/object_index_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Element address in the table of vectors at 0x0092CD18, stride 0x60, the
// same table car/physicshelpers3.cpp (0x0067AC20) appends to by index. No
// reference to the body is left in the image; placed with that table.

namespace nfs::car {

// 0x0040B5C0, 16 bytes (the database range runs to 0x0040B5D7 and also
// holds the next body, `mov [ecx],0x890ec8; ret` at 0x0040B5D0). Answers
// 0x0092CD18 + index * 0x60. Cdecl, bare `ret`.
void* Entry_40b5c0(int index) {
    return reinterpret_cast<unsigned char*>(::nfs::sim::ObjectIndexStorage::Address()) + index * 0x60;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0040b5c0, nfs::car::Entry_40b5c0);
NFS_DIAGNOSTIC_CODE(0x0040b5c0, nfs::car::Entry_40b5c0);
