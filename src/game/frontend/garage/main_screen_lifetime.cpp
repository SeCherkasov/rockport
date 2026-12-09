#include "game/render/models/scene_model.h"
#include "game/array/element_lifetime.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/legacy/memory.h"
#include "game/message/queues/actionqueue.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
template<class T> volatile T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
}
struct GarageMainScreen::Destruction {
    GarageMainScreen* owner;
    volatile bool baseOwned = false;
    unsigned reply = 0;
};
void GarageMainScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    if (state.baseOwned) {
        state.baseOwned = false;
        state.reply = reinterpret_cast<BaseScreen*>(state.owner)->Destroy();
    }
}
void GarageMainScreen::ReleaseOwned(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const screen = state.owner;
    auto* const fields = static_cast<volatile GarageMainScreen*>(screen);
    fields->vtable = NFS_AT(rdata_008B74E4, 0x10);
    void* const controller = fields->poseController;
    // 7A932C arms only the base credit, after the first held resource load.
    state.baseOwned = true;
    if (controller != nullptr) {
        using DeleteController = void NFS_THISCALL(void*, unsigned);
        void* const table = At<void*>(controller, 0);
        At<DeleteController*>(table, 4)(controller, 1u);
    }
    void* const chain = fields->ownedChain;
    if (chain != nullptr) {
        ::nfs::frontend::FrontEndRenderingCar::Destroy(
            static_cast<::nfs::frontend::FrontEndRenderingCar*>(chain));
        memory::runtime::Release(chain);
    }
    unsigned char* const records = fields->passRecords.elements;
    if (records != nullptr) {
        // Keep the allocation header before invoking callbacks that may alias
        // the owner's element pointer. The accepted iterator owns its unwind.
        void* const allocation = reinterpret_cast<void*>(reinterpret_cast<unsigned>(records) - 4u);
        const int count = At<int>(records, static_cast<unsigned>(-4));
        ::nfs::array::DestroyElements(records, 0x18u, count, &::nfs::render::SceneModel::ReleaseStorage);
        memory::runtime::Release(allocation);
    }
    fields->passRecords.elements = nullptr;
    fields->passRecords.unk_00 = 0;
    fields->passRecords.unk_04 = 0;
    fields->passRecords.unk_08 = 0;
    void* const manager = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    (void)At<void*>(manager, 0x58);
    message::ActionQueue* const queue = fields->inputQueue;
    if (queue != nullptr) {
        queue->Destroy();
        memory::PoolFree(queue, 0x28cu, nullptr);
        fields->inputQueue = nullptr;
    }
    // Native disarms before the normal base call; a throwing base is not retried.
    ReleaseBase(&state);
}
unsigned GarageMainScreen::Destroy() {
    Destruction state{this};
    platform::RunWithRuntimeCleanup(ReleaseOwned, ReleaseBase, &state);
    return state.reply;
}
GarageMainScreen* GarageMainScreen::Delete(volatile unsigned char& flags) {
    Destroy();
    if ((flags & 1u) != 0) memory::runtime::Release(this);
    return this;
}
}  // namespace nfs::frontend
