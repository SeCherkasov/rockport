#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/postraceresultsscreen.h"

namespace nfs::frontend {
void NFS_THISCALL HandlePhotoMasterMessage_5a7120(void* self, unsigned key,
                                                unsigned, unsigned, unsigned) {
    const unsigned heldKey = *static_cast<volatile unsigned*>(&key);
    static_cast<PostRaceResultsScreen*>(self)->HandleMessage(heldKey, key);
}
}
NFS_BIND_CODE(0x005a7120, nfs::frontend::HandlePhotoMasterMessage_5a7120);
NFS_DIAGNOSTIC_CODE(0x005a7120, nfs::frontend::HandlePhotoMasterMessage_5a7120);
