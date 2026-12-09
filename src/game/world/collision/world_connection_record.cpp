#include "game/world/collision/world_connection_record.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {

WorldConnectionRecord* WorldConnectionRecord::Initialize() {
    unknown60 = 0u;
    references = 1u;
    matrixBits[0] = 0x3f800000u;
    matrixBits[1] = 0u;
    matrixBits[2] = 0u;
    matrixBits[3] = 0u;
    matrixBits[4] = 0u;
    matrixBits[5] = 0x3f800000u;
    matrixBits[6] = 0u;
    matrixBits[7] = 0u;
    matrixBits[8] = 0u;
    matrixBits[9] = 0u;
    matrixBits[10] = 0x3f800000u;
    matrixBits[11] = 0u;
    matrixBits[12] = 0u;
    matrixBits[13] = 0u;
    matrixBits[14] = 0u;
    matrixBits[15] = 0x3f800000u;
    firstViewBits[0] = 0u;
    firstViewBits[1] = 0u;
    firstViewBits[2] = 0u;
    secondViewBits[0] = 0u;
    secondViewBits[1] = 0u;
    secondViewBits[2] = 0u;
    return this;
}

void WorldConnectionRecord::ClearCachedViews() {
    firstViewBits[0] = 0u;
    firstViewBits[1] = 0u;
    firstViewBits[2] = 0u;
    secondViewBits[0] = 0u;
    secondViewBits[1] = 0u;
    secondViewBits[2] = 0u;
    unknown60 = 0u;
}

void* NFS_THISCALL ConstructIdentity_7687e0(void* self) {
    return static_cast<WorldConnectionRecord*>(self)->Initialize();
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007687e0, nfs::world::ConstructIdentity_7687e0);
NFS_DIAGNOSTIC_CODE(0x007687e0, nfs::world::ConstructIdentity_7687e0);
