#include "game/sim/object_index_storage.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/car/vehicles/pvehicle.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"
#include "game/runtime/original_data/objects.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/link_membership_registry.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {

namespace detail {
constinit unsigned helicopterVehicleKind{};
}

namespace {

unsigned InitializeHelicopterVehicleKind() {
    const unsigned kind = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008AAA2C)));
    static_cast<volatile unsigned&>(HelicopterVehicleKind()) = kind;
    return kind;
}

template<auto KeyAddress, auto NameAddress>
unsigned InitializeVehicleKindHash() {
    const unsigned key = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    *reinterpret_cast<volatile unsigned*>(KeyAddress.Address()) = key;
    return key;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// Slot +0x0C of a word vector: the capacity to grow to for a wanted size.
using Grown67eca0Fn = unsigned NFS_THISCALL(void* vector, unsigned wanted);
// 0x0041AE90 -- thiscall, `ret 0x4`: reserve that many words.
using Reserve67eca0Fn = void NFS_THISCALL(void* vector, unsigned wanted);

// push_back on a word vector laid out {vtable, begin, capacity, size}, the
// shape the original writes out twice at 0x0067ED58 and 0x0067EDB3.
void PushWord_67eca0(void* vector, void* value) {
    const unsigned size = At<unsigned>(vector, 0xc);
    if (size >= At<unsigned>(vector, 0x8)) {
        ::nfs::CodeAt<Reserve67eca0Fn>(0x0041ae90u)(
            vector, Slot<Grown67eca0Fn>(vector, 0xc)(vector, size + 1u));
    }
    void** const slot = reinterpret_cast<void**>(
        At<unsigned>(vector, 0x4) + At<unsigned>(vector, 0xc) * 4u);
    if (slot != nullptr) {
        // Byte publication can alias the vector count read below.
        __builtin_memcpy(slot, &value, sizeof(value));
    }
    ++At<unsigned>(vector, 0xc);
}

using Remove67eca0Fn = void NFS_THISCALL(void* table, void* object,
                                         unsigned mode);
using Insert67eca0Fn = void NFS_THISCALL(void* modes, unsigned mode);
using Ask67eca0Fn = bool NFS_THISCALL(void* self);
using Reset67f4c0Fn = void NFS_THISCALL(void* self);
using PlainFn = void NFS_THISCALL(void* self);
using ModeRemoveFn = void* NFS_THISCALL(void* self, void* value,
                                        unsigned index);
using ModeInsertFn = void NFS_THISCALL(void* link, unsigned index);

}  // namespace

// Remove old membership before reading the current vehicle kind.
void PVehicle::RemoveRegisteredModes(unsigned char* modes) {
    for (unsigned mode = 1; mode < 10; ++mode) {
        ::nfs::CodeAt<Remove67eca0Fn>(0x0067ad40u)(
            reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()),
            modes != nullptr ? modes - 8 : nullptr, mode);
    }
}

void PVehicle::PopulateRegisteredModes(PVehicle* pvehicle, unsigned char* modes) {
    const auto insert = [modes](unsigned mode) {
        ::nfs::CodeAt<Insert67eca0Fn>(0x0067ac20u)(modes, mode);
    };
    switch (pvehicle->driverClass) {
    case 0:
        insert(1);
        insert(6);
        break;
    case 1:
        insert(2);
        insert(5);
        break;
    case 2:
        insert(2);
        insert(4);
        break;
    case 3:
        insert(2);
        insert(3);
        insert(6);
        break;
    case 6:
        insert(1);
        insert(6);
        insert(7);
        break;
    default:
        break;
    }
}

// Callbacks can change the vectors and the key used for the second membership.
void PVehicle::PublishModeMembership(void* self, unsigned char* modes) {
    void* const sub = static_cast<unsigned char*>(self) + 0xac;
    if (!Slot<Ask67eca0Fn>(sub, 0x88)(sub)) {
        PushWord_67eca0(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::SlotOffset(8u))),
                        modes != nullptr ? modes - 8 : nullptr);
    }
    if (At<unsigned>(self, 0x118) == NFS_OBJ(trailerVehicleKindHash)) {
        PushWord_67eca0(reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::SlotOffset(9u))),
                        modes != nullptr ? modes - 8 : nullptr);
    }
}

