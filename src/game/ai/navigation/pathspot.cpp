#include "core/original.h"
#include "core/hook.h"
#include "game/ai/navigation/path_spot.h"
#include "game/world/roads/wroadnav.h"

namespace nfs::ai {
void NFS_THISCALL InitNav_408b00(void* self, void* nav) {
    static_cast<world::WRoadNav*>(nav)->InitializeFromSpot(static_cast<path_spot*>(self));
}
}

NFS_BIND_CODE(0x00408b00, nfs::ai::InitNav_408b00);
NFS_DIAGNOSTIC_CODE(0x00408b00, nfs::ai::InitNav_408b00);
