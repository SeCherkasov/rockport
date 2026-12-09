#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/vehicles/aivehiclepid.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
using RawWord = unsigned __attribute__((may_alias));
unsigned LoadWord(unsigned address) {
    return *reinterpret_cast<const volatile RawWord*>(address);
}
void StoreWord(unsigned& destination, unsigned value) {
    static_cast<volatile unsigned&>(destination) = value;
}
void Credit(volatile int& credit, int value) {
    credit = value;
    asm volatile("" : : : "memory");
}

// Only the two tested owner queries are described, not the complete table.
struct OwnerModeTable {
    unsigned char unk_00[0x30];
    unsigned NFS_THISCALL (*sub_30)(void*);
    unsigned char unk_34[0x24];
    unsigned NFS_THISCALL (*sub_58)(void*);
};
static_assert(offsetof(OwnerModeTable, sub_30) == 0x30);
static_assert(offsetof(OwnerModeTable, sub_58) == 0x58);
const OwnerModeTable& OwnerTable(void* owner) {
    return **reinterpret_cast<const OwnerModeTable* const volatile*>(owner);
}
struct ResetTable {
    unsigned char unk_00[0x50];
    void NFS_THISCALL (*volatile reset)(void*, unsigned);
};
static_assert(offsetof(ResetTable, reset) == 0x50);
}

struct AIVehiclePid::Construction {
    AIVehiclePid* vehicle;
    volatile unsigned* arguments;
    volatile int credit;
    unsigned pendingSize;
};

AIVehiclePid* PidVehicleConstructionEntry::Build(AIVehiclePid* self, volatile unsigned* arguments) {
    return self->Initialize(arguments);
}

AIVehiclePid* AIVehiclePid::Initialize(volatile unsigned* arguments) {
    Construction operation{this, arguments, -1, 0};
    platform::RunWithRuntimeCleanup(BuildControllers, UnwindConstruction, &operation);
    return this;
}

void AIVehiclePid::BuildControllers(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    auto& self = *operation.vehicle;
    volatile unsigned* const arguments = operation.arguments;
    // 43ADB6..43ADD5 capture these four original words before calling the base.
    const unsigned mode = arguments[3];
    const unsigned interval = arguments[1];
    const unsigned phase = arguments[2];
    void* const owner = reinterpret_cast<void*>(arguments[0]);
    Construct_43a9a0(&self.base, owner, interval, phase, mode);
    Credit(operation.credit, 0);
    self.InstallPidTables();
    self.CreateErrorHistories(operation);
    self.CreateAdaptiveControllers(operation);
    self.ConfigureLongitudinalController();
    self.ConfigureSteeringController();
    // The owner is held across both queries, but its table is read afresh.
    void* const heldOwner = *static_cast<void* volatile*>(&self.base.field_48);
    Credit(operation.credit, 0);
    self.SelectInitialSteeringState(heldOwner, arguments);
    Credit(operation.credit, -1);
}

void AIVehiclePid::InstallPidTables() {
    static_cast<volatile unsigned&>(base.field_0) = NFS_AT(rdata_00891990, 0x228);
    static_cast<volatile unsigned&>(base.field_8) = NFS_AT(rdata_00891990, 0x220);
    *reinterpret_cast<volatile RawWord*>(base.pad_4c) = NFS_AT(rdata_00891990, 0x148);
    static_cast<volatile unsigned&>(base.field_54) = NFS_AT(rdata_00891990, 0x140);
    pedalDemandWord = 0;
    previousTargetWord = 0;
}

void* AIVehiclePid::AllocateController(Construction& operation, unsigned size, int credit) {
    void* const allocation = memory::PoolAlloc(size, nullptr);
    // Native incoming E+16 is both the pending-allocation cell and late tuning.
    operation.arguments[3] = reinterpret_cast<unsigned>(allocation);
    operation.pendingSize = size;
    Credit(operation.credit, credit);
    return allocation;
}

void AIVehiclePid::CreateErrorHistories(Construction& operation) {
    auto* allocation = static_cast<PidError*>(AllocateController(operation, 0x84, 1));
    unsigned derivativeCapacity = 5;
    unsigned scale = 0x41f00000;
    PidError* result = allocation == nullptr ? nullptr : allocation->Initialize(5, derivativeCapacity, scale);
    Credit(operation.credit, 0);
    headingError = result;

    allocation = static_cast<PidError*>(AllocateController(operation, 0x84, 2));
    derivativeCapacity = 5;
    scale = 0x41f00000;
    result = allocation == nullptr ? nullptr : allocation->Initialize(5, derivativeCapacity, scale);
    Credit(operation.credit, 0);
    courseError = result;

    allocation = static_cast<PidError*>(AllocateController(operation, 0x84, 3));
    result = nullptr;
    if (allocation != nullptr) {
        unsigned derivativeCapacity = LoadWord(NFS_AT(data_008EB290));
        const unsigned currentCapacity = LoadWord(NFS_AT(data_008EB28C));
        scale = 0x41f00000;
        result = allocation->Initialize(currentCapacity, derivativeCapacity, scale);
    }
    Credit(operation.credit, 0);
    pedalError = result;
}