void NFS_THISCALL PVehicle::RegisterModes(void* self) {
    auto* const pvehicle = static_cast<PVehicle*>(self);
    unsigned char* const modes = static_cast<unsigned char*>(self) + 0xb4;
    RemoveRegisteredModes(modes);
    PopulateRegisteredModes(pvehicle, modes);
    PublishModeMembership(self, modes);
}

// The ring head and next link remain fresh after each item callback.
void NFS_THISCALL PVehicle::Reset(void* self) {
    auto* const vehicle = static_cast<PVehicle*>(self);
    void* node = *At<void**>(self, 0xa0);
    if (node != At<void*>(self, 0xa0)) {
        do {
            void* const item = At<void*>(node, 0x8);
            Slot<Reset67f4c0Fn>(item, 0x8)(item);
            node = *static_cast<void**>(node);
        } while (node != At<void*>(self, 0xa0));
    }
    vehicle->field_128 = 0;
    vehicle->field_130 = 0;
    vehicle->field_150 = 0;
}

// Enter the active or driving membership without caching callback-owned state.
void NFS_THISCALL PVehicle::EnterMode(void* self, int mode) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (mode == 0) {
        ::nfs::CodeAt<ModeInsertFn>(0x0067ac20u)(at + 0xb4, 8);
        void* const part = At<void*>(at, 0xec);
        if (part != nullptr)
            Slot<PlainFn>(part, 0x2c)(part);
        Slot<PlainFn>(self, 0x08)(self);
        return;
    }
    if (mode != 1)
        return;
    void* const part = At<void*>(at, 0xec);
    if (part != nullptr)
        Slot<PlainFn>(part, 0x24)(part);
    ::nfs::containers::LinkMembershipRegistry::Insert(at + 0x38);
    unsigned key = NFS_OBJ(bss_0092C590);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C658);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C5A0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C5E0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C5D0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_00926190);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C568);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
    key = NFS_OBJ(bss_0092C618);
    PVehicle::SetBehaviorKeyFlag(self, &key, 0);
}

// Leave membership before the caller publishes the next mode.
void NFS_THISCALL PVehicle::LeaveMode(void* self, int mode) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (mode == 0) {
        void* const part = At<void*>(at, 0xec);
        if (part != nullptr)
            Slot<PlainFn>(part, 0x30)(part);
        Slot<PlainFn>(self, 0x08)(self);
        unsigned char* const link = ::nfs::Opaque(at + 0xb4);
        void* const value = link != nullptr ? link - 8 : nullptr;
        CodeAt<ModeRemoveFn>(0x0067ad40u)(
            reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address()), value, 8);
        return;
    }
    if (mode != 1)
        return;
    void* const part = At<void*>(at, 0xec);
    if (part != nullptr)
        Slot<PlainFn>(part, 0x20)(part);
    ::nfs::containers::LinkMembershipRegistry::RemoveFirst(at + 0x38);
    unsigned key = NFS_OBJ(bss_0092C590);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C658);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C5A0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C5E0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C5D0);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_00926190);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C568);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
    key = NFS_OBJ(bss_0092C618);
    PVehicle::SetBehaviorKeyFlag(self, &key, 1);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067eca0, nfs::car::PVehicle::RegisterModes);
NFS_DIAGNOSTIC_CODE(0x0067eca0, nfs::car::PVehicle::RegisterModes);
NFS_BIND_CODE(0x0067f4c0, nfs::car::PVehicle::Reset);
NFS_DIAGNOSTIC_CODE(0x0067f4c0, nfs::car::PVehicle::Reset);
NFS_BIND_CODE(0x006864a0, nfs::car::PVehicle::EnterMode);
NFS_DIAGNOSTIC_CODE(0x006864a0, nfs::car::PVehicle::EnterMode);
NFS_BIND_CODE(0x006865d0, nfs::car::PVehicle::LeaveMode);
NFS_DIAGNOSTIC_CODE(0x006865d0, nfs::car::PVehicle::LeaveMode);

