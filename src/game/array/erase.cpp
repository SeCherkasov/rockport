#include "game/array/erase.h"
#include "game/containers/policy_array.h"

#include "core/hook.h"

namespace nfs::array {

// All 28 native copies retain this thiscall2/full-iterator entry.
unsigned* NFS_THISCALL EraseRange(void* self, unsigned* first, unsigned* last) {
    return static_cast<Array*>(self)->EraseRange(first, last);
}

}  // namespace nfs::array

NFS_BIND_CODE(0x0041b7b0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041b7b0, nfs::array::EraseRange);
NFS_BIND_CODE(0x0041bd10, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041bd10, nfs::array::EraseRange);
NFS_BIND_CODE(0x0041ded0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041ded0, nfs::array::EraseRange);
NFS_BIND_CODE(0x0041df60, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041df60, nfs::array::EraseRange);
NFS_BIND_CODE(0x0041dff0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0041dff0, nfs::array::EraseRange);
NFS_BIND_CODE(0x00479390, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00479390, nfs::array::EraseRange);
NFS_BIND_CODE(0x00479420, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00479420, nfs::array::EraseRange);
NFS_BIND_CODE(0x004794b0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004794b0, nfs::array::EraseRange);
NFS_BIND_CODE(0x004c1370, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c1370, nfs::array::EraseRange);
NFS_BIND_CODE(0x004c14e0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c14e0, nfs::array::EraseRange);
NFS_BIND_CODE(0x004c1570, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c1570, nfs::array::EraseRange);
NFS_BIND_CODE(0x004c1600, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c1600, nfs::array::EraseRange);
NFS_BIND_CODE(0x004c1690, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004c1690, nfs::array::EraseRange);
NFS_BIND_CODE(0x004eac70, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004eac70, nfs::array::EraseRange);
NFS_BIND_CODE(0x004eb3d0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x004eb3d0, nfs::array::EraseRange);
NFS_BIND_CODE(0x0058b9f0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0058b9f0, nfs::array::EraseRange);
NFS_BIND_CODE(0x00637770, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00637770, nfs::array::EraseRange);
NFS_BIND_CODE(0x00676770, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00676770, nfs::array::EraseRange);
NFS_BIND_CODE(0x00676800, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00676800, nfs::array::EraseRange);
NFS_BIND_CODE(0x00676890, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x00676890, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a6620, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a6620, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a66b0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a66b0, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a6740, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a6740, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a67d0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a67d0, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a6860, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a6860, nfs::array::EraseRange);
NFS_BIND_CODE(0x006a68f0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x006a68f0, nfs::array::EraseRange);
NFS_BIND_CODE(0x0074cec0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x0074cec0, nfs::array::EraseRange);
NFS_BIND_CODE(0x007726a0, nfs::array::EraseRange);
NFS_DIAGNOSTIC_CODE(0x007726a0, nfs::array::EraseRange);
