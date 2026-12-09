#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/sim/object_index_storage.h"
#include "game/math/vectors/vector_constants.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/sim/registered_interface.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/math/transforms/transform.h"
#include "game/ai/targets/target.h"
#include "game/sim/object.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/car/vehicles/physics_vehicle_registry.h"
#include "game/car/physics/physicsobject.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void* owner, unsigned key, int index);
}  // namespace nfs::attrib
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void* self, unsigned key, const void* value);
}  // namespace nfs::stl



namespace nfs::car {
namespace detail {
constinit containers::RingLinks physicsVehicleRegistry{};
}  // namespace detail

namespace {
void ReleasePhysicsVehicles() {
    PhysicsVehicleRegistry().ClearDeleting(offsetof(PVehicle, physicsRegistryLink));
}
int InitializePhysicsVehicles() {
    containers::RingLinks::InitializeSentinel(&PhysicsVehicleRegistry());
    return runtime::ExitRegistry::RegisterAtExit(&ReleasePhysicsVehicles);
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

unsigned char* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

using Vehicle689020AddFn = void* NFS_THISCALL(void* list, unsigned key,
                                              const void* value);
using Vehicle689020AttributeFn = void* NFS_THISCALL(void* owner,
                                                    unsigned key, int index);
using Vehicle689020DefaultFn = void*(unsigned size);
using Vehicle689020CapacityFn = unsigned NFS_THISCALL(void* self,
                                                      unsigned wanted);
using Vehicle689020GrowFn = void NFS_THISCALL(void* self, unsigned capacity);
using Vehicle689020PlainFn = void NFS_THISCALL(void* self);
using Vehicle689020HashFn = unsigned(const char* text);
using Vehicle689020PlaceFn = void NFS_THISCALL(void* self, void* where,
                                               const unsigned* matrix);
using Vehicle689020SoundFn = void*(void* list, void* entry, unsigned hash,
                                   float time, unsigned scale);

void PVehicle::JoinConstructionInterface(void* self, unsigned offset, unsigned key,
                                         unsigned vtable) {
    void* const list = self != nullptr ? Shift(self, 0x10) : nullptr;
    void* const entry = Shift(self, offset);
    At<unsigned>(entry, 0x0) = NFS_AT(sharedUnitAndBaseInterface, __builtin_offsetof(::nfs::copy::SharedUnitAndBaseInterface, deleteCallback));
    At<void*>(entry, 0x4) = list;
    ::nfs::Named<Vehicle689020AddFn>(&::nfs::stl::SortedInsert8)(list, key, entry);
    At<unsigned>(entry, 0x0) = vtable;
}

void* PVehicle::ConstructionAttribute(void* self, unsigned key) {
    void* found = ::nfs::Named<Vehicle689020AttributeFn>(&::nfs::attrib::GetValuePtr)(
        &static_cast<PVehicle*>(self)->attributes, key, 0);
    if (found == nullptr) {
        found = ::nfs::Named<Vehicle689020DefaultFn>(&::nfs::attrib::DefaultValuePtr)(0x10);
    }
    return found;
}

// 0x00689020. Preserve all nine incoming words and the full original self reply.
void* NFS_THISCALL PVehicle::Initialize(void* self, int kind, void* handle,
                                    void* source, void* where, unsigned fifth,
                                    const unsigned* image,
                                    const unsigned* position,
                                    const unsigned* override,
                                    unsigned ninth) {
    // Keep every address-taken scratch object alive through the full operation.
    unsigned name;
    unsigned generated[16];
    unsigned copy[16];
    ConstructInterfaces(self, handle);
    InitializeConstructionState(self, kind, fifth, position, override, ninth);
    PublishConstructionBindings(self, image);
    ActivateConstruction(self, name);
    PlaceConstruction(self, source, where, generated, copy);
    FinishConstruction(self);
    return self;
}

void PVehicle::ConstructInterfaces(void* self, void* handle) {
    PhysicsObject::InitializeFromRecord(self, handle, std::bit_cast<void*>(1u),
                                        nullptr, 0x18);
    JoinConstructionInterface(self, 0xac, CodeAddress(0x004040e0u), NFS_AT(vehicleIndexRegistrationDispatch));
    JoinConstructionInterface(self, 0xb4, CodeAddress(0x00668440u), NFS_AT(cinematicEnrollmentDispatch));
    JoinConstructionInterface(self, 0xbc,
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::PhysicsObject>(), NFS_AT(physicsObjectRegistrationDispatch));
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008AA940, 0x98);
    At<unsigned>(self, 0x8) = NFS_AT(rdata_008AA940, 0x90);
    At<unsigned>(self, 0x2c) = NFS_AT(rdata_008AA940);
    At<unsigned>(self, 0x38) = NFS_AT(rdata_008AA828, 0xf8);
    At<unsigned>(self, 0x40) = NFS_AT(rdata_008AA828, 0xdc);
    At<unsigned>(self, 0xac) = NFS_AT(rdata_008AA828);
    At<unsigned>(self, 0xb4) = NFS_AT(rdata_008AA810, 0xc);
    At<unsigned>(self, 0xbc) = NFS_AT(rdata_008AA810, 0x4);
    At<unsigned>(self, 0xc4) = NFS_AT(rdata_008AA810);
    attrib::CollectionHandle::CopyPhysicsVehicle(
        reinterpret_cast<attrib::CollectionHandle*>(&static_cast<PVehicle*>(self)->attributes),
        static_cast<const attrib::CollectionHandle*>(handle));

}

void PVehicle::InitializeConstructionState(void* self, int kind, unsigned fifth,
                                            const unsigned* position,
                                            const unsigned* override, unsigned ninth) {
    FillWords(Shift(self, 0xe4), 0, 20);
    At<unsigned>(self, 0x134) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(self, 0x138) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(self, 0x13c) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
    At<int>(self, 0x140) = kind;
    At<unsigned>(self, 0x144) = 0;
    At<unsigned>(self, 0x148) = 0;
    At<unsigned>(self, 0x14c) = 0x3f800000u;
    At<unsigned>(self, 0x150) = 0;
    At<unsigned char>(self, 0x154) = 0;
    At<unsigned>(self, 0x158) = 1;
    At<unsigned char>(self, 0x15c) = 0;
    At<unsigned char>(self, 0x15d) = 0;
    At<unsigned>(self, 0x160) = 0;
    At<unsigned>(self, 0x164) = 0;

    void* const map = Shift(self, 0x168);
    unsigned char* const head =
        static_cast<unsigned char*>(::nfs::containers::AllocateSentinel_675ab0());
    ::nfs::StoreWord<void*>(map, 0x4, head);
    head[0x15] = 1;
    unsigned char* node = At<unsigned char*>(map, 0x4);
    At<void*>(node, 0x4) = node;
    node = At<unsigned char*>(map, 0x4);
    At<void*>(node, 0x0) = node;
    node = At<unsigned char*>(map, 0x4);
    At<void*>(node, 0x8) = node;
    At<unsigned>(map, 0x8) = 0;

    At<unsigned char>(self, 0x174) = 0;
    At<unsigned>(self, 0x178) = fifth;
    At<unsigned char>(self, 0x17c) = 1;
    At<unsigned>(self, 0x180) = 0;
    At<unsigned>(self, 0x184) = 0;
    At<unsigned char>(self, 0x188) = 0;
    At<unsigned char>(self, 0x189) = 0;
    static_cast<PVehicle*>(self)->field_18c = position[0];
    At<unsigned>(self, 0x190) = position[1];
    At<unsigned>(self, 0x194) = position[2];
    At<unsigned>(self, 0x198) = 0;
    At<unsigned>(self, 0x19c) = 0;
    At<unsigned>(self, 0x1a0) = 0;
    static_cast<PVehicle*>(self)->field_1a8 = ninth;
    At<unsigned char>(self, 0x1a4) = 0;
    if (override != nullptr) {
        At<unsigned>(self, 0x198) = override[0];
        At<unsigned>(self, 0x19c) = override[1];
        At<unsigned>(self, 0x1a0) = override[2];
        At<unsigned char>(self, 0x1a4) = 1;
    }

}

void PVehicle::PublishConstructionBindings(void* self, const unsigned* image) {
    auto& head = PhysicsVehicleRegistry();
    auto* const tail = static_cast<containers::RingLinks*>(head.previous);
    auto& link = static_cast<PVehicle*>(self)->physicsRegistryLink;
    static_cast<volatile containers::RingLinks*>(tail)->next = &link;
    static_cast<volatile containers::RingLinks&>(head).previous = &link;
    auto& links = static_cast<volatile containers::RingLinks&>(link);
    links.previous = tail;
    links.next = &head;
    ::nfs::ai::AITarget::RegisterVehicle(Shift(self, 0x2c));

    if (image != nullptr) {
        void* const block = ::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x198, nullptr);
        if (block != nullptr) {
            CopyWords(block, image, 0x66);
        }
        At<void*>(self, 0xe4) = block;
    }
    At<unsigned>(self, 0x118) =
        At<unsigned>(ConstructionAttribute(self, 0x0ef6ddf2u), 0x8);

