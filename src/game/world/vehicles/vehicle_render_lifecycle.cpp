#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/world/collision/world_connection_reference.h"
#include "game/world/collision/wcollider.h"
#include "game/sim/connection.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashStringLower(const char*); }
namespace nfs::array {
struct Reg_74cde0; struct List_7548e0;
template<class Traits> void* NFS_THISCALL Register(void*);
template<class Traits> void NFS_THISCALL Unregister(void*);
}
namespace nfs::attrib {
struct Bind_7327e0;
template<class T> CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle*, void*, unsigned, void*);
}

namespace nfs::world {
struct __attribute__((may_alias)) VehicleViewArguments {
    void* volatile source;
    volatile int index;
};
static_assert(sizeof(VehicleViewArguments) == 8);

namespace {
using ViewWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) VehicleViewState {
    sim::SimConnection connection;
    unsigned char unk_10[4]; // Registration is the address token at +11.
    attrib::CollectionHandle attributes;
    volatile unsigned loadState;
    volatile int carIndex;
    WorldConnectionReference reference;
    void* volatile body;
    void* volatile owner;
    unsigned char unk_48[8];
    volatile unsigned pose[4];
    volatile unsigned char flag60;
    unsigned char unk_61[3];
    WCollider* volatile collider;
    volatile unsigned bodySlot;
    unsigned char unk_6c[4];
};
static_assert(sizeof(VehicleViewState) == 0x70);
static_assert(offsetof(VehicleViewState, attributes) == 0x14);
static_assert(offsetof(VehicleViewState, reference) == 0x30);
static_assert(offsetof(VehicleViewState, owner) == 0x44);
static_assert(offsetof(VehicleViewState, collider) == 0x64);
VehicleViewState& State(VehicleRenderConn* owner) {
    return *reinterpret_cast<VehicleViewState*>(owner);
}
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
void* Registration(VehicleRenderConn* owner) {
    // Native unregister preserves its nullable address-token boundary.
    return owner ? reinterpret_cast<unsigned char*>(owner) + 0x11 : nullptr;
}
}

struct VehicleViewLifetime {
    VehicleRenderConn* owner;
    const volatile VehicleViewArguments* incoming;
    volatile int credit;
};

void VehicleRenderConn::ReleaseLifetimeStage(void* payload) {
    auto& lifetime = *static_cast<VehicleViewLifetime*>(payload);
    auto* const owner = lifetime.owner;
    const int credit = lifetime.credit;
    lifetime.credit = credit - 1;
    switch (credit) {
    case 3: State(owner).reference.Destroy(); break;
    case 2: State(owner).attributes.Release(); break;
    case 1: array::Unregister<array::List_7548e0>(Registration(owner)); break;
    case 0: State(owner).connection.Destroy(); break;
    }
}

void VehicleRenderConn::FinishLifetime(void* payload) {
    auto& lifetime = *static_cast<VehicleViewLifetime*>(payload);
    if (lifetime.credit < 0) return;
    platform::RunWithRuntimeCleanup(ReleaseLifetimeStage, FinishLifetime, payload);
}

void VehicleRenderConn::InitializeBody(void* payload) {
    auto& lifetime = *static_cast<VehicleViewLifetime*>(payload);
    auto* const owner = Held(lifetime.owner);
    auto& state = State(owner);
    // The source is consumed before the first callback, the index afterwards.
    sim::SimConnection::Initialize(owner, lifetime.incoming->source);
    lifetime.credit = 0;
    array::Register<array::Reg_74cde0>(Registration(owner));
    lifetime.credit = 1;
    *reinterpret_cast<volatile ViewWord*>(owner) = NFS_AT(vehicleRenderConnectionTable);
    attrib::HandleBind<attrib::Bind_7327e0>(&state.attributes, nullptr, 0, nullptr);
    state.carIndex = lifetime.incoming->index;
    lifetime.credit = 2;
    state.loadState = 0;
    state.reference.InitializeDirect(0);
    state.body = nullptr;
    state.owner = nullptr;
    state.pose[0] = 0;
    state.pose[1] = 0;
    state.pose[2] = 0;
    state.pose[3] = 0;
    const unsigned index = static_cast<unsigned>(state.carIndex);
    state.flag60 = 0;
    state.collider = nullptr;
    state.bodySlot = 0;
    const auto* const records = *reinterpret_cast<const char* const volatile*>(NFS_AT(bss_009B09D8));
    const char* const name = records + index * 0xd0u + 0x10u;
    lifetime.credit = 3;
    auto* const collection = attrib::FindCollectionOrDefault(
        0xa5b543b7u, HashStringLower(name));
    state.attributes.SetCollection(collection);
    // RuntimeCleanup also runs normally; completed construction owns its fields.
    lifetime.credit = -1;
}

