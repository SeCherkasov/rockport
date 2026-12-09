#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/messenger_overlay_screen.h"

namespace nfs::frontend {
void NFS_THISCALL HandleMessengerMessage_53a0f0(void* self, unsigned message,
                                              void* payload, unsigned third,
                                              unsigned fourth) {
    static_cast<MessengerOverlayScreen*>(self)->HandleMessageArguments(message, payload, third, fourth);
}
}
NFS_BIND_CODE(0x0053a0f0, nfs::frontend::HandleMessengerMessage_53a0f0);
NFS_DIAGNOSTIC_CODE(0x0053a0f0, nfs::frontend::HandleMessengerMessage_53a0f0);
