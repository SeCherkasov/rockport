#include "game/frontend/career/rap_sheet_vehicle_records.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::vehicle_records_entries {
using Screen = RapSheetVehicleRecordsScreen;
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
}  // namespace nfs::frontend::vehicle_records_entries

#define VEHICLE_RECORDS_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::vehicle_records_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::vehicle_records_entries::name)
VEHICLE_RECORDS_ENTRY(0x00546A50, Initialize);
VEHICLE_RECORDS_ENTRY(0x00546F90, Destroy);
VEHICLE_RECORDS_ENTRY(0x00546F70, Delete);
VEHICLE_RECORDS_ENTRY(0x005710E0, Create);
VEHICLE_RECORDS_ENTRY(0x00546F60, DeleteList);
VEHICLE_RECORDS_ENTRY(0x0052D5E0, Notify);
VEHICLE_RECORDS_ENTRY(0x00546FB0, NotifyList);
VEHICLE_RECORDS_ENTRY(0x0052D640, RebuildRows);
#undef VEHICLE_RECORDS_ENTRY
