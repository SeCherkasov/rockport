#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/manager/resources.h"
#include "game/runtime/flow/manager.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// 659770: final audio-load callback, void cdecl0/RET0. Borrow the existing
// flow record; preserve the byte readiness publication before scheduling.
void FrontendResources::CompleteAudioLoading() {
    auto& flow = *reinterpret_cast<game::GameFlowManager*>(NFS_AT(publishedGameFlow));
    unsigned char value = flow.asynchronous;
    if (value != 0) {
        value = 0;
        flow.asynchronous = value;
    }
    LoadingScreenMayAdvance() = 1;
    // Keep the old local-value test, including its unreachable second clear.
    if (value != 0) {
        flow.asynchronous = 0;
    }
    flow.pendingStep = CodeAddress<game::GameFlowManager::StepCallback>(0x00659710u);
    flow.stepName = reinterpret_cast<const char*>(NFS_AT(rdata_008A8D30));
    flow.stepArgument = nullptr;
}
} // namespace nfs::frontend

NFS_BIND_CODE(0x00659770, nfs::frontend::FrontendResources::CompleteAudioLoading);
NFS_DIAGNOSTIC_CODE(0x00659770, nfs::frontend::FrontendResources::CompleteAudioLoading);