VehicleRenderConn* VehicleRenderConn::InitializeIncoming(
        void* storage, const volatile VehicleViewArguments& incoming) {
    auto* const owner = Held(static_cast<VehicleRenderConn*>(storage));
    VehicleViewLifetime lifetime {owner, &incoming, -1};
    platform::RunWithRuntimeCleanup(InitializeBody, FinishLifetime, &lifetime);
    return owner;
}

VehicleRenderConn* VehicleRenderConn::Initialize(void* storage, void* source, int index) {
    const VehicleViewArguments incoming {source, index};
    return InitializeIncoming(storage, incoming);
}

void VehicleRenderConn::DestroyBody(void* payload) {
    auto& lifetime = *static_cast<VehicleViewLifetime*>(payload);
    auto* const owner = Held(lifetime.owner);
    auto& state = State(owner);
    *reinterpret_cast<volatile ViewWord*>(owner) = NFS_AT(vehicleRenderConnectionTable);
    void* const linked = state.owner;
    lifetime.credit = 3;
    if (linked)
        *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(linked) + 0x44) = nullptr;
    WCollider* const collider = state.collider;
    if (collider) {
        collider->Release();
        state.collider = nullptr;
    }
    owner->Unload();
    lifetime.credit = 2;
    state.reference.Destroy();
    lifetime.credit = 1;
    state.attributes.Release();
    // Native keeps credit 1 through normal unregister, then disarms before base.
    array::Unregister<array::List_7548e0>(Registration(owner));
    lifetime.credit = -1;
    state.connection.Destroy();
}

void VehicleRenderConn::Destroy() {
    VehicleViewLifetime lifetime {Held(this), nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyBody, FinishLifetime, &lifetime);
}

VehicleRenderConn* VehicleRenderConn::DeleteIncoming(const volatile unsigned char& flags) {
    auto* const owner = Held(this);
    owner->Destroy();
    if ((flags & 1u) && owner)
        memory::FastMem::Global().Free(owner, 0x70, nullptr);
    return owner;
}

namespace {
__attribute__((noipa)) VehicleRenderConn* InitializeIncoming(
        VehicleRenderConn* owner, const volatile VehicleViewArguments* incoming) {
    return VehicleRenderConn::InitializeIncoming(owner, *incoming);
}
__attribute__((noipa)) VehicleRenderConn* DeleteIncoming(
        VehicleRenderConn* owner, const volatile unsigned char* flags) {
    return owner->DeleteIncoming(*flags);
}
}

__attribute__((naked, noipa)) VehicleRenderConn* NFS_THISCALL InitializeVehicleView(
        VehicleRenderConn*, void*, int) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[initialize]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $8"
        : : [initialize] "i"(&InitializeIncoming) : "memory");
}
void NFS_THISCALL DestroyVehicleView(VehicleRenderConn* owner) { owner->Destroy(); }
__attribute__((naked, noipa)) VehicleRenderConn* NFS_THISCALL DeleteVehicleView(
        VehicleRenderConn*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[destroy]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [destroy] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007591c0, nfs::world::InitializeVehicleView);
NFS_DIAGNOSTIC_CODE(0x007591c0, nfs::world::InitializeVehicleView);
NFS_BIND_CODE(0x0075d100, nfs::world::DestroyVehicleView);
NFS_DIAGNOSTIC_CODE(0x0075d100, nfs::world::DestroyVehicleView);
NFS_BIND_CODE(0x0075e690, nfs::world::DeleteVehicleView);
NFS_DIAGNOSTIC_CODE(0x0075e690, nfs::world::DeleteVehicleView);
