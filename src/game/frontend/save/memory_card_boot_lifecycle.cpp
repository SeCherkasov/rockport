#include "game/frontend/save/memory_card_boot_detail.h"

namespace nfs::frontend {
using namespace memory_card_boot_detail;

void MemoryCardBootScreen::InitializePaneState() {
    phase = 1;
    dialogVisible = 0;
    unk_6c = 0;
    unk_70 = 0;
    initializationPublished = 0;
    unk_75 = 0;
    unk_76 = 0;
    unk_78 = 0;
    pendingGroups.next = &pendingGroups;
    pendingGroups.previous = &pendingGroups;
    unk_84 = 0;
    base.table = Table();
}
MemoryCardBootScreen* MemoryCardBootScreen::Initialize(void* setup) {
    reinterpret_cast<MemoryCardKeyboardScreen*>(this)->Initialize(setup);
    InitializePaneState();
    return this;
}
void MemoryCardBootScreen::Destroy() {
    base.table = Table();
    Destroy_54f7d0(this);
}
MemoryCardBootScreen* MemoryCardBootScreen::Delete(const volatile unsigned char* flags) {
    Destroy();
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}

struct MemoryCardBootScreen::Allocation {
    const volatile unsigned& setup;
    MemoryCardBootScreen* block = nullptr;
    void* const* table = nullptr;
    volatile bool credited = false;
};
void MemoryCardBootScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<MemoryCardBootScreen*>(memory::runtime::Allocate(0x88));
    state.credited = true;
    if (state.block != nullptr) {
        state.block->Initialize(Pointer(state.setup));
    }
    // 559C95: the table read still belongs to the placement-credit scope,
    // including the original null allocation path.
    state.table = At<void* const*>(state.block);
    state.credited = false;
}
void MemoryCardBootScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.credited) {
        state.credited = false;
        memory::runtime::Release(state.block);
    }
}
MemoryCardBootScreen* MemoryCardBootScreen::Create(const volatile unsigned& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    using Present = void NFS_THISCALL(MemoryCardBootScreen*);
    // Native state -1 precedes this virtual slot read/call (559C99..A1).
    reinterpret_cast<Present*>(state.table[3])(state.block);
    return state.block;
}
}  // namespace nfs::frontend
