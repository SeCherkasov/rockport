#include "game/frontend/screens/owned_dialog_session.h"
#include "core/hook.h"
namespace nfs::frontend::owned_dialog_entries {
void* __attribute__((noipa, force_align_arg_pointer)) Show(void* descriptor) {
    return OwnedDialogSession::Show(descriptor);
}
unsigned __attribute__((noipa, force_align_arg_pointer)) Dismiss(void* owner) {
    return OwnedDialogSession::Dismiss(owner);
}
unsigned __attribute__((noipa, force_align_arg_pointer)) Resolve(unsigned ownerToken) {
    return OwnedDialogSession::Resolve(ownerToken);
}
}
NFS_BIND_CODE(0x005983c0, nfs::frontend::owned_dialog_entries::Show);
NFS_DIAGNOSTIC_CODE(0x005983c0, nfs::frontend::owned_dialog_entries::Show);
NFS_BIND_CODE(0x0056c6e0, nfs::frontend::owned_dialog_entries::Dismiss);
NFS_DIAGNOSTIC_CODE(0x0056c6e0, nfs::frontend::owned_dialog_entries::Dismiss);
NFS_BIND_CODE(0x00598390, nfs::frontend::owned_dialog_entries::Resolve);
NFS_DIAGNOSTIC_CODE(0x00598390, nfs::frontend::owned_dialog_entries::Resolve);
