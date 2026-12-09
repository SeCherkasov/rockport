#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/render/geometry/render_pools.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "game/render/particles/emittergroup.h"
#include "game/render/particles/emittersystem.h"
#include "game/world/effects/world_effect_connection.h"
#include "game/sim/connection.h"
#include "game/attrib/instances/attrib.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL AdmitNode_50c7b0(void*, Collection*, unsigned);
}
namespace nfs::render {
void NFS_THISCALL Destroy_5094c0(void*);
}

namespace nfs::world {
namespace {
using attrib::Collection;
using attrib::CollectionHandle;

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00768570 -- nfs::attrib::HandleBind<Bind_768570>. Thiscall, three stack
// words, `ret 0xc`. Ours, hence CodeAt.
using BindFn = void NFS_THISCALL(attrib::CollectionHandle* handle, unsigned key,
                                 unsigned unknown_0c, void* unknown_00);

// 0x00452410 -- the class key behind a handle: the word at +0x00 of the
// collection's owner class, or nought when either link is missing. Thiscall,
// nothing on the stack, bare `ret`. Ours, as nfs::sweep25::DerefTwice_452410,
// hence CodeAt.
using ClassKeyFn = unsigned NFS_THISCALL(attrib::CollectionHandle* handle);

// 0x0050C7B0 -- nfs::attrib::AdmitNode_50c7b0. Thiscall on the object at
// 0x009166C0, two stack words, `ret 0x8`. Ours, hence CodeAt.
using AdmitFn = void* NFS_THISCALL(void* registry, attrib::Collection* group,
                                   unsigned flags);

// 0x00503C50 -- nfs::render::ClearFlags_503c50. Thiscall, nothing on the
// stack, bare `ret`. Ours, hence CodeAt.

constexpr auto kVtable = NFS_DATA_LOCATION(worldEffectDispatch);
constexpr unsigned kCompletionCallback = 0x00768b70u;

// The four keys the body tests, by the names data/hash_names.txt gives them.
constexpr unsigned kPVehicle = 0x4a97ec8fu;
constexpr unsigned kSmackable = 0xce70d7dbu;
constexpr unsigned kSimSurface = 0xfb111fefu;
constexpr unsigned kEmitterGroup = 0xaba86e60u;

}  // namespace

struct WorldEffectConnection::Construction {
    WorldEffectConnection* connection;
    const void* const volatile& source;
    void* const volatile& description;
    volatile int stage = -1;
    attrib::CollectionHandle first;
    attrib::CollectionHandle second;
};

struct WorldEffectConnection::Destruction {
    WorldEffectConnection* connection;
    volatile int stage = -1;
};

void WorldEffectConnection::ConstructMembers(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    auto* const world_effect_conn = operation.connection;
    void* const self = world_effect_conn;
    const void* const seed = operation.source;
    ::nfs::sim::SimConnection::Initialize(self, seed);
    void* const description = operation.description;
    world_effect_conn->table = NFS_LOCATION_ADDRESS(kVtable);
    const unsigned collectionKey = At<unsigned>(description, 0x04);
    operation.stage = 0;

    ::nfs::CodeAt<BindFn>(0x00768570u)(
        reinterpret_cast<CollectionHandle*>(
            static_cast<unsigned char*>(self) + 0x18),
        collectionKey, 0, nullptr);

    const unsigned id = At<unsigned>(description, 0x08);
    operation.stage = 1;
    world_effect_conn->reference.InitializeDirect(id);

    world_effect_conn->serviceUnavailable = 0;
    world_effect_conn->soundUnavailable = 0;
    At<unsigned>(self, 0x44) = 0;
    world_effect_conn->soundFlags = At<unsigned>(description, 0x14);

    Collection* const firstCollection = At<Collection*>(description, 0x0c);
    operation.stage = 2;
    operation.first.Initialize(firstCollection, 0, nullptr);
    operation.stage = 3;
    const unsigned first_class =
        ::nfs::CodeAt<ClassKeyFn>(0x00452410u)(&operation.first);

    unsigned flags = 0;
    if (first_class == kPVehicle) {
        flags = 0x10000000u;
    } else if (first_class == kSmackable) {
        flags = 0x20000000u;
    }

    operation.second.Initialize(At<Collection*>(description, 0x10), 0, nullptr);
    operation.stage = 4;
    const unsigned second_class =
        ::nfs::CodeAt<ClassKeyFn>(0x00452410u)(&operation.second);

    if (second_class == kSimSurface) {
        flags |= 0x01000000u;
    } else {
        flags |= 0x02000000u;
    }

    // The tail append at 0x00786B8F.
    world_effect_conn->LinkAtTail();

    void* reference = attrib::GetValuePtr(
        static_cast<unsigned char*>(self) + 0x18, kEmitterGroup, 0);
    if (reference == nullptr) {
        reference = attrib::DefaultValuePtr(0xc);
    }
    Collection* const group =
        static_cast<attrib::CollectionRef*>(reference)->Resolve();

    world_effect_conn->emitter = nullptr;
    if (group != nullptr) {
        flags |= 0x00800000u;
        void* const admitted = ::nfs::Named<AdmitFn>(&::nfs::attrib::AdmitNode_50c7b0)(
            &render::EmitterSystem::Current(), group, flags);
        world_effect_conn->emitter = admitted;
        if (admitted != nullptr) {
            render::EmitterGroup::SetCompletionCallback(
                static_cast<render::EmitterGroup*>(admitted), self, CodeAddress(kCompletionCallback));
            reinterpret_cast<::nfs::render::EmitterGroup*>(world_effect_conn->emitter)->DisableEmission();
        }
    }

    operation.stage = 3;
    operation.second.Release();
    operation.stage = 2;
    operation.first.Release();
    operation.stage = -1;
}

void WorldEffectConnection::ReleaseConstructionCredit(void* payload) {
    auto& operation = *static_cast<Construction*>(payload);
    const int stage = operation.stage;
    operation.stage = stage - 1;
    switch (stage) {
    case 4: operation.second.Release(); break;
    case 3: operation.first.Release(); break;
    case 2: operation.connection->reference.Destroy(); break;
    case 1: operation.connection->attributes.Release(); break;
    case 0: reinterpret_cast<sim::SimConnection*>(operation.connection)->Destroy(); break;
    }
}

void WorldEffectConnection::UnwindConstruction(void* payload) {
    if (static_cast<Construction*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit, UnwindConstruction, payload);
}

WorldEffectConnection* WorldEffectConnection::Initialize(void* storage,
        const void* source, void* description) {
    return InitializeArguments(storage, source, description);
}

WorldEffectConnection* WorldEffectConnection::InitializeArguments(void* storage,
        const void* const volatile& source, void* const volatile& description) {
    Construction operation{static_cast<WorldEffectConnection*>(storage), source, description};
    platform::RunWithRuntimeCleanup(ConstructMembers, UnwindConstruction, &operation);
    return static_cast<WorldEffectConnection*>(storage);
}

void WorldEffectConnection::DestroyMembers(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    auto* const connection = operation.connection;
    connection->table = NFS_LOCATION_ADDRESS(kVtable);
    void* const emitter = connection->emitter;
    operation.stage = 2;
    if (emitter != nullptr) {
        reinterpret_cast<::nfs::render::EmitterGroup*>(emitter)->ClearCompletionCallback();
        void* const held = connection->emitter;
        if (held != nullptr) {
            render::Destroy_5094c0(held);
            using Free = void(void*, void*);
            CodeAt<Free>(0x00463ca0u)(Global<void*>(::nfs::render::kEmitterGroupPool.Address()), held);
        }
    }
    void* const sound = connection->sound;
    if (sound != nullptr) {
        using Release = void NFS_THISCALL(void*);
        At<Release*>(*static_cast<void**>(sound), 4u)(sound);
        connection->sound = nullptr;
    }
    void* const next = connection->next;
    void* const previous = connection->previous;
    At<void*>(previous, 0u) = next;
    At<void*>(next, 4u) = previous;
    void* const cachedRecord = connection->reference.record;
    operation.stage = 1;
    connection->reference.DestroyWithCachedRecord(cachedRecord);
    operation.stage = 0;
    connection->attributes.Release();
    operation.stage = -1;
    reinterpret_cast<sim::SimConnection*>(connection)->Destroy();
}

void WorldEffectConnection::ReleaseDestructionCredit(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    const int stage = operation.stage;
    operation.stage = stage - 1;
    switch (stage) {
    case 2: operation.connection->reference.Destroy(); break;
    case 1: operation.connection->attributes.Release(); break;
    case 0: reinterpret_cast<sim::SimConnection*>(operation.connection)->Destroy(); break;
    }
}

void WorldEffectConnection::UnwindDestruction(void* payload) {
    if (static_cast<Destruction*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, UnwindDestruction, payload);
}

void WorldEffectConnection::Destroy() {
    Destruction operation{this};
    platform::RunWithRuntimeCleanup(DestroyMembers, UnwindDestruction, &operation);
}

struct WorldEffectConnectionEntries {
    static void* Initialize(void* storage, const void* const volatile& source,
                            void* const volatile& description) {
        return WorldEffectConnection::InitializeArguments(storage, source, description);
    }
};

void NFS_THISCALL Destroy_783250(void* self) {
    static_cast<WorldEffectConnection*>(self)->Destroy();
}
}  // namespace nfs::world

namespace nfs::attrib {
// Keep both original argument cells: the description is loaded after base initialization.
__attribute__((naked)) void* NFS_THISCALL ConstructEmitterBinding_786a90(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea 8(%%esp),%%edx\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tret $8"
                 :: "i"(&world::WorldEffectConnectionEntries::Initialize));
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00786a90, nfs::attrib::ConstructEmitterBinding_786a90);
NFS_DIAGNOSTIC_CODE(0x00786a90, nfs::attrib::ConstructEmitterBinding_786a90);
NFS_BIND_CODE(0x00783250, nfs::world::Destroy_783250);
NFS_DIAGNOSTIC_CODE(0x00783250, nfs::world::Destroy_783250);
NFS_BIND_CODE(0x00785050, nfs::memory::FastMemObjectLifetime<nfs::world::WorldEffectConnection>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00785050, nfs::memory::FastMemObjectLifetime<nfs::world::WorldEffectConnection>::DeleteEntry);
