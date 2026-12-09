#include "game/frontend/career/career_session_screen.h"
#include "core/hook.h"

namespace nfs::frontend::career_session_entries {
CareerSessionScreen* NFS_THISCALL Initialize(CareerSessionScreen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(CareerSessionScreen* self) { self->Destroy(); }
__attribute__((noipa)) CareerSessionScreen* NFS_THISCALL Delete(CareerSessionScreen* self, unsigned flags) {
    return self->Delete(flags);
}
void NFS_THISCALL Build(CareerSessionScreen* self) { self->BuildMenu(); }
__attribute__((noipa)) void NFS_THISCALL Notify(CareerSessionScreen* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
}
#define CAREER_SESSION_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::career_session_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::career_session_entries::name)
CAREER_SESSION_ENTRY(0x00549300, Initialize);
CAREER_SESSION_ENTRY(0x00549350, Delete);
CAREER_SESSION_ENTRY(0x00549370, Destroy);
CAREER_SESSION_ENTRY(0x00532890, Build);
CAREER_SESSION_ENTRY(0x00532570, Notify);
#undef CAREER_SESSION_ENTRY
