#include "game/car/vehicles/vehicle_runtime_names.h"
#include "core/hash.h"
#include "game/car/render/draw_vehicle_resources.h"
#include "game/sim/packet_dispatch.h"
#include "game/car/render/draw_heli_resources.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs {
unsigned HashString(const char* text);
}
namespace nfs::car {
void* NFS_THISCALL Construct_68c690(void* self, const char* name,
                                   unsigned word, unsigned char flag);

namespace {
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn* volatile>(At<void* volatile>(object, 0), offset);
}
struct alignas(4) HeliOpenDescriptor {
    unsigned table;
    unsigned nameHash;
    unsigned bodyWord;
    unsigned char flag;
    unsigned char unk_0d[3];
};
static_assert(offsetof(HeliOpenDescriptor, flag) == 0xc);
static_assert(sizeof(HeliOpenDescriptor) == 0x10);
enum class Credit : int { None = -1, Vehicle, Downwash, Effects, Descriptor };
}  // namespace

struct DrawHeliLifetime {
    DrawHeliResources* owner;
    void* parameters;
    volatile unsigned* incoming;
    volatile Credit credit = Credit::None;
    HeliOpenDescriptor descriptor;
};

void DrawHeliResources::InstallClassTables() {
    vehicle.objectTable = NFS_AT(rdata_008AD578, 0xa4);
    vehicle.behaviorTable = NFS_AT(rdata_008AD578, 0x9c);
    At<volatile unsigned>(this, 0x4c) = NFS_AT(rdata_008AD578, 0x80);
    At<volatile unsigned>(this, 0x54) = NFS_AT(rdata_008AD578);
    At<volatile unsigned>(this, 0x60) = NFS_AT(rdata_008AD488, 0xd0);
}

void DrawHeliResources::InitializeEffectAndDescriptor(DrawHeliLifetime& lifetime) {
    using Instance = void* NFS_THISCALL(void*);
    using Flag = unsigned char NFS_THISCALL(void*);
    using BodyWord = unsigned NFS_THISCALL(void*);

    sim::SimEffect::Initialize(&downwash, nullptr, 0);
    lifetime.credit = Credit::Downwash;
    const unsigned key = HashString(reinterpret_cast<const char*>(NFS_AT(rdata_008AD6E8)));
    attrib::CollectionHandle::BindEnvironmentEffects(&effects, key);

    // The native captures both the model and its entry before credit 2.
    void* const model = Held(At<void* volatile>(this, 0x48));
    unk_f8 = 0;
    unk_fc = 0;
    auto* const instanceEntry = Slot<Instance>(model, 0x48);
    lifetime.credit = Credit::Effects;
    void* const instance = instanceEntry(model);
    const char* name = At<const char* volatile>(At<void* volatile>(instance, 8), 0x1c);
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    name = Held(name);
    void* const again = At<void* volatile>(this, 0x48);
    auto* const flagEntry = Slot<Flag>(again, 0x40);
    void* const body = Held(vehicle.body);
    const unsigned char flag = flagEntry(again);
    const unsigned word = Slot<BodyWord>(body, 0x70)(body);
    Construct_68c690(&lifetime.descriptor, name, word, flag);
    lifetime.credit = Credit::Descriptor;
}

void DrawHeliResources::OpenTaskAndService(DrawHeliLifetime& lifetime) {
    // 6BA194 repurposes the caller's original S+4 cell, not a private hash.
    *lifetime.incoming = ::nfs::HashString_5cc240(
        reinterpret_cast<const char*>(NFS_AT(physicsTaskName)));
    auto* const object = reinterpret_cast<sim::SimObject*>(this);
    void* const added = Held(object->AddTask(
        const_cast<unsigned*>(lifetime.incoming), 0x3f800000u, 0, 1));
    task = added;
    service = object->PostService(0x804c146eu, &lifetime.descriptor);
}

void DrawHeliResources::ResolveInterfaces() {
    motion = stl::SortedFindValue8(At<void* volatile>(vehicle.body, 4), CodeAddress(0x004040e0u));
    state = stl::SortedFindValue8(At<void* volatile>(vehicle.body, 4), CodeAddress(0x004039c0u));
}

