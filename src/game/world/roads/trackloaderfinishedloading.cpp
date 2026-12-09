#include "game/runtime/flow/manager.h"
#include "game/init/world_load_startup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {

namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006595E0. Putting the hook at 0x00925E70 back to its default: the handler,
// its table, a cleared word, and a flag byte the original only writes when it
// is not already clear.
void TrackLoader_FinishedLoading() {
    if (Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) != 0u) {
        Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 0u;
    }
    Global<unsigned>(NFS_AT(publishedGameFlow)) = reinterpret_cast<unsigned>(&init::WorldLoadStartup::Begin);
    Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepName))) = NFS_AT(rdata_008A8D0C);
    Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepArgument))) = 0u;
}
NFS_BIND_CODE(0x006595e0, nfs::world::TrackLoader_FinishedLoading);
NFS_DIAGNOSTIC_CODE(0x006595e0, nfs::world::TrackLoader_FinishedLoading);

}  // namespace nfs::world
