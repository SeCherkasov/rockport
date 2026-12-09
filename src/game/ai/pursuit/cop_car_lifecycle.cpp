#include "game/ai/pursuit/aivehiclecopcar.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/ai/pursuit/pursuit_vehicle_construction.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {
namespace { using Word = unsigned __attribute__((may_alias)); }

void AIVehicleCopCar::InstallCopCarTables() {
    // Only interface-vptr publication uses raw words; owned gameplay state
    // remains in the pursuit/base and cop-car layouts.
    auto* const words = reinterpret_cast<volatile Word*>(this);
    words[0x000 / 4] = dispatch::PursuitAndRaceVehicles::At<0x324u>();
    words[0x008 / 4] = dispatch::PursuitAndRaceVehicles::At<0x31cu>();
    words[0x04c / 4] = dispatch::PursuitAndRaceVehicles::At<0x244u>();
    words[0x054 / 4] = dispatch::PursuitAndRaceVehicles::At<0x23cu>();
    words[0x758 / 4] = dispatch::PursuitAndRaceVehicles::At<0x1acu>();
}

void AIVehicleCopCar::InitializeCopCarState() {
    initialSteeringWord = 0xbe99999au;
    hasPursuitPosition = 0;
}

AIVehicleCopCar* NFS_THISCALL AIVehicleCopCar::Construct(AIVehicleCopCar* self,
                                                       void* owner) {
    // Native captures owner before entering the already-owned pursuit base.
    PursuitVehicleConstruction::Pursuit(&self->base, owner);
    self->InstallCopCarTables();
    self->InitializeCopCarState();
    return self;
}

void AIVehicleCopCar::Destroy() {
    InstallCopCarTables();
    AIVehiclePursuit::Destroy(&base);
}

void* AIVehicleCopCar::Delete(const volatile unsigned& flags) {
    using Byte = unsigned char __attribute__((may_alias));
    const volatile Byte* const actualFlags = reinterpret_cast<const volatile Byte*>(&flags);
    Destroy();
    // Native435298 reads the original low flags byte after all callbacks.
    const unsigned char freeStorage = *actualFlags;
    if ((freeStorage & 1) != 0 && this != nullptr) {
        memory::FastMemFree(memory::kFastMem, this, sizeof(AIVehicleCopCar), nullptr);
    }
    return this;
}

struct AIVehicleCopCar::Creation {
    const volatile unsigned* ownerWord;
    void* storage = nullptr;
    AIVehicleCopCar* result = nullptr;
    volatile bool allocationCredit = false;
};

void AIVehicleCopCar::BuildAllocatedCopCar(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    creation.storage = memory::FastMemAlloc(memory::kFastMem, sizeof(AIVehicleCopCar), nullptr);
    creation.allocationCredit = true;
    if (creation.storage != nullptr) {
        // Native43D2F6 captures the actual owner cell only after allocation.
        void* const owner = reinterpret_cast<void*>(*creation.ownerWord);
        creation.result = Construct(static_cast<AIVehicleCopCar*>(creation.storage), owner);
    }
    creation.allocationCredit = false;
}

void AIVehicleCopCar::ReleaseFailedCopCar(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.allocationCredit) {
        creation.allocationCredit = false;
        // Sized nullable global-pool release; this cleanup is distinct
        // from the scalar destructor's direct FastMemFree boundary.
        memory::FastMem::ReleaseBlock(creation.storage, sizeof(AIVehicleCopCar));
    }
}

struct CopCarLifecycleEntry {
    __attribute__((noipa)) static AIVehicleCopCar* Create(const volatile unsigned* ownerWord) {
        AIVehicleCopCar::Creation creation{ownerWord};
        platform::RunWithRuntimeCleanup(AIVehicleCopCar::BuildAllocatedCopCar,
                                       AIVehicleCopCar::ReleaseFailedCopCar, &creation);
        return creation.result;
    }
};

AIVehicleCopCar* AIVehicleCopCar::Create(void* owner) {
    volatile unsigned ownerWord = reinterpret_cast<unsigned>(owner);
    return CopCarLifecycleEntry::Create(&ownerWord);
}

// A named cdecl boundary gives the native borrowed front its sole late cell.
__attribute__((noipa)) AIVehicleCopCar* CreateCopCarArgument(const volatile unsigned* ownerWord) {
    return CopCarLifecycleEntry::Create(ownerWord);
}
__attribute__((noipa)) void* DeleteCopCarArgument(AIVehicleCopCar* self,
                                                const volatile unsigned* flags) {
    return self->Delete(*flags);
}
} // namespace nfs::ai
