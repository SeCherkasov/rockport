#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/world/legacy/helirenderconn.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/memory/pools/fast_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"


namespace nfs::world {
struct __attribute__((may_alias)) HeliConstructionArguments {
    void* volatile source;
    volatile unsigned index;
    void* volatile description;
};
static_assert(sizeof(HeliConstructionArguments) == 12);

namespace {
using HeliWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) HeliTransform {
    volatile HeliWord words[16];
    void SeedPrefix() {
        for (unsigned i = 0; i != 15; ++i)
            words[i] = (i == 0 || i == 5 || i == 10) ? 0x3f800000u : 0u;
    }
    void SeedIdentity() { SeedPrefix(); words[15] = 0x3f800000u; }
};
struct __attribute__((may_alias)) HeliPoseStorage {
    unsigned char base[0x70];
    HeliTransform transforms[4];
    unsigned char unk_170[0x40];
    volatile HeliWord fetchPose[4];
};
static_assert(offsetof(HeliPoseStorage, transforms) == 0x70);
static_assert(offsetof(HeliPoseStorage, fetchPose) == 0x1b0);
static_assert(sizeof(HeliPoseStorage) == 0x1c0);
struct __attribute__((may_alias)) HeliDescription {
    unsigned unk_0;
    volatile unsigned nameHash;
    void* volatile target;
    volatile unsigned char flag;
};
static_assert(offsetof(HeliDescription, target) == 8);
static_assert(offsetof(HeliDescription, flag) == 12);

template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
void PublishHeliTable(HeliRenderConn* owner) {
    *reinterpret_cast<volatile HeliWord*>(owner) = NFS_AT(helicopterRenderDispatch);
}
struct Construction {
    HeliRenderConn* owner;
    const volatile HeliConstructionArguments* incoming;
    volatile bool baseOwned;
};
void ReleaseFailedBase(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (!construction.baseOwned) return;
    construction.baseOwned = false;
    // The native ctor funclet calls the base, without the derived table store.
    reinterpret_cast<VehicleRenderConn*>(construction.owner)->Destroy();
}
void ConstructBody(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const owner = Held(construction.owner);
    // Both base words are captured before base callbacks. The third incoming
    // word is borrowed until after the four transforms have been prepared.
    const unsigned index = construction.incoming->index;
    void* const source = construction.incoming->source;
    VehicleRenderConn::Initialize(owner, source, static_cast<int>(index));
    PublishHeliTable(owner);
    auto& pose = *reinterpret_cast<HeliPoseStorage*>(owner);
    pose.fetchPose[0] = 0;
    pose.fetchPose[1] = 0;
    pose.fetchPose[2] = 0;
    pose.fetchPose[3] = 0x3f800000u;
    pose.transforms[0].SeedIdentity();
    pose.transforms[1].SeedIdentity();
    pose.transforms[2].SeedPrefix();
    // Native75D971 arms its sole base credit immediately before +12C.
    construction.baseOwned = true;
    pose.transforms[2].words[15] = 0x3f800000u;
    pose.transforms[3].SeedIdentity();
    auto* const description = static_cast<HeliDescription*>(construction.incoming->description);
    const int setup = description->flag == 0;
    void* const target = description->target;
    reinterpret_cast<VehicleRenderConn*>(owner)->Load(target, 5, setup, nullptr);
    // RuntimeCleanup also runs normally; completed construction keeps its base.
    construction.baseOwned = false;
}
struct FactoryAllocation {
    HeliRenderConn* block;
    void* request;
    HeliDescription* description;
    unsigned index;
    HeliRenderConn* result;
    volatile bool owned;
};
void ConstructAllocated(void* payload) {
    auto& allocation = *static_cast<FactoryAllocation*>(payload);
    const HeliConstructionArguments incoming {
        allocation.request, allocation.index, allocation.description};
    allocation.result = HeliRenderConn::ConstructIncoming(allocation.block, incoming);
    allocation.owned = false;
}
void ReleaseFailedAllocation(void* payload) {
    auto& allocation = *static_cast<FactoryAllocation*>(payload);
    if (!allocation.owned) return;
    allocation.owned = false;
    memory::FastMem::ReleaseBlock(allocation.block, 0x1c0);
}
__attribute__((noipa)) HeliRenderConn* ConstructIncoming(
        HeliRenderConn* owner, const volatile HeliConstructionArguments* incoming) {
    return HeliRenderConn::ConstructIncoming(owner, *incoming);
}
__attribute__((noipa)) HeliRenderConn* DeleteIncoming(
        HeliRenderConn* owner, const volatile unsigned char* flags) {
    return owner->DeleteIncoming(*flags);
}
}  // namespace

HeliRenderConn* HeliRenderConn::ConstructIncoming(void* storage,
        const volatile HeliConstructionArguments& incoming) {
    auto* const owner = Held(static_cast<HeliRenderConn*>(storage));
    Construction construction {owner, &incoming, false};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseFailedBase, &construction);
    return owner;
}
void HeliRenderConn::Destroy() {
    PublishHeliTable(this);
    reinterpret_cast<VehicleRenderConn*>(this)->Destroy();
}
HeliRenderConn* HeliRenderConn::DeleteIncoming(const volatile unsigned char& flags) {
    auto* const owner = Held(this);
    owner->Destroy();
    if ((flags & 1u) && owner)
        memory::FastMem::Global().Free(owner, 0x1c0, nullptr);
    return owner;
}
HeliRenderConn* HeliRenderConn::Create(void* request) {
    auto* const heldRequest = Held(request);
    auto* const description = Held(*reinterpret_cast<HeliDescription* const volatile*>(
        static_cast<unsigned char*>(heldRequest) + 4));
    const unsigned index = car::CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), description->nameHash);
    if (index == 0xffffffffu || static_cast<int>(index) >= 0x54) return nullptr;
    auto* const block = static_cast<HeliRenderConn*>(
        memory::FastMem::Global().Allocate(0x1c0, nullptr));
    if (!block) return nullptr;
    FactoryAllocation allocation {block, heldRequest, description, index, nullptr, true};
    platform::RunWithRuntimeCleanup(ConstructAllocated, ReleaseFailedAllocation, &allocation);
    return allocation.result;
}

__attribute__((naked, noipa)) HeliRenderConn* NFS_THISCALL ConstructHeliRenderConnection(
        HeliRenderConn*, void*, unsigned, void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[construct]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $12"
        : : [construct] "i"(&ConstructIncoming) : "memory");
}
void NFS_THISCALL DestroyHeliRenderConnection(HeliRenderConn* owner) { owner->Destroy(); }
__attribute__((naked, noipa)) HeliRenderConn* NFS_THISCALL DeleteHeliRenderConnection(
        HeliRenderConn*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[destroy]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [destroy] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0075d810, nfs::world::ConstructHeliRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075d810, nfs::world::ConstructHeliRenderConnection);
NFS_BIND_CODE(0x0075e680, nfs::world::DestroyHeliRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075e680, nfs::world::DestroyHeliRenderConnection);
NFS_BIND_CODE(0x0075e650, nfs::world::DeleteHeliRenderConnection);
NFS_DIAGNOSTIC_CODE(0x0075e650, nfs::world::DeleteHeliRenderConnection);
NFS_BIND_CODE(0x0075e780, nfs::world::HeliRenderConn::Create);
NFS_DIAGNOSTIC_CODE(0x0075e780, nfs::world::HeliRenderConn::Create);
