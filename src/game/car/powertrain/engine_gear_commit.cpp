#include "game/car/powertrain/engineracer.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include <bit>
#include <cstdint>

namespace nfs::car {
namespace {
using ConstructPlayerShift = void* NFS_THISCALL(void*, unsigned, unsigned,
                                               unsigned, unsigned, int);
struct PlayerShiftPlacement {
    EngineGearArguments& incoming;
    EngineShiftDriver* driver;
    void* allocation;
    unsigned ratio;
    unsigned previous;
    int gear;
    bool credited;

    static void Construct(void* payload) {
        auto& state = *static_cast<PlayerShiftPlacement*>(payload);
        // Allocation can replace original S+8; native reads it only now.
        const unsigned how = state.incoming.second;
        const unsigned owner = state.driver->ownerKey;
        CodeAt<ConstructPlayerShift>(0x00623bc0u)(
            state.allocation, owner, state.ratio, how, state.previous, state.gear);
        state.credited = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<PlayerShiftPlacement*>(payload);
        if (state.credited) {
            state.credited = false;
            // Native 87C6B2 reloads original S+4, including writes made by
            // the event constructor before unwinding this placement.
            const unsigned actual = state.incoming.first;
            message::EventArena::Account(reinterpret_cast<void*>(actual));
        }
    }
};
__attribute__((noinline, noipa))
bool BorrowGearCommit(EngineRacer* self, EngineGearArguments* incoming) {
    return self->CommitGear(*incoming);
}
}

bool EngineRacer::CommitGear(EngineGearArguments& incoming) {
    const int count = gearbox.Count();
    const int gear = std::bit_cast<int>(incoming.first);
    if (gear > count || gear < 0) {
        return false;
    }
    EngineGearChangeTable* const heldTable = gearChangeTable;
    const unsigned previous = static_cast<unsigned>(selectedGear);
    const unsigned ratio = heldTable->ratioForGear(this, gear);
    if (ratio == 0u) {
        return false;
    }
    pendingRatio = ratio;
    shiftState = 0u;
    EngineShiftDriver* const driver = shiftDriver;
    if (driver->CanGrade() != 0) {
        void* const allocation = message::EventArena::Allocate(0x1cu);
        // Original S+4 stops being the requested gear at native 6A0B0C.
        incoming.first = static_cast<unsigned>(
            reinterpret_cast<std::uintptr_t>(allocation));
        if (allocation != nullptr) {
            PlayerShiftPlacement placement{incoming, driver, allocation,
                                           ratio, previous, gear, true};
            platform::RunWithRuntimeCleanup(&PlayerShiftPlacement::Construct,
                                           &PlayerShiftPlacement::Release,
                                           &placement);
        }
    }
    return true;
}

// Count may change S+4; allocation replaces it and can also change S+8.
// Keep the original two words through construction and native cleanup.
__attribute__((naked, noipa))
unsigned char NFS_THISCALL EngineRacer::CommitGearEntry(void*, int, unsigned) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $8" : : "i"(&BorrowGearCommit) : "memory");
}
}

NFS_BIND_CODE(0x006a0aa0, nfs::car::EngineRacer::CommitGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a0aa0, nfs::car::EngineRacer::CommitGearEntry);
