#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/edit_game_details.h"

namespace nfs::frontend {
void NFS_THISCALL PublishRaceDetails_53c8a0(void* self) {
    static_cast<EditGameDetails*>(self)->PublishTrackDetails();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0053c8a0, nfs::frontend::PublishRaceDetails_53c8a0);
NFS_DIAGNOSTIC_CODE(0x0053c8a0, nfs::frontend::PublishRaceDetails_53c8a0);
