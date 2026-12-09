#include "game/frontend/online/online_email_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::online_email_entries {
OnlineEmailEntryScreen* NFS_THISCALL Initialize(OnlineEmailEntryScreen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(OnlineEmailEntryScreen* self) { self->Destroy(); }
__attribute__((noipa)) OnlineEmailEntryScreen* NFS_THISCALL Delete(OnlineEmailEntryScreen* self, unsigned flags) {
    return self->Delete(flags);
}
__attribute__((noipa)) OnlineEmailEntryScreen* Create(void* setup) {
    return OnlineEmailEntryScreen::Create(setup);
}
void NFS_THISCALL Build(OnlineEmailEntryScreen* self) { self->BuildInput(); }
__attribute__((noipa)) void NFS_THISCALL Notify(OnlineEmailEntryScreen* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
}
#define ONLINE_EMAIL_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::online_email_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::online_email_entries::name)
ONLINE_EMAIL_ENTRY(0x0054a730, Initialize);
ONLINE_EMAIL_ENTRY(0x0054a780, Delete);
ONLINE_EMAIL_ENTRY(0x0054a7a0, Destroy);
ONLINE_EMAIL_ENTRY(0x00534bd0, Notify);
ONLINE_EMAIL_ENTRY(0x00534de0, Build);
ONLINE_EMAIL_ENTRY(0x00554130, Create);
#undef ONLINE_EMAIL_ENTRY
