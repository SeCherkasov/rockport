#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::sweep02 {

// 0x006FD190: thiscall, no stack arguments.
bool NFS_THISCALL FieldAt2acGreaterThan2(void* self) {
    return *reinterpret_cast<int*>(static_cast<char*>(self) + 0x2ac) > 2;
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006fd190, nfs::sweep02::FieldAt2acGreaterThan2);
NFS_DIAGNOSTIC_CODE(0x006fd190, nfs::sweep02::FieldAt2acGreaterThan2);
