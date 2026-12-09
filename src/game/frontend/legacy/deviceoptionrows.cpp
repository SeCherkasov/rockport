#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/messenger_recipient_screen.h"

namespace nfs::frontend {
// 00540770: thiscall, no stack arguments, bare RET.
void NFS_THISCALL BuildDeviceOptionRows_540770(void* self) {
    static_cast<MessengerRecipientScreen*>(self)->BuildVisibleRows();
}
}
NFS_BIND_CODE(0x00540770, nfs::frontend::BuildDeviceOptionRows_540770);
NFS_DIAGNOSTIC_CODE(0x00540770, nfs::frontend::BuildDeviceOptionRows_540770);