void DrawHeliResources::Build(void* payload) {
    auto& lifetime = *static_cast<DrawHeliLifetime*>(payload);
    auto* const owner = lifetime.owner;
    DrawVehicleResources::Initialize(owner, lifetime.parameters);
    lifetime.credit = Credit::Vehicle;
    owner->InstallClassTables();
    owner->service = nullptr;
    owner->InitializeEffectAndDescriptor(lifetime);
    owner->OpenTaskAndService(lifetime);
    owner->ResolveInterfaces();
    // Cleanup participates in normal completion too; only unwind owns these.
    lifetime.credit = Credit::None;
}

void DrawHeliResources::ReleaseOne(void* payload) {
    auto& lifetime = *static_cast<DrawHeliLifetime*>(payload);
    auto* const owner = lifetime.owner;
    switch (lifetime.credit) {
    case Credit::Descriptor:
        lifetime.credit = Credit::Effects;
        ::nfs::sim::PacketDispatch::RestoreBaseTable(lifetime.descriptor.table);
        break;
    case Credit::Effects:
        lifetime.credit = Credit::Downwash;
        attrib::HandleRelease(&owner->effects);
        break;
    case Credit::Downwash:
        lifetime.credit = Credit::Vehicle;
        owner->downwash.Destroy();
        break;
    case Credit::Vehicle:
        lifetime.credit = Credit::None;
        DrawVehicleResources::Destroy(owner);
        break;
    case Credit::None:
        break;
    }
}

void DrawHeliResources::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<DrawHeliLifetime*>(payload);
    if (lifetime.credit != Credit::None) {
        // Decrement before releasing; a throwing release still unwinds the rest.
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
    }
}

void* DrawHeliResources::InitializeIncoming(void* storage, volatile unsigned* incoming) {
    auto* const owner = Held(static_cast<DrawHeliResources*>(storage));
    void* const parameters = Held(reinterpret_cast<void*>(*incoming));
    DrawHeliLifetime lifetime{owner, parameters, incoming};
    platform::RunWithRuntimeCleanup(Build, ReleaseRemaining, &lifetime);
    return owner;
}

// The AddTask hash occupies the actual incoming argument cell after base init.
__attribute__((naked)) void* NFS_THISCALL DrawHeliResources::Initialize(void*, void*) {
    asm volatile("pushl %%ebp; .cfi_def_cfa_offset 8; .cfi_offset %%ebp,-8;"
        "movl %%esp,%%ebp; .cfi_def_cfa_register %%ebp;"
        "leal 8(%%ebp),%%eax; pushl %%eax; pushl %%ecx;"
        "call %P[build]; addl $8,%%esp; leave; .cfi_restore %%ebp;"
        ".cfi_def_cfa %%esp,4; ret $4"
        : : [build] "i"(&InitializeIncoming) : "eax", "ecx", "edx", "memory", "cc");
}

void DrawHeliResources::Shutdown(void* payload) {
    auto& lifetime = *static_cast<DrawHeliLifetime*>(payload);
    auto* const owner = lifetime.owner;
    owner->InstallClassTables();
    void* const heldTask = Held(owner->task);
    lifetime.credit = Credit::Effects;
    auto* const object = reinterpret_cast<sim::SimObject*>(owner);
    object->RemoveTask(heldTask);
    object->CloseService(owner->service);
    // The wrapper releases effects, downwash, then vehicle on the normal path.
}

void NFS_THISCALL DrawHeliResources::Destroy(void* storage) {
    auto* const owner = Held(static_cast<DrawHeliResources*>(storage));
    DrawHeliLifetime lifetime{owner, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(Shutdown, ReleaseRemaining, &lifetime);
}

// Scalar pooled deletion keeps the by-value flags across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL DrawHeliResources::Delete(void* storage, unsigned flags) {
    DrawHeliResources::Destroy(storage);
    if ((flags & 1) != 0 && storage != nullptr)
        memory::FastMemFree(memory::kFastMem, storage, 0x10c, nullptr);
    return storage;
}
template <unsigned Offset>
void* NFS_THISCALL DeleteDrawHeliResourcesFromInterface(void* face, unsigned flags) {
    return DrawHeliResources::Delete(static_cast<char*>(face) - Offset, flags);
}

