#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/car/render/car_render_conn.h"
#include "game/car/legacy/tirestate.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void NFS_THISCALL ClearDestroying_754510(void*); }

namespace nfs::car {
namespace {
using LifetimeWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) LifetimeCollections {
    unsigned char unk_00[0xf0];
    attrib::CollectionHandle baseAttributes;
    attrib::CollectionHandle renderAttributes;
    attrib::CollectionHandle wheelAttributes;
};
static_assert(offsetof(LifetimeCollections, baseAttributes) == 0xf0);
static_assert(offsetof(LifetimeCollections, renderAttributes) == 0x104);
static_assert(offsetof(LifetimeCollections, wheelAttributes) == 0x118);
LifetimeCollections& Collections(CarRenderConn* owner) {
    return *reinterpret_cast<LifetimeCollections*>(owner);
}
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
}

struct CarRenderDestruction {
    CarRenderConn* owner;
    volatile int credit;
};

void CarRenderConn::DestroyWheelServices() {
    for (unsigned wheel = 0; wheel != 4; ++wheel) {
        // Each slot is fresh, but its value survives the destructor callback.
        void* const service = Held(wheelServices[wheel]);
        if (service) {
            TireState::Destroy(service);
            memory::FastMem::Global().Free(service, 0xf0, nullptr);
        }
    }
}

void CarRenderConn::DestroyBody(void* payload) {
    auto& destruction = *static_cast<CarRenderDestruction*>(payload);
    auto* const owner = Held(destruction.owner);
    auto* words = reinterpret_cast<volatile LifetimeWord*>(owner);
    words[0] = NFS_AT(carRenderPrimaryDispatch);
    words[0x70 / 4] = NFS_AT(carRenderSecondaryDispatch);
    destruction.credit = 5;
    // The accepted 754550 entry shares ClearDestroying_754510's body.
    stl::ClearDestroying_754510(&owner->primaryAttachments);
    stl::ClearDestroying_754510(&owner->secondaryAttachments);
    owner->DestroyWheelServices();
}

void CarRenderConn::ReleaseDestructionStage(void* payload) {
    auto& destruction = *static_cast<CarRenderDestruction*>(payload);
    auto* const owner = destruction.owner;
    const int credit = destruction.credit;
    // Native map8E4FF4 removes a credit before invoking its cleanup.
    destruction.credit = credit - 1;
    switch (credit) {
    case 5: stl::ClearDestroying_754510(&owner->secondaryAttachments); break;
    case 4: stl::ClearDestroying_754510(&owner->primaryAttachments); break;
    case 3: Collections(owner).wheelAttributes.Release(); break;
    case 2: Collections(owner).renderAttributes.Release(); break;
    case 1: Collections(owner).baseAttributes.Release(); break;
    case 0: reinterpret_cast<world::VehicleRenderConn*>(owner)->Destroy(); break;
    }
}

void CarRenderConn::FinishDestruction(void* payload) {
    auto& destruction = *static_cast<CarRenderDestruction*>(payload);
    if (destruction.credit < 0) return;
    // Normal cleanup finishes the members too. Nested scopes preserve the
    // remaining native chain if one member's cleanup itself throws.
    platform::RunWithRuntimeCleanup(
        ReleaseDestructionStage, FinishDestruction, payload);
}

void CarRenderConn::Destroy() {
    render::xbox360_particles::ForgetCar(this);
    CarRenderDestruction destruction {Held(this), -1};
    platform::RunWithRuntimeCleanup(DestroyBody, FinishDestruction, &destruction);
}

CarRenderConn* CarRenderConn::DeleteIncoming(const volatile unsigned char& flags) {
    auto* const owner = Held(this);
    owner->Destroy();
    // Native reads only the original flags BYTE, after the whole destructor.
    if ((flags & 1u) && owner)
        memory::FastMem::Global().Free(owner, 0x400, nullptr);
    return owner;
}

namespace {
__attribute__((noipa)) CarRenderConn* DeleteIncoming(
    CarRenderConn* owner, const volatile unsigned char* flags) {
    return owner->DeleteIncoming(*flags);
}
}

void NFS_THISCALL DestroyCarRenderConnection(CarRenderConn* owner) {
    owner->Destroy();
}

__attribute__((naked, noipa)) CarRenderConn* NFS_THISCALL DeleteCarRenderConnection(
    CarRenderConn*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[destroy]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [destroy] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x0075d710, nfs::car::DestroyCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075d710, nfs::car::DestroyCarRenderConnection);
NFS_BIND_CODE(0x0075e750, nfs::car::DeleteCarRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075e750, nfs::car::DeleteCarRenderConnection);
