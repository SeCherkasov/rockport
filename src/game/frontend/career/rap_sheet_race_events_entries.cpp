#include "game/frontend/career/rap_sheet_race_events.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::race_events_entries {
using Screen = RapSheetRaceEventsScreen;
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
unsigned NFS_THISCALL Query(Screen* self, unsigned key, unsigned value) { return self->Query(key, value); }
}  // namespace nfs::frontend::race_events_entries

#define RACE_EVENTS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::race_events_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::race_events_entries::name)
RACE_EVENTS_ENTRY(0x0055aca0, Initialize);
RACE_EVENTS_ENTRY(0x0055af20, Destroy);
RACE_EVENTS_ENTRY(0x0055af00, Delete);
RACE_EVENTS_ENTRY(0x00571500, Create);
RACE_EVENTS_ENTRY(0x0055aef0, DeleteList);
RACE_EVENTS_ENTRY(0x00552570, Notify);
RACE_EVENTS_ENTRY(0x0055af90, NotifyList);
RACE_EVENTS_ENTRY(0x0052ffc0, Refresh);
RACE_EVENTS_ENTRY(0x005529f0, BuildRows);
RACE_EVENTS_ENTRY(0x00548300, Preview);
RACE_EVENTS_ENTRY(0x00511960, Query);
#undef RACE_EVENTS_ENTRY
