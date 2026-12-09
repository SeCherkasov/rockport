#include "game/net/containers/record_cell.h"
#include "core/hook.h"

namespace nfs::net {

void* RecordCell::Read(const RecordCell* cell) {
    return cell == nullptr ? nullptr : static_cast<const volatile RecordCell*>(cell)->record;
}

namespace record_cell_entries {
// 83E2E0: cdecl, two stack words. Only the second is ever consumed.
void* Read(const void*, const RecordCell* cell) {
    return RecordCell::Read(cell);
}
}  // namespace record_cell_entries

}  // namespace nfs::net

NFS_BIND_CODE(0x0083e2e0, nfs::net::record_cell_entries::Read);
NFS_DIAGNOSTIC_CODE(0x0083e2e0, nfs::net::record_cell_entries::Read);
