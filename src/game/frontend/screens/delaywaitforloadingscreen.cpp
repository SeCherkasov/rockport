#include "game/runtime/flow/manager.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep01 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x00659710, `ret`: one step of the game-flow machine that waits for the
// loading screen. The three words at 0x00925E70 are the next step, its
// argument and its name; which of the two steps is chosen is decided by the
// flag at 0x008F3F38, and the byte at 0x00925E84 is cleared on the way in
// either case.
void DelayWaitForLoadingScreen() {
    const bool ready = Global<unsigned char>(NFS_AT(data_008F3F38)) == 0;
    if (Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) != 0) {
        Global<unsigned char>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, asynchronous))) = 0;
    }
    if (ready) {
        Global<unsigned>(NFS_AT(publishedGameFlow)) = CodeAddress(0x00659710u);
        Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepName))) = NFS_AT(rdata_008A8D30);
    } else {
        Global<unsigned>(NFS_AT(publishedGameFlow)) = CodeAddress(0x0064b6d0u);
        Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepName))) = NFS_AT(rdata_008A8D4C);
    }
    Global<unsigned>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, stepArgument))) = 0;
}

}  // namespace nfs::sweep01

NFS_BIND_CODE(0x00659710, nfs::sweep01::DelayWaitForLoadingScreen);
NFS_DIAGNOSTIC_CODE(0x00659710, nfs::sweep01::DelayWaitForLoadingScreen);
