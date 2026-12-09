#include "game/frontend/career/career_main_screen.h"
#include "core/hook.h"

namespace nfs::frontend::career_main_entries {
CareerMainScreen* NFS_THISCALL Initialize(CareerMainScreen* self, void* setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(CareerMainScreen* self) { self->Destroy(); }
__attribute__((noipa)) CareerMainScreen* NFS_THISCALL Delete(CareerMainScreen* self, unsigned flags) {
    return self->Delete(flags);
}
void NFS_THISCALL Build(CareerMainScreen* self) { self->BuildMenu(); }
__attribute__((noipa)) void NFS_THISCALL Notify(CareerMainScreen* self, unsigned message,
                                             unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
}
#define CAREER_MAIN_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::career_main_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::career_main_entries::name)
CAREER_MAIN_ENTRY(0x00549280, Initialize);
CAREER_MAIN_ENTRY(0x005492D0, Delete);
CAREER_MAIN_ENTRY(0x005492F0, Destroy);
CAREER_MAIN_ENTRY(0x00532220, Build);
CAREER_MAIN_ENTRY(0x00531EA0, Notify);
#undef CAREER_MAIN_ENTRY
