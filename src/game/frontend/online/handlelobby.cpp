#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/messenger_recipient_screen.h"

namespace nfs::sweep48 {
// 00540650: thiscall, RET10; only the message word is consumed.
void NFS_THISCALL HandleLobby_540650(void* self, unsigned message, unsigned, unsigned, unsigned) {
    static_cast<frontend::MessengerRecipientScreen*>(self)->HandleMessage(message);
}
}
NFS_BIND_CODE(0x00540650, nfs::sweep48::HandleLobby_540650);
NFS_DIAGNOSTIC_CODE(0x00540650, nfs::sweep48::HandleLobby_540650);