// CAR
NFS_BIND_CODE(0x008873f0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(carVehicleKindHash), NFS_COPY_LOCATION(rdata_00897D2C)>);
NFS_DIAGNOSTIC_CODE(0x008873f0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(carVehicleKindHash), NFS_COPY_LOCATION(rdata_00897D2C)>);
// SUBMARINE
NFS_BIND_CODE(0x00887410, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C508), NFS_COPY_LOCATION(rdata_008AAA20)>);
NFS_DIAGNOSTIC_CODE(0x00887410, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C508), NFS_COPY_LOCATION(rdata_008AAA20)>);
// CHOPPER
NFS_BIND_CODE(0x00887430, nfs::car::InitializeHelicopterVehicleKind);
NFS_DIAGNOSTIC_CODE(0x00887430, nfs::car::InitializeHelicopterVehicleKind);
// BIKE
NFS_BIND_CODE(0x00887450, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C5A8), NFS_COPY_LOCATION(rdata_008AAA34)>);
NFS_DIAGNOSTIC_CODE(0x00887450, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C5A8), NFS_COPY_LOCATION(rdata_008AAA34)>);
// BOAT
NFS_BIND_CODE(0x00887470, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C5F8), NFS_COPY_LOCATION(rdata_008AAA3C)>);
NFS_DIAGNOSTIC_CODE(0x00887470, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C5F8), NFS_COPY_LOCATION(rdata_008AAA3C)>);
// SNOWMOBILE
NFS_BIND_CODE(0x00887490, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C63C), NFS_COPY_LOCATION(rdata_008AAA44)>);
NFS_DIAGNOSTIC_CODE(0x00887490, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C63C), NFS_COPY_LOCATION(rdata_008AAA44)>);
// HOVER
NFS_BIND_CODE(0x008874b0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C620), NFS_COPY_LOCATION(rdata_008AAA50)>);
NFS_DIAGNOSTIC_CODE(0x008874b0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C620), NFS_COPY_LOCATION(rdata_008AAA50)>);
// PLANE
NFS_BIND_CODE(0x008874d0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C50C), NFS_COPY_LOCATION(rdata_008AAA58)>);
NFS_DIAGNOSTIC_CODE(0x008874d0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C50C), NFS_COPY_LOCATION(rdata_008AAA58)>);
// TANK
NFS_BIND_CODE(0x008874f0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C4F8), NFS_COPY_LOCATION(rdata_008AAA60)>);
NFS_DIAGNOSTIC_CODE(0x008874f0, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C4F8), NFS_COPY_LOCATION(rdata_008AAA60)>);
// TRAILER
NFS_BIND_CODE(0x00887510, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(trailerVehicleKindHash), NFS_COPY_LOCATION(rdata_008AAA68)>);
NFS_DIAGNOSTIC_CODE(0x00887510, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(trailerVehicleKindHash), NFS_COPY_LOCATION(rdata_008AAA68)>);
// TRAIN
NFS_BIND_CODE(0x00887530, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C4FC), NFS_COPY_LOCATION(rdata_008AAA70)>);
NFS_DIAGNOSTIC_CODE(0x00887530, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C4FC), NFS_COPY_LOCATION(rdata_008AAA70)>);
// TRANSPORT
NFS_BIND_CODE(0x00887550, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C500), NFS_COPY_LOCATION(rdata_008AAA78)>);
NFS_DIAGNOSTIC_CODE(0x00887550, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C500), NFS_COPY_LOCATION(rdata_008AAA78)>);
// RC
NFS_BIND_CODE(0x00887570, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C53C), NFS_COPY_LOCATION(rdata_008AAA84)>);
NFS_DIAGNOSTIC_CODE(0x00887570, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(bss_0092C53C), NFS_COPY_LOCATION(rdata_008AAA84)>);
// TRACTOR
NFS_BIND_CODE(0x00887590, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(tractorVehicleKindHash), NFS_COPY_LOCATION(rdata_008AAA88)>);
NFS_DIAGNOSTIC_CODE(0x00887590, nfs::car::InitializeVehicleKindHash<NFS_COPY_LOCATION(tractorVehicleKindHash), NFS_COPY_LOCATION(rdata_008AAA88)>);