    unsigned char* const facing = Shift(self, 0xb4);
    void* const seen = facing != nullptr ? facing - 8 : nullptr;
    void* const vector = reinterpret_cast<void*>(::nfs::sim::ObjectIndexStorage::Address());
    unsigned size = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    if (size >= Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CapacityOffset(0u)))) {
        const unsigned capacity =
            Slot<Vehicle689020CapacityFn>(vector, 0xc)(vector, size + 1);
        ::nfs::CodeAt<Vehicle689020GrowFn>(0x0041ae90u)(vector, capacity);
    }
    void** const cell = Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u))) +
                        Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    if (cell != nullptr) {
        // Byte publication can alias the count read below.
        __builtin_memcpy(cell, &seen, sizeof(seen));
    }
    size = Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u))) = size + 1;

}

void PVehicle::ActivateConstruction(void* self, unsigned& name) {
    PVehicle::RegisterModes(self);
    unsigned period;
    switch (At<int>(self, 0x140)) {
    case 0:
        period = 0x3f800000u;
        break;
    case 1:
        period = 0x3e800000u;
        break;
    default:
        period = 0x3f000000u;
        break;
    }
    name = ::nfs::Named<Vehicle689020HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(kVehicleFxTaskName.Address()));
    At<void*>(self, 0x114) = reinterpret_cast<::nfs::sim::SimObject*>(self)->AddTask(&name, period, 0, 0);
    PVehicle::Reset(self);
    void* const helper = At<void*>(self, 0xf8);
    if (helper != nullptr) {
        Slot<Vehicle689020PlainFn>(helper, 0x10)(helper);
    }

}

