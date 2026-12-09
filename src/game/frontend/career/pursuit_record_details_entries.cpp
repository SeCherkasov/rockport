#include "game/frontend/career/pursuit_record_details.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::pursuit_record_details_entries {
PursuitRecordDetailsScreen* NFS_THISCALL Initialize(
    PursuitRecordDetailsScreen* self, void* setup) { return self->Initialize(setup); }
void NFS_THISCALL Destroy(PursuitRecordDetailsScreen* self) { self->Destroy(); }
__attribute__((noipa)) PursuitRecordDetailsScreen* NFS_THISCALL Delete(
    PursuitRecordDetailsScreen* self, unsigned flags) { return self->Delete(flags); }
__attribute__((noipa)) PursuitRecordDetailsScreen* Create(void* setup) {
    return PursuitRecordDetailsScreen::Create(setup);
}
void NFS_THISCALL PublishDetails(PursuitRecordDetailsScreen* self) {
    self->PublishDetails();
}
}
#define DETAIL_ENTRY(address, name) \
    NFS_BIND_CODE(address, nfs::frontend::pursuit_record_details_entries::name); \
    NFS_DIAGNOSTIC_CODE(address, nfs::frontend::pursuit_record_details_entries::name)
DETAIL_ENTRY(0x547050, Initialize);
DETAIL_ENTRY(0x5470d0, Destroy);
DETAIL_ENTRY(0x5470b0, Delete);
DETAIL_ENTRY(0x571200, Create);
DETAIL_ENTRY(0x52e450, PublishDetails);
#undef DETAIL_ENTRY
