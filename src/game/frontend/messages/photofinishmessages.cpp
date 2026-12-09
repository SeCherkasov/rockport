#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/photofinishscreen.h"

namespace nfs::frontend {
// The first argument is also the live arena allocation/count/tick scratch cell.
void NFS_THISCALL PhotoFinishScreen_NotificationMessage(
    void* self, unsigned key, unsigned, unsigned, unsigned) {
    const unsigned heldKey = *static_cast<volatile unsigned*>(&key);
    static_cast<PhotoFinishScreen*>(self)->HandleMessage(heldKey, key);
}
}
NFS_BIND_CODE(0x005a7ea0, nfs::frontend::PhotoFinishScreen_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x005a7ea0, nfs::frontend::PhotoFinishScreen_NotificationMessage);
