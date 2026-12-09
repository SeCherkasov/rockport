#include "game/frontend/online/quick_join_screen.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::quick_join_entries {
OnlineQuickJoinScreen* NFS_THISCALL Initialize(OnlineQuickJoinScreen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(OnlineQuickJoinScreen* self) { self->Destroy(); }
__attribute__((noipa)) OnlineQuickJoinScreen* NFS_THISCALL Delete(OnlineQuickJoinScreen* self, unsigned flags) {
    return self->Delete(flags);
}
__attribute__((noipa)) OnlineQuickJoinScreen* Create(void* setup) {
    return OnlineQuickJoinScreen::Create(setup);
}
void NFS_THISCALL Build(OnlineQuickJoinScreen* self) { self->BuildChoices(); }
__attribute__((noipa)) void NFS_THISCALL Notify(OnlineQuickJoinScreen* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
}
#define QUICK_JOIN_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::quick_join_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::quick_join_entries::name)
QUICK_JOIN_ENTRY(0x0054aa40, Initialize);
QUICK_JOIN_ENTRY(0x0054aab0, Delete);
QUICK_JOIN_ENTRY(0x0054aad0, Destroy);
QUICK_JOIN_ENTRY(0x00521e60, Build);
QUICK_JOIN_ENTRY(0x00535aa0, Notify);
QUICK_JOIN_ENTRY(0x00554a70, Create);
#undef QUICK_JOIN_ENTRY