void AIVehiclePid::CreateAdaptiveControllers(Construction& operation) {
    auto* steering = static_cast<SteeringPidController*>(AllocateController(operation, 0xb8, 4));
    if (steering != nullptr) {
        steering->controller.Initialize(nullptr, 0x3dcccccd);
        StoreWord(steering->controller.vtable, NFS_AT(rdata_00890DE8, 0x0c));
        StoreWord(steering->mixedSteeringWords[0], 0);
        StoreWord(steering->mixedSteeringWords[1], 0);
        StoreWord(steering->mixedSteeringWords[2], 0);
    }
    Credit(operation.credit, 0);
    steeringController = steering;

    auto* longitudinal = static_cast<SimpleAdaptivePidController*>(AllocateController(operation, 0x130, 5));
    SimpleAdaptivePidController* result = nullptr;
    if (longitudinal != nullptr) {
        const unsigned derivativeCapacity = LoadWord(NFS_AT(data_008EB290));
        unsigned capacity = LoadWord(NFS_AT(data_008EB28C));
        result = longitudinal->Initialize(nullptr, 0x3dcccccd, capacity, derivativeCapacity);
    }
    longitudinalController = result;
    // Native deliberately dereferences this result even on the null arm.
    StoreWord(result->controller.unk_20, 0x3dcccccd);
}

void AIVehiclePid::ConfigureLongitudinalController() {
    StoreWord(longitudinalController->controller.unk_48[0], 0x36a7c5ac);
    StoreWord(longitudinalController->controller.unk_48[1], 0x36a7c5ac);
    StoreWord(longitudinalController->controller.unk_48[2], 0x36a7c5ac);
    StoreWord(longitudinalController->controller.unk_3c[0], 0x3c23d70a);
    StoreWord(longitudinalController->controller.unk_3c[1], 0x3c23d70a);
    StoreWord(longitudinalController->controller.unk_3c[2], 0x3c23d70a);
    auto* held = longitudinalController;
    StoreWord(held->controller.termState[0].unk_00, 0xbecccccd);
    StoreWord(held->controller.termState[0].unk_04, 0);
    held = longitudinalController;
    StoreWord(held->controller.termState[1].unk_00, 0xbf19999a);
    StoreWord(held->controller.termState[1].unk_04, 0);
    held = longitudinalController;
    StoreWord(held->controller.termState[2].unk_00, 0xbc23d70a);
    StoreWord(held->controller.termState[2].unk_04, 0);
}
void AIVehiclePid::ConfigureSteeringController() {
    StoreWord(steeringController->controller.unk_20, 0x3dcccccd);
    StoreWord(steeringController->controller.unk_48[0], 0x3727c5ac);
    StoreWord(steeringController->controller.unk_48[1], 0x3727c5ac);
    StoreWord(steeringController->controller.unk_48[2], 0x3727c5ac);
    StoreWord(steeringController->controller.unk_3c[0], 0x3c23d70a);
    StoreWord(steeringController->controller.unk_3c[1], 0x3c23d70a);
    StoreWord(steeringController->controller.unk_3c[2], 0x3c23d70a);
}

void AIVehiclePid::SelectInitialSteeringState(void* owner, volatile unsigned* arguments) {
    unsigned secondMinimum;
    unsigned secondMaximum;
    unsigned thirdMinimum;
    unsigned thirdMaximum;
    if (owner != nullptr && OwnerTable(owner).sub_30(owner) == 1 && OwnerTable(owner).sub_58(owner) == 0) {
        thirdMinimum = LoadWord(NFS_AT(sharedFloat0p02));
        arguments[3] = 0x3f19999a;
        thirdMaximum = LoadWord(NFS_AT(rdata_0089062C));
        arguments[2] = 0x3f99999a;
        secondMinimum = LoadWord(NFS_AT(earlySharedFloat0p05));
        secondMaximum = LoadWord(NFS_AT(earlySharedFloatHalf));
    } else {
        thirdMinimum = LoadWord(NFS_AT(earlySharedFloat0p1));
        arguments[3] = 0x3ecccccd;
        thirdMaximum = LoadWord(NFS_AT(sharedFloat0p4));
        arguments[2] = 0x3f800000;
        secondMinimum = LoadWord(NFS_AT(earlySharedFloat0p01));
        secondMaximum = LoadWord(NFS_AT(earlySharedFloat0p1));
    }
    auto* held = steeringController;
    const unsigned firstMinimum = arguments[3];
    const unsigned firstMaximum = arguments[2];
    StoreWord(held->controller.termState[0].unk_00, firstMinimum);
    StoreWord(held->controller.termState[0].unk_04, firstMaximum);
    held = steeringController;
    StoreWord(held->controller.termState[1].unk_00, secondMinimum);
    StoreWord(held->controller.termState[1].unk_04, secondMaximum);
    held = steeringController;
    StoreWord(held->controller.termState[2].unk_00, thirdMinimum);
    StoreWord(held->controller.termState[2].unk_04, thirdMaximum);
}

void AIVehiclePid::ReleasePendingController(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    // An unwind reads the original E+16, not a private allocation snapshot.
    memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(operation.arguments[3]), operation.pendingSize);
}
void AIVehiclePid::UnwindConstruction(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    if (operation.credit > 0) {
        Credit(operation.credit, 0);
        platform::RunWithRuntimeCleanup(ReleasePendingController, UnwindConstruction, &operation);
    }
    if (operation.credit == 0) {
        Credit(operation.credit, -1);
        operation.vehicle->base.Destroy();
    }
}

void NFS_THISCALL AIVehiclePid::Reset() {
    void* const receiver = base.pad_4c;
    const ResetTable* const table = *reinterpret_cast<const ResetTable* const volatile*>(receiver);
    pedalDemandWord = 0;
    table->reset(receiver, 1);
}
void NFS_THISCALL ResetPidVehicle_4097a0(AIVehiclePid* self) { self->Reset(); }
}  // namespace nfs::ai
