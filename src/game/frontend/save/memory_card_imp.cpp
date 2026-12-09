#include "game/frontend/save/memory_card_imp.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
struct MemoryCardImp::Construction {
    MemoryCardImp* owner;
    const volatile unsigned* mode;
    const volatile unsigned* extra;
    void* block = nullptr;
    volatile bool placementCredited = false;
};

void MemoryCardImp::ReleaseUnconstructed(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.placementCredited) {
        state.placementCredited = false;
        memory::runtime::Release(state.block);
    }
}

void MemoryCardImp::ConstructSaveInfo(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    state.block = memory::runtime::Allocate(sizeof(MemoryCardSaveInfo));
    state.placementCredited = true;
    MemoryCardSaveInfo* info = nullptr;
    if (state.block != nullptr) {
        info = static_cast<MemoryCardSaveInfo*>(state.block)->Initialize();
    }
    // Native 6CBE80 disarms state0 before publication and Clear, including null.
    state.placementCredited = false;
    auto* const owner = static_cast<volatile MemoryCardImp*>(state.owner);
    owner->saveInfo = info;
    info->Reset();

    auto* const modeInfo = static_cast<volatile MemoryCardSaveInfo*>(owner->saveInfo);
    const unsigned mode = *state.mode;
    modeInfo->modeWord = reinterpret_cast<const volatile unsigned*>(
        NFS_AT(data_008F3948))[mode];
    static_cast<volatile MemoryCardSaveInfo*>(owner->saveInfo)->title =
        reinterpret_cast<short*>(NFS_AT(bss_0091C2B8));
    auto* const headerInfo = static_cast<volatile MemoryCardSaveInfo*>(owner->saveInfo);
    const unsigned extra = *state.extra;
    headerInfo->field_4c = 8;
    static_cast<volatile MemoryCardSaveInfo*>(owner->saveInfo)->extraWord = extra;
}

MemoryCardSaveInfo* MemoryCardImp::CreateSaveInfo(unsigned mode,
                                                [[maybe_unused]] unsigned unused,
                                                unsigned extra) {
    return CreateSaveInfoBorrowed(mode, extra);
}

MemoryCardSaveInfo* MemoryCardImp::CreateSaveInfoBorrowed(
    const volatile unsigned& mode, const volatile unsigned& extra) {
    Construction state{this, &mode, &extra};
    // Native EH map8E1614 has one placement credit, action87E2F0 ->652B40.
    platform::RunWithRuntimeCleanup(ConstructSaveInfo, ReleaseUnconstructed, &state);
    return static_cast<volatile MemoryCardImp*>(this)->saveInfo;
}

void MemoryCardImp::ReleaseSaveInfo() {
    auto* const owner = static_cast<volatile MemoryCardImp*>(this);
    memory::runtime::Release(owner->saveInfo);
    owner->saveInfo = nullptr;
}

const char* MemoryCardImp::Prefix([[maybe_unused]] const MemoryCardImp* unused) {
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}
}  // namespace nfs::frontend
