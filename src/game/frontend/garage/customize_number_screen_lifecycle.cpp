#include "game/frontend/garage/selectable_part_record.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/customize_number_screen.h"

#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
namespace {
struct Lifetime {
    CustomizeNumberScreen* screen;
    void* record;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    switch (stage) {
    case 3: state.screen->details.Destroy(); break;
    case 2: reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.screen->rightParts)->Clear(); break;
    case 1: reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.screen->leftParts)->Clear(); break;
    case 0: state.screen->base.Destroy(); break;
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    // RuntimeCleanup invokes the continuation on normal return as well.
    if (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void Construct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    void* const record = state.record;
    self->base.Initialize(record);
    fields->base.table = NFS_AT(rdata_008B7EF8, 0x20);
    state.stage = 0;
    fields->leftParts.next = &self->leftParts;
    fields->leftParts.previous = &self->leftParts;
    fields->rightParts.next = &self->rightParts;
    fields->rightParts.previous = &self->rightParts;
    fields->selectedLeft = nullptr;
    fields->selectedRight = nullptr;
    fields->leftDigit = -1;
    fields->rightDigit = -1;
    fields->leftActive = 1;
    void* const package = *static_cast<void* const volatile*>(record);
    state.stage = 2;
    self->details.Initialize(package);
    fields->category = *reinterpret_cast<const volatile unsigned*>(
        static_cast<unsigned char*>(record) + 8) & 0xffffu;
    const short subcategory = *reinterpret_cast<const volatile short*>(
        static_cast<unsigned char*>(record) + 0xa);
    state.stage = 3;
    fields->subcategory = subcategory;
    self->BuildNumberLists();
    state.stage = -1;
}
void Destruct(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const self = state.screen;
    auto* const fields = static_cast<volatile CustomizeNumberScreen*>(self);
    fields->base.table = NFS_AT(rdata_008B7EF8, 0x20);
    state.stage = 1;
    fields->details.table = NFS_AT(rdata_008B7240, 8);
    fields->details.meter.table = NFS_AT(rdata_008B7240, 4);
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&self->rightParts)->Clear();
    state.stage = 0;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&self->leftParts)->Clear();
    state.stage = -1;
    self->base.Destroy();
}
struct Allocation {
    void* const& record;
    CustomizeNumberScreen* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void AllocateAndConstruct(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<CustomizeNumberScreen*>(::nfs::memory::runtime::Allocate(0xb4));
    state.armed = true;
    if (state.block != nullptr) {
        void* const record = static_cast<void* const volatile&>(state.record);
        state.block->Initialize(record);
    }
    state.armed = false;
}
}  // namespace
CustomizeNumberScreen* CustomizeNumberScreen::Initialize(void* record) {
    Lifetime state{this, record};
    platform::RunWithRuntimeCleanup(Construct, ReleaseRemaining, &state);
    return this;
}
void CustomizeNumberScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup(Destruct, ReleaseRemaining, &state);
}
CustomizeNumberScreen* CustomizeNumberScreen::Create(void* record) { return CreateArgument(record); }
CustomizeNumberScreen* CustomizeNumberScreen::CreateArgument(void* const& record) {
    Allocation state{record};
    platform::RunWithRuntimeCleanup(AllocateAndConstruct, ReleaseAllocation, &state);
    return state.block;
}
}  // namespace nfs::frontend
