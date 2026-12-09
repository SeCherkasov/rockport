#include "game/sim/cinematic_storage.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/message/events/nis_visual_state.h"
#include "game/nis/sequence_names.h"
#include "game/audio/nis/nis_sound_service.h"
#include "game/nis/nisactivity.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "game/message/events/hermes_handler.h"
#include "platform/runtime_cleanup.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/numeric_primitives.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::audio { void* NFS_THISCALL Construct_6253d0(void*, void*, unsigned); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::message { unsigned* MNISComplete__GetKind(unsigned*); }
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
void* NFS_THISCALL SortedRemoveValue8(void*, const void*);
}
namespace nfs::str { int Format(char*, const char*, ...); unsigned Hash(const char*); }

namespace nfs::nis {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Release = void NFS_THISCALL(void*);
using Drop = void NFS_THISCALL(void*, unsigned);
using Lookup = void* NFS_THISCALL(void*, unsigned);
using Remove = void* NFS_THISCALL(void*, const void*);
using Format = int(char*, const char*, ...);
using Hash = unsigned(const char*);
using AllocateEvent = void*(unsigned);
using SoundEvent = void* NFS_THISCALL(void*, void*, unsigned);
using EndEvent = void* NFS_THISCALL(void*, const void*);
using MessageKind = unsigned*(unsigned*);
using Dispatch = void NFS_THISCALL(void*, unsigned);
using AccountBlock = void(void*, unsigned);

struct __attribute__((may_alias)) Observer {
    unsigned char unknown00[0x14];
    Observer* volatile next;
    unsigned volatile flags;
    unsigned unknown1c;
    void* volatile token;
};
struct __attribute__((may_alias)) CarInterface {
    void** volatile table;
    void* volatile interfaces;
};
void** Table(void* object) { return *reinterpret_cast<void** volatile*>(object); }
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
unsigned BaseTable() { return ::nfs::shared::BaseInterfaceTableAddress(); }
void* Adjusted(NISActivity* object, unsigned offset, bool nullable) {
    const unsigned address = Opaque(reinterpret_cast<unsigned>(object));
    return reinterpret_cast<void*>(nullable && address == 0u ? 0u : address + offset);
}
}  // namespace

void NISActivity::ReleaseCredit(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const object = lifetime.object;
    const int stage = lifetime.stage;
    lifetime.stage = stage >= 6 ? 5 : stage - 1;
    switch (stage) {
    case 7: CodeAt<AccountBlock>(0x00627420u)(lifetime.event, 0xcu); break;
    case 6: CodeAt<AccountBlock>(0x00627420u)(lifetime.event, 0x10u); break;
    case 5: reinterpret_cast<NISCarTree*>(Adjusted(object, 0x3acu, false))->Destroy(); break;
    case 4: reinterpret_cast<message::ActionQueue*>(Adjusted(object, 0x68u, false))->Destroy(); break;
    case 3: reinterpret_cast<sim::VehicleCacheInterface*>(Adjusted(object, 0x58u, !lifetime.constructing))->Release(); break;
    case 2: reinterpret_cast<sim::SequencerContextInterface*>(Adjusted(object, 0x50u, !lifetime.constructing))->Release(); break;
    case 1: reinterpret_cast<sim::CinematicInterface*>(Adjusted(object, 0x48u, !lifetime.constructing))->Release(); break;
    case 0: object->activity.Destroy(); break;
    }
}
void NISActivity::ReleaseRemaining(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
    }
}

