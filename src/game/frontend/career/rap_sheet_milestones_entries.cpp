#include "game/frontend/career/rap_sheet_milestones.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::milestones_entries {
using Screen = RapSheetMilestonesScreen;
__attribute__((noipa)) Screen* NFS_THISCALL Initialize(Screen* self, unsigned setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) { self->Destroy(); }
__attribute__((noipa)) Screen* NFS_THISCALL Delete(Screen* self, unsigned flags) { return self->Delete(flags); }
__attribute__((noipa)) Screen* Create(void* setup) { return Screen::Create(setup); }
__attribute__((noipa)) Screen* NFS_THISCALL DeleteList(void* self, unsigned flags) {
    auto* const screen = reinterpret_cast<Screen*>(static_cast<unsigned char*>(self) - 0x2c);
    return screen->Delete(flags);
}
__attribute__((noipa)) void NFS_THISCALL Notify(Screen* self, unsigned message, unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
__attribute__((noipa)) void NFS_THISCALL NotifyList(void* self, unsigned message, unsigned first, unsigned second, unsigned third) {
    auto* const screen = reinterpret_cast<Screen*>(static_cast<unsigned char*>(self) - 0x2c);
    screen->HandleMessage(message, first, second, third);
}
void NFS_THISCALL Refresh(void* self) {
    reinterpret_cast<Screen*>(static_cast<unsigned char*>(self) - 0x2c)->RefreshHeader();
}
void NFS_THISCALL BuildRows(Screen* self) { self->BuildRows(); }
void NFS_THISCALL Preview(Screen* self) { self->PreviewSelection(); }
int NFS_THISCALL Query(Screen* self, unsigned key, unsigned value) { return self->Query(key, value); }
}  // namespace nfs::frontend::milestones_entries

#define MILESTONES_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::milestones_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::milestones_entries::name)
MILESTONES_ENTRY(0x0055a9a0, Initialize);
MILESTONES_ENTRY(0x0055ac20, Destroy);
MILESTONES_ENTRY(0x0055ac00, Delete);
MILESTONES_ENTRY(0x00571440, Create);
MILESTONES_ENTRY(0x0055abf0, DeleteList);
MILESTONES_ENTRY(0x00551f80, Notify);
MILESTONES_ENTRY(0x0055ac90, NotifyList);
MILESTONES_ENTRY(0x0052fb70, Refresh);
MILESTONES_ENTRY(0x00552440, BuildRows);
MILESTONES_ENTRY(0x005481c0, Preview);
MILESTONES_ENTRY(0x00511900, Query);
#undef MILESTONES_ENTRY
