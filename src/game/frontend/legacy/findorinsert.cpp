#include "core/hook.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::sweep13 {
void* NFS_THISCALL FindOrInsert_7aec00(void* self, unsigned key) {
    return static_cast<frontend::CarCustomizeManager*>(self)->FindPartSlot(key);
}
}  // namespace nfs::sweep13
NFS_BIND_CODE(0x007aec00, nfs::sweep13::FindOrInsert_7aec00);
NFS_DIAGNOSTIC_CODE(0x007aec00, nfs::sweep13::FindOrInsert_7aec00);