void PVehicle::PlaceConstruction(void* self, void* source, void* where,
                                 unsigned (&generated)[16], unsigned (&copy)[16]) {
    At<unsigned>(self, 0x148) = 0;
    const unsigned* const matrix =
        static_cast<const unsigned*>(::nfs::math::Matrix4::BuildDirectionFrame(
            generated, source, nullptr));
    CopyWords(copy, matrix, 16);
    ::nfs::CodeAt<Vehicle689020PlaceFn>(0x00685240u)(self, where, copy);

    unsigned char* const body = Shift(self, 0x2c);
    if (body != nullptr) {
        At<unsigned>(body, 0x34) = At<unsigned>(body, 0x8);
    } else {
        At<unsigned>(body, 0x34) = 0;
    }

}

void PVehicle::FinishConstruction(void* self) {
    const char* const sound =
        At<const char*>(ConstructionAttribute(self, 0x5aab860fu), 0xc);
    if (sound != nullptr && *sound != 0) {
        const long double now = ::nfs::sim::SimulationClock::ElapsedSeconds();
        volatile float slot = static_cast<float>(now);
        const unsigned hash = ::nfs::Named<Vehicle689020HashFn>(&::nfs::HashString)(sound);
        At<void*>(self, 0x110) = ::nfs::CodeAt<Vehicle689020SoundFn>(0x006459e0u)(
            Shift(self, 0x10), Shift(self, 0xb4), hash, slot, 0x3f800000u);
    }
    PVehicle::EnterMode(self, 1);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00689020, nfs::car::PVehicle::Initialize);
NFS_DIAGNOSTIC_CODE(0x00689020, nfs::car::PVehicle::Initialize);

NFS_BIND_CODE(0x008875f0, nfs::car::InitializePhysicsVehicles);
NFS_DIAGNOSTIC_CODE(0x008875f0, nfs::car::InitializePhysicsVehicles);
