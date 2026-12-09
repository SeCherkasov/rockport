#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
void NFS_THISCALL EditGameDetails_NotificationMessage(void* self, unsigned message,
                                                    void* widget, unsigned, unsigned) {
    static_cast<EditGameDetails*>(self)->HandleMessage(message, widget);
}
}
NFS_BIND_CODE(0x0055e9c0, nfs::frontend::EditGameDetails_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x0055e9c0, nfs::frontend::EditGameDetails_NotificationMessage);
