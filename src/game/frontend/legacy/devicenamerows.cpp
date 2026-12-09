#include "core/original.h"
#include "core/hook.h"
#include "game/frontend/screens/messenger_recipient_screen.h"

namespace nfs::frontend {
// 005409A0: thiscall, no stack arguments, bare RET.
void NFS_THISCALL BuildDeviceNameRows_5409a0(void* self) {
    static_cast<MessengerRecipientScreen*>(self)->RebuildRecipients();
}
}
NFS_BIND_CODE(0x005409a0, nfs::frontend::BuildDeviceNameRows_5409a0);
NFS_DIAGNOSTIC_CODE(0x005409a0, nfs::frontend::BuildDeviceNameRows_5409a0);
