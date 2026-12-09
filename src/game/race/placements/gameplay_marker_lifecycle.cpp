#include "game/race/original_data/objects.h"
#include "game/race/placements/gameplay_marker.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
void GameplayMarker::Destroy() {
    static_cast<volatile GameplayObject*>(&object)->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, marker));
    object.Destroy();
}
}  // namespace nfs::race
