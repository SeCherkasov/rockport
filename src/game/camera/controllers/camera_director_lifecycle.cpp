#include "game/camera/controllers/camera_registry_storage.h"
#include "game/camera/original_data/action_resource_names.h"
#include "game/sim/interface_index_storage.h"
#include "game/camera/controllers/cameraai_director.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::array {
struct Reg_46fb00; template<class T> void* NFS_THISCALL Register(void*);
struct List_47bcd0; template<class T> void NFS_THISCALL Unregister(void*);
}
namespace nfs::camera {
void NFS_THISCALL CameraAI_Director_Update(void*, float);
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* Registration(CameraAI_Director* self) {
    return reinterpret_cast<unsigned char*>(self) + 8;
}
unsigned DirectorTable() { return NFS_AT(rdata_00895104, 0x0c); }
unsigned RegistryBase() { return Global<unsigned>(::nfs::camera::CameraDirectorRegistryDataAddress()); }
unsigned RegistryCount() { return Global<unsigned>(::nfs::camera::CameraDirectorRegistryCountAddress()); }
unsigned VehicleBase() { return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)); }
unsigned VehicleCount() { return Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)); }

struct Construction {
    CameraAI_Director* self;
    const volatile unsigned* owner;
    volatile int credit;
};
struct Destruction { CameraAI_Director* self; volatile int credit; };

void UnregisterDirector(CameraAI_Director* self) {
    array::Unregister<array::List_47bcd0>(self ? Registration(self) : nullptr);
}
void UnwindConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.credit < 0) return;
    state.credit = -1;
    // Constructor arm0 owns registration; the queue constructor owns its
    // own incomplete object if it throws before returning.
    array::Unregister<array::List_47bcd0>(Registration(state.self));
}
void BuildDirector(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const self = state.self;
    array::Register<array::Reg_46fb00>(Registration(self));
    const unsigned owner = *state.owner; // Native reads S4 after registration.
    state.credit = 0;
    self->vtable = DirectorTable();
    self->slot = __builtin_bit_cast(int, owner);
    const char* const name = reinterpret_cast<const char*>(::nfs::camera::action_resources::kDriveActionName.Address());
    const unsigned long long key = hash::Hash64String(name);
    self->shotLow = static_cast<unsigned>(key);
    self->shotHigh = static_cast<unsigned>(key >> 32);
    self->shotHash = HashString(name);
    self->shotText = name;
    self->action = nullptr;
    message::ActionQueue::Construct(&self->queue, 0, 0x98c7a2f5u,
        reinterpret_cast<const void*>(NFS_AT(rdata_00895104)), 0);
    self->started = 0;
    self->blendCountdownBits = 0;
    self->shotCountdownBits = 0;
    self->published = 0;
    self->carriedWord = 0;
    state.credit = -1;
}
void UnwindDestruction(void*);
void ReleaseDestructionCredit(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    const int credit = state.credit--;
    if (credit == 1) state.self->queue.Destroy();
    else if (credit == 0) UnregisterDirector(state.self);
}
void UnwindDestruction(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    while (state.credit >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, UnwindDestruction, &state);
}
void DestroyDirector(void* payload) {
    auto& state = *static_cast<Destruction*>(payload);
    auto* const self = state.self;
    self->vtable = DirectorTable();
    CameraDirectorAction* const action = self->action;
    state.credit = 1;
    if (action != nullptr) {
        const CameraDirectorActionTable* const callbacks = action->callbacks;
        callbacks->dispose(action, 1);
        self->action = nullptr;
    }
    state.credit = 0;
    self->queue.Destroy();
    // Native leaves registration arm0 active through the normal unregister.
    array::Unregister<array::List_47bcd0>(Registration(self));
    state.credit = -1;
}

