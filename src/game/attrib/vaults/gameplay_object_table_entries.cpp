#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/objects/gameplay_object.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
void NFS_THISCALL Insert_5e41a0(void* self, void* item) {
    static_cast<GameplayManager*>(self)->RegisterObject(static_cast<race::GameplayObject*>(item));
}
}
namespace nfs::race {
void NFS_THISCALL Drop_5dd8e0(void* self, void* item) {
    static_cast<attrib::GameplayManager*>(self)->UnregisterObject(static_cast<GameplayObject*>(item));
}
}

NFS_BIND_CODE(0x005e41a0, nfs::attrib::Insert_5e41a0);
NFS_DIAGNOSTIC_CODE(0x005e41a0, nfs::attrib::Insert_5e41a0);
NFS_BIND_CODE(0x005dd8e0, nfs::race::Drop_5dd8e0);
NFS_DIAGNOSTIC_CODE(0x005dd8e0, nfs::race::Drop_5dd8e0);
