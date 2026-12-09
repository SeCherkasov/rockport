#include "game/frontend/career/pursuit_record_details.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
struct PursuitRecordDetailsScreen::Construction {
    PursuitRecordDetailsScreen* screen;
    void* setup;
    bool armed = false;
};
void PursuitRecordDetailsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    void* heldSetup = state.setup;
    // Native EDI holds the pointer, but reads its selected record after base.
    asm volatile("" : "+r"(heldSetup) : : "memory");
    screen->base.Initialize(heldSetup);
    auto* const fields = static_cast<volatile PursuitRecordDetailsScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089E650, 0x28);
    const unsigned selected = *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(heldSetup) + 8);
    state.armed = true;
    fields->recordIndex = selected;
    screen->PublishDetails();
    state.armed = false;
}
void PursuitRecordDetailsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.armed) {
        state.armed = false;
        state.screen->base.Destroy();
    }
}
PursuitRecordDetailsScreen* PursuitRecordDetailsScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void PursuitRecordDetailsScreen::Destroy() {
    static_cast<volatile PursuitRecordDetailsScreen*>(this)->base.table =
        NFS_AT(rdata_0089E650, 0x28);
    base.Destroy();
}
PursuitRecordDetailsScreen* PursuitRecordDetailsScreen::Delete(
    const volatile unsigned& flags) {
    Destroy();
    const auto& lowFlags = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((lowFlags & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct PursuitRecordDetailsScreen::Allocation {
    void* const volatile* setup;
    PursuitRecordDetailsScreen* block = nullptr;
    PursuitRecordDetailsScreen* result = nullptr;
    bool armed = false;
};
void PursuitRecordDetailsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<PursuitRecordDetailsScreen*>(
        memory::runtime::Allocate(sizeof(PursuitRecordDetailsScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void PursuitRecordDetailsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Native unwind funclet 871980 uses this existing placement descriptor.
        ::nfs::memory::runtime::Release(state.block);
    }
}
PursuitRecordDetailsScreen* PursuitRecordDetailsScreen::Create(
    void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