void NISActivity::RemoveNamedCars() {
    for (int index = 1; index <= 8; ++index) {
        char name[0x10];
        Named<Format>(&str::Format)(name, nis::kNumberedActorNames->copFormat, index);
        const unsigned key = Named<Hash>(&nfs::HashString)(name);
        unsigned foundWord = 0;
        cars.Find(&foundWord, &key);
        auto* const found = reinterpret_cast<NISCarNode*>(foundWord);
        if (found == cars.head) continue;
        void* const car = static_cast<NISCarNode*>(found)->cell->held;
        if (car == nullptr) continue;
        RemoveCar(car);
        void* const owned = Named<Lookup>(&stl::SortedFindValue8)(
            static_cast<CarInterface*>(car)->interfaces, CodeAddress(0x00402830u));
        if (owned != nullptr) reinterpret_cast<Release*>(Table(owned)[2])(owned);
    }
}
void NISActivity::ReleaseCarCells() {
    auto* const initialHead = cars.head;
    auto* node = initialHead->left;
    // The sentinel can change during the callbacks; every tail test is fresh.
    if (node != initialHead) do {
        auto* const cell = node->cell;
        void* const held = cell->held;
        if (held != nullptr) reinterpret_cast<Drop*>(Table(held)[48])(held, 0u);
        if (cell->held != nullptr) cell->held = nullptr;
        memory::FastMem::Global().Free(cell, 8u, nullptr);
        if (node->isNil != 0u) continue;
        auto* step = node->right;
        if (step->isNil == 0u) {
            node = step;
            for (auto* next = node->left; next->isNil == 0u; next = node->left) node = next;
            continue;
        }
        step = node->parent;
        while (step->isNil == 0u && node == step->right) {
            node = step;
            step = step->parent;
        }
        node = step;
    } while (node != cars.head);
    cars.ClearNodes();
}
void NISActivity::DestroyMembers(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto& object = *lifetime.object;
    PublishTables(object);
    const unsigned handler = object.handler;
    lifetime.stage = 5;
    message::Unsubscribe(handler);
    void* const token = object.task;
    if (token != nullptr) {
        const unsigned count = object.activity.object.taskCount;
        object.activity.object.taskCount = count - 1u;
        auto* entry = Global<Observer* volatile>(NFS_AT(bss_009885D0));
        while (entry != nullptr && entry->token != token) entry = entry->next;
        // The native exhausted walk still performs this store through null.
        static_cast<Observer*>(Opaque(entry))->flags |= 0x10u;
    }
    object.Unload();
    audio::NISSoundService::FinishSequence(Global<void* volatile>(NFS_AT(bss_00911FA8)));
    const unsigned sceneHash = Named<Hash>(&str::Hash)(Text(NFS_AT(rdata_008B0D50)));
    if (sceneHash == object.loadedScene) audio::SoundChannelFlags::Apply(0u, 8, Text(NFS_AT(rdata_008B0D44)));
    object.RemoveNamedCars();
    object.ReleaseCarCells();
    void* const scene = object.scene;
    if (scene != nullptr) {
        reinterpret_cast<Drop*>(Table(scene)[13])(scene, 1u);
        object.scene = nullptr;
    }
    Global<unsigned volatile>(::nfs::message::NisDoorSelectionAddress()) = 0xffffffffu;
    lifetime.event = Named<AllocateEvent>(&memory::BumpAllocate)(0x10u);
    lifetime.stage = 6;
    void* const state = lifetime.event;
    if (state != nullptr) Named<SoundEvent>(&audio::Construct_6253d0)(state, reinterpret_cast<void*>(4u), 0u);
    const unsigned char endingEnabled = *reinterpret_cast<volatile unsigned char*>(&object.field_3f9);
    lifetime.stage = 5;
    if (endingEnabled != 0u) {
        lifetime.event = Named<AllocateEvent>(&memory::BumpAllocate)(0xcu);
        lifetime.stage = 7;
        void* const event = lifetime.event;
        if (event != nullptr) CodeAt<EndEvent>(0x0062f420u)(event, &object.field_3e9);
    } else {
        unsigned kind = 0u;
        Named<MessageKind>(&message::MNISComplete__GetKind)(&kind);
        unsigned packet[5] = {kind, 0u, 0x14u, 0u, 0u};
        CodeAt<Dispatch>(0x00654af0u)(packet, 0x20d60dbfu);
    }
    // Erase inputs are read while the tree credit is still armed.
    unsigned out = 0u;
    auto* const sentinel = object.cars.head;
    auto* const first = sentinel->left;
    lifetime.stage = 4;
    object.cars.RemoveRange(&out, first, sentinel);
    auto* const head = object.cars.head;
    if (head != nullptr) memory::FastMem::Global().Free(head, 0x18u, nullptr);
    object.cars.head = nullptr;
    object.cars.count = 0u;
    lifetime.stage = 3;
    object.actions.Destroy();
    lifetime.stage = 2;
    object.vehicleCache.table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    sim::VehicleCacheInterface::ReleaseMembership(object.vehicleCache.MembershipToken());
    object.vehicleCache.table = BaseTable();
    void* const cacheRegistry = object.vehicleCache.registry;
    Named<Remove>(&stl::SortedRemoveValue8)(cacheRegistry, &object.vehicleCache);
    object.secondInterface.table = BaseTable();
    void* const secondRegistry = object.secondInterface.registry;
    lifetime.stage = 1;
    Named<Remove>(&stl::SortedRemoveValue8)(secondRegistry, &object.secondInterface);
    Global<void* volatile>(::nfs::sim::CinematicDirectorAddress()) = nullptr;
    object.firstInterface.table = BaseTable();
    void* const firstRegistry = object.firstInterface.registry;
    lifetime.stage = 0;
    Named<Remove>(&stl::SortedRemoveValue8)(firstRegistry, &object.firstInterface);
    lifetime.stage = -1;
    object.activity.Destroy();
}
void NISActivity::Destroy() {
    Lifetime lifetime{this, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(DestroyMembers, ReleaseRemaining, &lifetime);
}
NISActivity* NISActivity::Delete(unsigned flags) { return DeleteArgument(flags); }
NISActivity* NISActivity::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    const auto lowFlags = *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0u) {
        void* const block = Opaque(static_cast<void*>(this));
        if (block != nullptr) memory::FastMem::Global().Free(block, 0x410u, nullptr);
    }
    return this;
}
}  // namespace nfs::nis
