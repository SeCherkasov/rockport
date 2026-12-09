#include "game/frontend/career/rap_sheet_rankings.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::rankings_entries {
using Screen = RapSheetRankingsScreen;
__attribute__((noipa)) Screen* NFS_THISCALL Initialize(Screen* self, unsigned setup) {
    return self->Initialize(setup);
}
void NFS_THISCALL Destroy(Screen* self) { self->Destroy(); }
__attribute__((noipa)) Screen* NFS_THISCALL Delete(Screen* self, unsigned flags) {
    return self->Delete(flags);
}
__attribute__((noipa)) Screen* Create(void* setup) { return Screen::Create(setup); }
__attribute__((noipa)) Screen* NFS_THISCALL DeleteList(void* self, unsigned flags) {
    return reinterpret_cast<Screen*>(static_cast<unsigned char*>(self) - 0x2C)->Delete(flags);
}
__attribute__((noipa)) void NFS_THISCALL Notify(Screen* self, unsigned message,
                                              unsigned first, unsigned second, unsigned third) {
    self->HandleMessage(message, first, second, third);
}
__attribute__((noipa)) void NFS_THISCALL NotifyList(void* self, unsigned message,
                                                  unsigned first, unsigned second, unsigned third) {
    reinterpret_cast<Screen*>(static_cast<unsigned char*>(self) - 0x2C)->HandleMessage(message, first, second, third);
}
void NFS_THISCALL RebuildRows(Screen* self) { self->RebuildRows(); }
void NFS_THISCALL PublishPage(Screen* self) { self->PublishPage(); }
}  // namespace nfs::frontend::rankings_entries

#define RANKINGS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::rankings_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::rankings_entries::name)
RANKINGS_ENTRY(0x005471B0, Initialize);
RANKINGS_ENTRY(0x00547580, Destroy);
RANKINGS_ENTRY(0x00547560, Delete);
RANKINGS_ENTRY(0x005712C0, Create);
RANKINGS_ENTRY(0x00547550, DeleteList);
RANKINGS_ENTRY(0x005475A0, Notify);
RANKINGS_ENTRY(0x0054FC80, NotifyList);
RANKINGS_ENTRY(0x0052E750, RebuildRows);
RANKINGS_ENTRY(0x0051EE90, PublishPage);
#undef RANKINGS_ENTRY
