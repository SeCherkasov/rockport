#include "game/runtime/flow/manager.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/sim/world.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/input/joy_input.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/frontend/original_data/objects.h"
namespace nfs::frontend {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}
bool NFS_THISCALL NameExists_516b50(void*,const char*);
namespace {
template<class T> T& At(void* base,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base)+offset);
}
}
bool JoyInput::BindControllers() {

    bool answered = false;

    if (NFS_OBJ(publishedGameFlow, .state) != 6 &&
        FEManager::Current()->allowControllerPromptsDuringSimulation == 0) {
        Queue()->liveInput = 0;
        return answered;
    }

    void* state = NFS_OBJ(bss_0091CF90, .field_00);
    unsigned forced = 0;
    if ((At<unsigned char>(state, 0x12c) & 4) != 0 &&
        At<unsigned char>(state, 0x00) == 2) {
        forced = 1;
    }

    const unsigned single = ::nfs::sim::SimulationWorld::UserMode();
    state = NFS_OBJ(bss_0091CF90, .field_00);
    const int first = At<signed char>(state, 0x0c);
    const unsigned char alone =
        static_cast<unsigned char>((single == 1 ? 1u : 0u) | forced);

    int second = -1;
    if (first == -1) {
        return false;
    }
    if (alone != 0) {
        second = At<signed char>(state, 0x0d);
    }

    Queue(first == 4 ? 0 : first)->liveInput = 1;
    if (second != -1) {
        Queue(second == 4 ? 0 : second)->liveInput = 1;
    }

    FEManager* const owner = FEManager::Current();
    if (Queue(first)->ActiveDevice() == 0) {
        FEManager::MarkMissingController(owner, first);
        answered = true;
    } else if (alone == 0 &&
               !::nfs::frontend::NameExists_516b50(
                   NFS_OBJ(publishedFrontendController),
                   reinterpret_cast<const char*>(NFS_AT(rdata_0089CBF0)))) {
        FEManager::ClearUnpluggedController(owner, static_cast<unsigned>(first));
    }

    if (second == -1) {
        return answered;
    }
    if (Queue(second)->ActiveDevice() == 0) {
        FEManager::MarkMissingController(owner, second);
        return true;
    }
    if (alone == 0 && !::nfs::frontend::NameExists_516b50(
                          NFS_OBJ(publishedFrontendController),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089CBF0)))) {
        FEManager::ClearUnpluggedController(owner, static_cast<unsigned>(second));
    }
    return answered;
}

}  // namespace nfs::frontend
namespace nfs::sweep48 {
bool NFS_THISCALL BindControllers_559280(void* self) {
    return static_cast<frontend::JoyInput*>(self)->BindControllers();
}
}
NFS_BIND_CODE(0x00559280, nfs::sweep48::BindControllers_559280);
NFS_DIAGNOSTIC_CODE(0x00559280, nfs::sweep48::BindControllers_559280);
