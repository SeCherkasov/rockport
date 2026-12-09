#include "game/frontend/career/rap_sheet_career_counters.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::career_counters_entries {
using Screen = RapSheetCareerCountersScreen;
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
}  // namespace nfs::frontend::career_counters_entries

#define CAREER_COUNTERS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::career_counters_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::career_counters_entries::name)
CAREER_COUNTERS_ENTRY(0x0052DA20, Initialize);
CAREER_COUNTERS_ENTRY(0x0052DD00, Destroy);
CAREER_COUNTERS_ENTRY(0x0052DCE0, Delete);
CAREER_COUNTERS_ENTRY(0x00571140, Create);
CAREER_COUNTERS_ENTRY(0x0052DCD0, DeleteList);
CAREER_COUNTERS_ENTRY(0x0052DD20, Notify);
CAREER_COUNTERS_ENTRY(0x00544DC0, NotifyList);
#undef CAREER_COUNTERS_ENTRY
