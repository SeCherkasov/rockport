#include "game/frontend/career/rap_sheet_infractions.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::infractions_entries {
using Screen = RapSheetInfractionsScreen;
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
}  // namespace nfs::frontend::infractions_entries

#define INFRACTIONS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::infractions_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::infractions_entries::name)
INFRACTIONS_ENTRY(0x005466D0, Initialize);
INFRACTIONS_ENTRY(0x005469B0, Destroy);
INFRACTIONS_ENTRY(0x00546990, Delete);
INFRACTIONS_ENTRY(0x00571080, Create);
INFRACTIONS_ENTRY(0x00546980, DeleteList);
INFRACTIONS_ENTRY(0x005469D0, Notify);
INFRACTIONS_ENTRY(0x0054FC60, NotifyList);
INFRACTIONS_ENTRY(0x0052CF40, RebuildRows);
#undef INFRACTIONS_ENTRY
