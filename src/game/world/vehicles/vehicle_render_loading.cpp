#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/message/events/event_record_storage.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/world/streaming/carloader.h"
#include "game/world/collision/wcollider.h"
#include "game/world/collision/collisiongeometry_collection.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::frontend { struct RideInfo; }
namespace nfs::world {
void* Create_787580(unsigned, void*, void*, void*);
void* Lookup_6813b0(unsigned);

namespace {
using LoadingWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) LoadingState {
    unsigned char unk_00[0x28];
    volatile LoadingWord status;
    volatile int carIndex;
    volatile LoadingWord connectionId;
    unsigned char unk_34[0xc];
    frontend::RideInfo* volatile ride;
    void* volatile model;
    unsigned char unk_48[8];
    volatile float bounds[3];
    volatile LoadingWord boundsKind;
    unsigned char unk_60[4];
    WCollider* volatile collider;
};
static_assert(offsetof(LoadingState, status) == 0x28);
static_assert(offsetof(LoadingState, ride) == 0x40);
static_assert(offsetof(LoadingState, model) == 0x44);
static_assert(offsetof(LoadingState, bounds) == 0x50);
static_assert(offsetof(LoadingState, boundsKind) == 0x5c);
static_assert(offsetof(LoadingState, collider) == 0x64);
struct __attribute__((may_alias)) LoadedPart {
    using Complete = void NFS_THISCALL(void*);
    struct Table { unsigned unk_0; Complete* complete; };
    Table* volatile table;
};
// Observed model fields only; this does not claim its allocation size.
struct __attribute__((may_alias)) LoadedModel {
    unsigned char unk_00[0x40];
    LoadedPart* volatile part;
    WCollider* volatile collider;
    unsigned char unk_48[0x68];
    volatile float bounds[3];
    unsigned char unk_bc[0x16ec];
    volatile LoadingWord collisionKind;
    unsigned char unk_17ac[0x1c];
    volatile LoadingWord pending;
};
static_assert(offsetof(LoadedModel, part) == 0x40);
static_assert(offsetof(LoadedModel, collider) == 0x44);
static_assert(offsetof(LoadedModel, bounds) == 0xb0);
static_assert(offsetof(LoadedModel, collisionKind) == 0x17a8);
static_assert(offsetof(LoadedModel, pending) == 0x17c8);
struct __attribute__((may_alias)) CollisionBounds {
    unsigned char unk_00[0x18];
    volatile short x, y, z;
    unsigned short unk_1e;
    volatile LoadingWord kind;
};
static_assert(offsetof(CollisionBounds, kind) == 0x20);
LoadingState& State(VehicleRenderConn* owner) {
    return *reinterpret_cast<LoadingState*>(owner);
}
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
struct Loading {
    VehicleRenderConn* owner;
    volatile unsigned* postOrEvent;
    volatile bool eventOwned;
};
void StartLoadingBody(void* payload) {
    auto& loading = *static_cast<Loading*>(payload);
    auto& state = State(loading.owner);
    const int key = CarLoader::QueueRide(reinterpret_cast<CarLoader*>(NFS_AT(carLoaderStorage)), state.ride);
    auto* const ride = state.ride;
    *reinterpret_cast<volatile LoadingWord*>(reinterpret_cast<unsigned char*>(ride) + 0x304) =
        static_cast<unsigned>(key);
    // Native reads the actual BYTE before reacquiring the ride for +4 clear.
    const unsigned char post = *reinterpret_cast<volatile unsigned char*>(loading.postOrEvent);
    *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned char*>(state.ride) + 4) = 0;
    if (post) {
        void* const event = Held(message::EventArena::Allocate(8));
        *loading.postOrEvent = reinterpret_cast<unsigned>(event);
        loading.eventOwned = true;
        if (event) ::nfs::message::EventRecordStorage::InitializeHeader<
            ::nfs::message::QueuedEventHeader::CommitRenderAssets>(event);
    }
    state.status = 1;
    // RuntimeCleanup runs on success too; successful event publication stays live.
    loading.eventOwned = false;
}
void ReleaseFailedEvent(void* payload) {
    auto& loading = *static_cast<Loading*>(payload);
    if (!loading.eventOwned) return;
    loading.eventOwned = false;
    message::EventArena::Account(reinterpret_cast<void*>(*loading.postOrEvent));
}
__attribute__((noipa)) void StartIncoming(VehicleRenderConn* owner, volatile unsigned* postOrEvent) {
    owner->StartLoadingIncoming(*postOrEvent);
}

