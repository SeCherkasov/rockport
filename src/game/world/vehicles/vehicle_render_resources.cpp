#include "game/car/original_data/car_resource_slots.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/car/render/car_render_info_lifetime.h"
#include "game/car/render/car_render_record_catalog.h"
#include "game/world/vehicles/vehiclerenderconn.h"
#include "game/world/streaming/carloader.h"
#include "game/world/collision/world_connection_reference.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Fill_56f2b0(void*, void*);
}
namespace nfs::sweep41 { void NFS_THISCALL SetCompositeNameHash(void*, int); }
namespace nfs::world {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern unsigned vehicleCompositeSlots __asm__("vehicleCompositeSlots");
#endif

// The original entry lends these four physical words across its callbacks.
struct __attribute__((may_alias)) VehicleLoadArguments {
    void* volatile target;
    volatile int mode;
    volatile unsigned post;
    void* volatile record;
};
static_assert(sizeof(VehicleLoadArguments) == 16);

namespace {
using ResourceWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) VehicleResourceState {
    unsigned char unk_00[0x28];
    volatile ResourceWord loadState;
    volatile int carIndex;
    WorldConnectionReference reference;
    void* volatile ride;
    void* volatile pending;
    unsigned char unk_48[0x20];
    volatile ResourceWord compositeSlot;
};
static_assert(offsetof(VehicleResourceState, loadState) == 0x28);
static_assert(offsetof(VehicleResourceState, carIndex) == 0x2c);
static_assert(offsetof(VehicleResourceState, reference) == 0x30);
static_assert(offsetof(VehicleResourceState, ride) == 0x40);
static_assert(offsetof(VehicleResourceState, pending) == 0x44);
static_assert(offsetof(VehicleResourceState, compositeSlot) == 0x68);
static_assert(sizeof(VehicleResourceState) == 0x6c);
VehicleResourceState& Resources(VehicleRenderConn* owner) {
    return *reinterpret_cast<VehicleResourceState*>(owner);
}
template<class T> T* Held(T* pointer) {
    asm volatile("" : "+r"(pointer) : : "memory");
    return pointer;
}
volatile unsigned& CompositeSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return vehicleCompositeSlots;
#else
    return *reinterpret_cast<volatile unsigned*>(0x00903690u);
#endif
}
__attribute__((noipa)) bool LoadIncoming(VehicleRenderConn* owner,
        const volatile VehicleLoadArguments* incoming) {
    return owner->LoadIncoming(*incoming);
}
}  // namespace

void VehicleRenderConn::ReserveCompositeSlot() {
    auto& state = Resources(this);
    // Native75D291 reads the range selector before retaining the slot mask.
    const unsigned alternate = *reinterpret_cast<volatile ResourceWord*>(NFS_AT(alternateVinylResourceMode));
    const unsigned available = CompositeSlots();
    const unsigned first = alternate ? 5u : 1u;
    const unsigned last = alternate ? 12u : 4u;
    for (unsigned slot = first; slot <= last; ++slot) {
        const unsigned bit = 1u << (slot - 1u);
        if (!(available & bit)) continue;
        CompositeSlots() = available & ~bit;
        state.compositeSlot = slot;
        break;
    }
    const unsigned selected = state.compositeSlot;
    if (selected)
        sweep41::SetCompositeNameHash(state.ride, static_cast<int>(selected));
}

bool VehicleRenderConn::Load(void* target, int mode, unsigned post, void* record) {
    const VehicleLoadArguments incoming {target, mode, post, record};
    return LoadIncoming(incoming);
}
bool VehicleRenderConn::LoadIncoming(const volatile VehicleLoadArguments& incoming) {
    auto* const owner = Held(this);
    auto& state = Resources(owner);
    if (state.pending || state.carIndex == -1) return false;

    // Link the requested connection before allocating its ride. No native EH
    // credit is added here: failures propagate to the caller's existing owner.
    state.reference.Rebind(reinterpret_cast<unsigned>(incoming.target));
    void* const ride = Held(::nfs::memory::runtime::Allocate(0x310));
    if (ride) {
        // Fresh storage has no composite texture identity yet. Reinitializing
        // an existing RideInfo still preserves its published composite names.
        auto* const freshRide = static_cast<frontend::RideInfo*>(ride);
        freshRide->field_40 = 0u;
        freshRide->field_44 = 0u;
        frontend::RideInfo::Initialize(freshRide, 0xffffffffu, 0, 0, 0);
    }
    const int mode = incoming.mode;
    const int carIndex = state.carIndex;
    state.ride = ride;
    // The original null-allocation path also reaches this initialization.
    frontend::RideInfo::Initialize(
        static_cast<frontend::RideInfo*>(ride), static_cast<unsigned>(carIndex), mode, 0, 0);
    if (::nfs::car::CarRenderRecordCatalog::IsSkinned(state.carIndex)) owner->ReserveCompositeSlot();

    frontend::RideInfo::ApplyDefaultParts(
        static_cast<frontend::RideInfo*>(state.ride));
    void* const record = incoming.record;
    if (record) frontend::Fill_56f2b0(record, state.ride);
    // Capture the loading flag only after the optional record callback.
    // StartLoading consumes its low BYTE and owns the private event scratch.
    const unsigned post = incoming.post;
    owner->StartLoading(post);
    return true;
}

void VehicleRenderConn::Unload() {
    auto* const owner = Held(this);
    auto& state = Resources(owner);
    if (!state.loadState) return;
    void* const ride = state.ride;
    if (ride) {
        const int loaderKey = *reinterpret_cast<volatile int*>(
            static_cast<unsigned char*>(ride) + 0x304);
        CarLoader::ReleaseRideByKey(reinterpret_cast<CarLoader*>(NFS_AT(carLoaderStorage)), loaderKey);
        // Unregistration may replace the ride: native75C4F5 reloads it.
        ::nfs::memory::runtime::Release(state.ride);
        const unsigned slot = state.compositeSlot;
        state.ride = nullptr;
        if (slot) {
            CompositeSlots() = CompositeSlots() | (1u << ((slot - 1u) & 31u));
            state.compositeSlot = 0;
        }
    }
    state.reference.Unlock();
    void* const pending = Held(state.pending);
    if (pending) {
        car::DestroyCarRenderInfo(pending);
        ::nfs::memory::runtime::Release(pending);
        state.pending = nullptr;
    }
    state.loadState = 0;
}

__attribute__((naked, noipa)) bool NFS_THISCALL LoadVehicleRenderResources(
        VehicleRenderConn*, void*, int, unsigned, void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[load]; addl $8,%%esp; leave;"
        ".cfi_restore %%ebp; .cfi_def_cfa %%esp,4; ret $16"
        : : [load] "i"(&LoadIncoming) : "memory");
}
void NFS_THISCALL UnloadVehicleRenderResources(VehicleRenderConn* owner) { owner->Unload(); }
}  // namespace nfs::world

NFS_BIND_CODE(0x0075d220, nfs::world::LoadVehicleRenderResources);
NFS_DIAGNOSTIC_CODE(0x0075d220, nfs::world::LoadVehicleRenderResources);
NFS_BIND_CODE(0x0075c4d0, nfs::world::UnloadVehicleRenderResources);
NFS_DIAGNOSTIC_CODE(0x0075c4d0, nfs::world::UnloadVehicleRenderResources);
