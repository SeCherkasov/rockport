#include "core/original_data/shared/shared_float_operands.h"
#include "game/message/events/event_record_storage.h"
#include "game/car/powertrain/enginedragster.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/powertrain/engine_shift_interfaces.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include <bit>
#include <cstdint>

namespace nfs::car {
namespace {
struct ShiftEventPlacement {
    EngineDragster* engine;
    volatile unsigned& incoming;
    void* allocation;
    bool perfect;
    bool credited;

    static void Construct(void* payload) {
        auto& state = *static_cast<ShiftEventPlacement*>(payload);
        // Native captures the raw strength before reloading the driver and
        // owner after allocation; it never sends the payload through x87.
        const unsigned valueBits = state.engine->shiftStrength.bits;
        EngineShiftDriver* const driver = state.engine->shiftDriver;
        const unsigned owner = driver->ownerKey;
        if (state.perfect) {
            ::nfs::message::EventRecordStorage::InitializeTwo(
                state.allocation,
                NFS_AT_INT(rdata_008A7128, __builtin_offsetof(::nfs::copy::Rdata_008A7128, field_10)),
                reinterpret_cast<void*>(owner),
                reinterpret_cast<void*>(valueBits));
        } else {
            ::nfs::message::EventRecordStorage::InitializeTwo(
                state.allocation,
                NFS_AT_INT(rdata_008A6E1C, __builtin_offsetof(::nfs::copy::Rdata_008A6E1C, field_0C)),
                reinterpret_cast<void*>(owner),
                reinterpret_cast<void*>(valueBits));
        }
        state.credited = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<ShiftEventPlacement*>(payload);
        if (state.credited) {
            state.credited = false;
            // Both native funclets reload original S+4, not a saved copy.
            const unsigned actual = state.incoming;
            message::EventArena::Account(reinterpret_cast<void*>(actual));
        }
    }
};
__attribute__((noinline, noipa))
int BorrowShift(EngineDragster* self, volatile unsigned* incoming) {
    return self->ShiftGear(*incoming);
}
}

void EngineDragster::PostShiftEvent(bool perfect, volatile unsigned& incoming) {
    // Native map 8DFBFC has two exclusive 16-byte placement credits; both
    // release through 627420. The accepted arena owns size accounting.
    void* const allocation = message::EventArena::Allocate(0x10u);
    // Native 6A0CD8/6A0D26 reuse the real gear argument as allocation scratch.
    incoming = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(allocation));
    if (allocation != nullptr) {
        ShiftEventPlacement placement{this, incoming, allocation, perfect, true};
        platform::RunWithRuntimeCleanup(&ShiftEventPlacement::Construct,
                                       &ShiftEventPlacement::Release, &placement);
    }
}

void EngineDragster::GrantPerfectShift() {
    const long double strength = shiftStrength.value;
    const float fraction = *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedFloatThreeQuarters));
    long double scaled = strength * static_cast<long double>(fraction);
    // Native 6A0CBA completes the wide product before publishing duration.
    asm volatile("" : "+t"(scaled) : : "memory");
    // The explicit F32 strength store remains after duration.
    bonusDuration = 3.0f;
    bonusStrength = static_cast<float>(scaled);
}

int EngineDragster::ShiftGear(volatile unsigned& incoming) {
    // 6A0C06 holds original S+4 in EBX before either callback.
    const unsigned gearBits = incoming;
    const int gear = std::bit_cast<int>(gearBits);
    if (gear == 0) {
        return 0;
    }
    EngineShiftControl* const control = shiftControl;
    using Select = int NFS_THISCALL(void*, int);
    if (control->LimitedGears() != 0) {
        if (gear <= 0 || gear > 2) {
            return 0;
        }
        return Named<Select>(&EngineRacer::SelectGearEntry)(this, gear);
    }
    EngineShiftDriver* const driver = shiftDriver;
    if (driver->CanGrade() == 0) {
        return Named<Select>(&EngineRacer::SelectGearEntry)(this, gear);
    }
    EngineGearbox* const transmission = &gearbox;
    const int previous = transmission->Current();
    const int grade = transmission->ShiftGrade();
    bonusDuration = 0.0f;
    bonusStrength = 0.0f;
    const int shifted = Named<Select>(&EngineRacer::SelectGearEntry)(this, gear);
    if (shifted == 0 || gear <= previous || previous <= 1) {
        return shifted;
    }
    if (grade == 4) {
        GrantPerfectShift();
        PostShiftEvent(true, incoming);
        return 3;
    }
    if (grade == 5) {
        PostShiftEvent(false, incoming);
        return 4;
    }
    return grade == 3 ? 2 : shifted;
}

// Hold the initial gear, but retain its original word for placement/EH.
__attribute__((naked, noipa))
int NFS_THISCALL EngineDragster::ShiftGearEntry(void*, int) {
    asm volatile("lea 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $4" : : "i"(&BorrowShift) : "memory");
}
}

NFS_BIND_CODE(0x006a0bf0, nfs::car::EngineDragster::ShiftGearEntry);
NFS_DIAGNOSTIC_CODE(0x006a0bf0, nfs::car::EngineDragster::ShiftGearEntry);