// Both fields are published by the +0x4c owner table. The +0x54 table
// reuses the same getters after adjusting ECX back by eight bytes.
struct DrawHeliOwnerFace;
struct DrawHeliModelFace;

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadDrawHeliOwnerByteF8(const DrawHeliOwnerFace*) {
    constexpr auto offset = offsetof(DrawHeliResources, unk_f8) - offsetof(DrawVehicleResources, ownerInterface);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

__attribute__((naked, noipa))
float NFS_THISCALL ReadDrawHeliOwnerWordFCAsFloat(const DrawHeliOwnerFace*) {
    constexpr auto offset = offsetof(DrawHeliResources, unk_fc) - offsetof(DrawVehicleResources, ownerInterface);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

template <class Reply, Reply (NFS_THISCALL* Read)(const DrawHeliOwnerFace*)>
__attribute__((naked, noipa))
Reply NFS_THISCALL ReadDrawHeliFromModel(const DrawHeliModelFace*) {
    constexpr auto adjust = offsetof(DrawVehicleResources, model) -
                            offsetof(DrawVehicleResources, ownerInterface);
    static_assert(adjust == 8);
    asm volatile("sub $%c[adjust],%%ecx\n\tjmp %P[read]"
        : : [adjust] "i"(adjust), [read] "i"(Read) : "ecx", "cc");
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006ba0b0, nfs::car::DrawHeliResources::Initialize);
NFS_DIAGNOSTIC_CODE(0x006ba0b0, nfs::car::DrawHeliResources::Initialize);
NFS_BIND_CODE(0x006b90d0, nfs::car::DrawHeliResources::Destroy);
NFS_DIAGNOSTIC_CODE(0x006b90d0, nfs::car::DrawHeliResources::Destroy);

NFS_BIND_CODE(0x006ba220, nfs::car::DrawHeliResources::Delete);
NFS_DIAGNOSTIC_CODE(0x006ba220, nfs::car::DrawHeliResources::Delete);

NFS_BIND_CODE(0x006b9200, nfs::car::DeleteDrawHeliResourcesFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006b9200, nfs::car::DeleteDrawHeliResourcesFromInterface<0x08u>);
NFS_BIND_CODE(0x006b9210, nfs::car::DeleteDrawHeliResourcesFromInterface<0x4cu>);
NFS_DIAGNOSTIC_CODE(0x006b9210, nfs::car::DeleteDrawHeliResourcesFromInterface<0x4cu>);
NFS_BIND_CODE(0x006b9220, nfs::car::DeleteDrawHeliResourcesFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x006b9220, nfs::car::DeleteDrawHeliResourcesFromInterface<0x54u>);
NFS_BIND_CODE(0x006b9250, nfs::car::DeleteDrawHeliResourcesFromInterface<0x60u>);
NFS_DIAGNOSTIC_CODE(0x006b9250, nfs::car::DeleteDrawHeliResourcesFromInterface<0x60u>);

NFS_BIND_CODE(0x006b9230, nfs::car::ReadDrawHeliFromModel<unsigned char, &nfs::car::ReadDrawHeliOwnerByteF8>);
NFS_DIAGNOSTIC_CODE(0x006b9230, nfs::car::ReadDrawHeliFromModel<unsigned char, &nfs::car::ReadDrawHeliOwnerByteF8>);
NFS_BIND_CODE(0x006b9240, nfs::car::ReadDrawHeliFromModel<float, &nfs::car::ReadDrawHeliOwnerWordFCAsFloat>);
NFS_DIAGNOSTIC_CODE(0x006b9240, nfs::car::ReadDrawHeliFromModel<float, &nfs::car::ReadDrawHeliOwnerWordFCAsFloat>);

NFS_BIND_CODE(0x006b91a0, nfs::car::ReadDrawHeliOwnerByteF8);
NFS_DIAGNOSTIC_CODE(0x006b91a0, nfs::car::ReadDrawHeliOwnerByteF8);

NFS_BIND_CODE(0x006b91d0, nfs::car::ReadDrawHeliOwnerWordFCAsFloat);
NFS_DIAGNOSTIC_CODE(0x006b91d0, nfs::car::ReadDrawHeliOwnerWordFCAsFloat);