bool HasPlayerVehicle(unsigned player) {
    unsigned cursor = VehicleBase();
    const unsigned count = VehicleCount();
    if (cursor == cursor + count * 4u) return false;
    for (;;) {
        void* const candidate = Global<void*>(cursor);
        const unsigned table = Global<unsigned>(reinterpret_cast<unsigned>(candidate));
        using Query = unsigned NFS_THISCALL(void*);
        if (Global<Query*>(table + 0x2c)(candidate) == player) return true;
        const unsigned base = VehicleBase();
        const unsigned freshCount = VehicleCount();
        cursor += 4;
        if (cursor == base + freshCount * 4u) return false;
    }
}
CameraAI_Director* FindPlayerDirector(unsigned player) {
    unsigned cursor = RegistryBase();
    const unsigned count = RegistryCount();
    const unsigned end = cursor + count * 4u;
    while (cursor != end) {
        auto* const director = Global<CameraAI_Director*>(cursor);
        if (static_cast<unsigned>(director->slot) == player) return director;
        cursor += 4;
    }
    return nullptr;
}
struct FactoryConstruction { CameraAI_Director* raw; unsigned player; };
void BuildPlayerDirector(void* payload) {
    auto& state = *static_cast<FactoryConstruction*>(payload);
    if (state.raw != nullptr) ConstructCameraDirector(state.raw, state.player);
}
void ReleaseFactory(void*) {
    // Native factory cleanup 4677C0 is C3: the raw allocation is not freed.
}
void ReconcilePlayer(unsigned player) {
    const bool vehiclePresent = HasPlayerVehicle(player);
    CameraAI_Director* const director = FindPlayerDirector(player);
    if (director != nullptr) {
        if (!vehiclePresent) {
            const unsigned table = director->vtable;
            using Dispose = void NFS_THISCALL(CameraAI_Director*, unsigned);
            Global<Dispose*>(table)(director, 1);
        }
    } else if (vehiclePresent) {
        auto* const raw = static_cast<CameraAI_Director*>(
            memory::FastMemAlloc(memory::kFastMem, 0x2c8, nullptr));
        FactoryConstruction state{raw, player};
        platform::RunWithRuntimeCleanup(BuildPlayerDirector, ReleaseFactory, &state);
    }
}
// Transport the native held step as a DWORD: a float expression may emit
// FLD/FSTP and quiet a signaling NaN before the accepted Update boundary.
__attribute__((naked, noipa)) void NFS_STDCALL UpdateWithRawStep(
    CameraAI_Director*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "movl 8(%%ebp),%%ecx\n\tpushl 12(%%ebp)\n\tcall %c[update]\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        : : [update] "i"(&CameraAI_Director_Update) : "memory");
}
} // namespace

__attribute__((noipa)) CameraAI_Director* CameraAI_Director::ConstructArguments(
    CameraAI_Director* self, const volatile unsigned& actualOwner) {
    Construction state{self, &actualOwner, -1};
    platform::RunWithRuntimeCleanup(BuildDirector, UnwindConstruction, &state);
    return self;
}
void CameraAI_Director::Destroy() {
    Destruction state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyDirector, UnwindDestruction, &state);
}
__attribute__((noipa)) CameraAI_Director* CameraAI_Director::DeleteArguments(
    CameraAI_Director* self, const volatile unsigned& actualFlags) {
    self->Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&actualFlags) & 1u) != 0 && self != nullptr)
        memory::FastMemFree(memory::kFastMem, self, 0x2c8, nullptr);
    return self;
}
__attribute__((noipa)) void CameraAI_Director::SynchronizeAndUpdate(
    const volatile unsigned& actualStep) {
    for (unsigned player = 1; player <= 2; ++player) ReconcilePlayer(player);
    unsigned cursor = RegistryBase();
    const unsigned count = RegistryCount();
    if (cursor == cursor + count * 4u) return;
    const unsigned heldStep = actualStep; // One late read, held across callbacks.
    for (;;) {
        auto* const director = Global<CameraAI_Director*>(cursor);
        UpdateWithRawStep(director, heldStep);
        const unsigned base = RegistryBase();
        const unsigned freshCount = RegistryCount();
        cursor += 4;
        if (cursor == base + freshCount * 4u) return;
    }
}

// Keep original S4 addressable across registration / destruction callbacks.
__attribute__((naked, noipa)) CameraAI_Director* NFS_THISCALL ConstructCameraDirector(
    CameraAI_Director*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[construct]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [construct] "i"(&CameraAI_Director::ConstructArguments) : "memory");
}
void NFS_THISCALL DestroyCameraDirector(CameraAI_Director* self) { self->Destroy(); }
__attribute__((naked, noipa)) CameraAI_Director* NFS_THISCALL DeleteCameraDirector(
    CameraAI_Director*, unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %c[destroy]\n\taddl $8,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        : : [destroy] "i"(&CameraAI_Director::DeleteArguments) : "memory");
}
__attribute__((naked, noipa)) void UpdateCameraDirectors(unsigned) {
    asm volatile("pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %c[update]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [update] "i"(&CameraAI_Director::SynchronizeAndUpdate) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00480d20, nfs::camera::ConstructCameraDirector);
NFS_DIAGNOSTIC_CODE(0x00480d20, nfs::camera::ConstructCameraDirector);
NFS_BIND_CODE(0x00480dd0, nfs::camera::DestroyCameraDirector);
NFS_DIAGNOSTIC_CODE(0x00480dd0, nfs::camera::DestroyCameraDirector);
NFS_BIND_CODE(0x00484060, nfs::camera::DeleteCameraDirector);
NFS_DIAGNOSTIC_CODE(0x00484060, nfs::camera::DeleteCameraDirector);
NFS_BIND_CODE(0x00480e40, nfs::camera::UpdateCameraDirectors);
NFS_DIAGNOSTIC_CODE(0x00480e40, nfs::camera::UpdateCameraDirectors);