// Keep the three wide products and the native Z,-X,Y F32 publications.
void PublishCollisionBounds(LoadingState& state, CollisionBounds& root) {
    const int x = root.x;
    const int y = root.y;
    const int z = root.z;
    auto* const model = Held(static_cast<LoadedModel*>(state.model));
    asm volatile("fildl %[x]; fmuls %[scale];"
        "fildl %[y]; fmuls %[scale];"
        "fildl %[z]; fmuls %[scale];"
        "fstps 0x50(%[owner]); fxch %%st(1); fchs;"
        "fstps 0x54(%[owner]); fstps 0x58(%[owner])"
        : : [x] "m"(x), [y] "m"(y), [z] "m"(z),
            [scale] "m"(*reinterpret_cast<volatile float*>(NFS_AT(earlySharedFloat0p001))),
            [owner] "r"(&state) : "st", "st(1)", "st(2)", "memory");
    model->collisionKind = root.kind;
}
void PublishModelBounds(LoadingState& state) {
    auto* const model = Held(static_cast<LoadedModel*>(state.model));
    // Both FLD/FST32 pairs are observable for non-finite payloads; Z is raw.
    // Snapshot all inputs before any possibly aliased owner stores.
    asm volatile("flds 0xb0(%[model]); movl 0xb8(%[model]),%%eax;"
        "flds 0xb4(%[model]); fxch %%st(1);"
        "fstps 0x50(%[owner]); movl %%eax,0x58(%[owner]);"
        "movl $0,0x5c(%[owner]); fstps 0x54(%[owner])"
        : : [model] "r"(model), [owner] "r"(&state)
        : "eax", "st", "st(1)", "memory");
}
}  // namespace

void VehicleRenderConn::StartLoading(unsigned post) {
    volatile unsigned postOrEvent = post;
    StartLoadingIncoming(postOrEvent);
}
void VehicleRenderConn::StartLoadingIncoming(volatile unsigned& postOrEvent) {
    Loading loading {Held(this), &postOrEvent, false};
    platform::RunWithRuntimeCleanup(StartLoadingBody, ReleaseFailedEvent, &loading);
}
void VehicleRenderConn::CompleteLoading(void* incomingModel) {
    auto* const owner = Held(this);
    auto* const model = Held(static_cast<LoadedModel*>(incomingModel));
    auto& state = State(owner);
    state.status = 2;
    if (model) {
        if (!state.collider)
            state.collider = static_cast<WCollider*>(Create_787580(state.connectionId,
                reinterpret_cast<void*>(1), reinterpret_cast<void*>(0x1c), nullptr));
        model->collider = state.collider;
    }
    state.model = model;
    // Native proceeds to the model dereference even on the null input path.
    auto* const part = model->part;
    if (part) part->table->complete(part);
    model->pending = 0;
    const unsigned index = static_cast<unsigned>(state.carIndex);
    const unsigned names = *reinterpret_cast<volatile LoadingWord*>(NFS_AT(bss_009B09D8));
    const unsigned key = HashString(reinterpret_cast<const char*>(names + index * 0xd0u));
    void* const collection = Lookup_6813b0(key);
    if (!collection) {
        PublishModelBounds(state);
        return;
    }
    auto* const root = static_cast<CollisionBounds*>(Collection::RootEntry(collection));
    if (root) PublishCollisionBounds(state, *root);
}

__attribute__((naked, noipa)) void NFS_THISCALL StartVehicleRenderLoading(
        VehicleRenderConn*, unsigned) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[start]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $4"
        : : [start] "i"(&StartIncoming) : "memory");
}
void NFS_THISCALL CompleteVehicleRenderLoading(VehicleRenderConn* owner, void* model) {
    owner->CompleteLoading(model);
}
}  // namespace nfs::world

NFS_BIND_CODE(0x0075d1a0, nfs::world::StartVehicleRenderLoading);
NFS_DIAGNOSTIC_CODE(0x0075d1a0, nfs::world::StartVehicleRenderLoading);
NFS_BIND_CODE(0x00738a10, nfs::world::CompleteVehicleRenderLoading);
NFS_DIAGNOSTIC_CODE(0x00738a10, nfs::world::CompleteVehicleRenderLoading);
