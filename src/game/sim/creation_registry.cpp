#include "game/sim/original_data/owned_record_names.h"
#include "game/sim/activity_type_names.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/audio/original_data/low_rdata.h"
#include "game/sim/activity_names.h"
#include "game/ai/actions/activity_names.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "game/sim/creation_factory_storage.h"
#include "game/init/world_load_names.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/hash.h"
#include "game/ai/legacy/class_008921c4.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/car/physics/explosion_physics_object.h"
#include "game/car/physics/smackable_physics_object.h"
#include "game/car/vehicles/pvehicle.h"
#include "core/original_data/shared/objects.h"
#include "game/init/original_data/objects.h"
#include "game/message/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
typedef unsigned ArgumentWord __attribute__((may_alias));
}  // namespace

struct CreationRegistryStartup {
    template<auto& Storage, unsigned ComparisonAddress>
    static CreationRegistry::Entry& FactoryEntry() {
        if constexpr (requires { Storage.entry; }) {
            return Storage.entry;
        } else {
            return Storage;
        }
    }

    template<auto HeadLocation, auto& Storage, unsigned ComparisonAddress,
             auto NameLocation, auto Factory>
    static void Register() {
        auto& entry = FactoryEntry<Storage, ComparisonAddress>();
        auto& head = Global<CreationRegistry::Entry*>(HeadLocation.Address());

        // Hash publication precedes reading the old head.
        entry.key = Named<decltype(HashString)>(&HashString)(
            reinterpret_cast<const char*>(NameLocation.Address()));
        auto* const previous = head;
        if constexpr (__is_same(decltype(Factory), unsigned)) {
            entry.callback = CodeAddress(Factory);
        } else {
            entry.callback = reinterpret_cast<unsigned>(Factory);
        }
        entry.next = previous;
        head = &entry;
    }
};

CreationRegistry::Entry* CreationRegistry::Find(Entry* entry, unsigned key) {
    while (entry != nullptr) {
        if (entry->key == key) return entry;
        entry = entry->next;
    }
    return nullptr;
}

CreationRegistry::Entry* CreationRegistry::Prepare(
    Entry* first, volatile unsigned* arguments, volatile unsigned* packet) {
    static_assert(sizeof(Entry) == 12);
    static_assert(__builtin_offsetof(Entry, callback) == 4);
    static_assert(__builtin_offsetof(Entry, next) == 8);
    if (first == nullptr) return nullptr;
    auto* const cells = reinterpret_cast<volatile ArgumentWord*>(arguments);
    const unsigned key = cells[0];
    Entry* const entry = Find(first, key);
    if (entry == nullptr) return nullptr;

    const unsigned firstWord = cells[1];
    packet[0] = firstWord;
    __asm__ volatile("" : : : "memory");
    const unsigned secondWord = cells[2];
    packet[1] = secondWord;
    __asm__ volatile("" : : : "memory");
    const unsigned thirdWord = cells[3];
    packet[2] = thirdWord;
    return entry;
}

CreationRegistry::Entry* CreationRegistry::PrepareObject(
    volatile unsigned* arguments, volatile unsigned* packet) {
    Entry* const first = Global<Entry*>(NFS_AT(bss_0092C66C));
    return Prepare(first, arguments, packet);
}

CreationRegistry::Entry* CreationRegistry::PrepareActivity(
    volatile unsigned* arguments, volatile unsigned* packet) {
    Entry* const first = Global<Entry*>(NFS_AT(bss_0092C668));
    return Prepare(first, arguments, packet);
}

void* CreationRegistry::CreateObject(unsigned, unsigned, unsigned, const void*) {
    // Reserve the native packet at S-16 before any helper stack writes, so
    // packet+12 is the untouched incoming S-4. ECX also names that packet.
    asm volatile("lea 4(%%esp),%%eax\n\tsub $16,%%esp\n\t"
        "mov %%esp,%%edx\n\tpush %%edx\n\tpush %%eax\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "mov %%esp,%%ecx\n\tcall *4(%%eax)\n\t"
        "1: lea 16(%%esp),%%esp\n\tret"
        :: "i"(&CreationRegistry::PrepareObject) : "memory");
}

void* CreationRegistry::CreateActivity(unsigned, unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $16,%%esp\n\t"
        "mov %%esp,%%edx\n\tpush %%edx\n\tpush %%eax\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "mov %%esp,%%ecx\n\tcall *4(%%eax)\n\t"
        "1: lea 16(%%esp),%%esp\n\tret"
        :: "i"(&CreationRegistry::PrepareActivity) : "memory");
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x0041cb10, nfs::sim::CreationRegistry::CreateObject);
NFS_DIAGNOSTIC_CODE(0x0041cb10, nfs::sim::CreationRegistry::CreateObject);
NFS_BIND_CODE(0x0041cb50, nfs::sim::CreationRegistry::CreateActivity);
NFS_DIAGNOSTIC_CODE(0x0041cb50, nfs::sim::CreationRegistry::CreateActivity);

// AITrafficManager
NFS_BIND_CODE(0x00883c80, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiTrafficManagerFactoryEntry, 0x0090d718u, ::nfs::ai::dispatch::kTrafficManagerFactoryName,
    0x00441be0u>);
NFS_DIAGNOSTIC_CODE(0x00883c80, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiTrafficManagerFactoryEntry, 0x0090d718u, ::nfs::ai::dispatch::kTrafficManagerFactoryName,
    0x00441be0u>);
// AIPursuit
NFS_BIND_CODE(0x00883cc0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiPursuitFactoryEntry, 0x0090d8b0u, NFS_COPY_LOCATION(aiPursuitActivityName),
    &nfs::ai::AIPursuit::Create>);
NFS_DIAGNOSTIC_CODE(0x00883cc0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiPursuitFactoryEntry, 0x0090d8b0u, NFS_COPY_LOCATION(aiPursuitActivityName),
    &nfs::ai::AIPursuit::Create>);
// AIRoadBlock
NFS_BIND_CODE(0x00883d00, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiRoadBlockFactoryEntry, 0x0090d79cu, NFS_COPY_LOCATION(rdata_00892ECC),
    &nfs::ai::Class_008921C4::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x00883d00, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiRoadBlockFactoryEntry, 0x0090d79cu, NFS_COPY_LOCATION(rdata_00892ECC),
    &nfs::ai::Class_008921C4::CreateEntry>);
// AICopManager
NFS_BIND_CODE(0x00883d40, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiCopManagerFactoryEntry, 0x0090d8bcu, NFS_COPY_LOCATION(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name)),
    0x0043cd20u>);
NFS_DIAGNOSTIC_CODE(0x00883d40, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::aiCopManagerFactoryEntry, 0x0090d8bcu, NFS_COPY_LOCATION(copManagerActivityLabel, offsetof(::nfs::copy::CopManagerActivityLabel, name)),
    0x0043cd20u>);
// AvoidableManager
NFS_BIND_CODE(0x00883d80, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::avoidableManagerFactoryEntry, 0x0090d8ccu, NFS_COPY_LOCATION(avoidableManagerActivityName),
    0x004066d0u>);
NFS_DIAGNOSTIC_CODE(0x00883d80, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::avoidableManagerFactoryEntry, 0x0090d8ccu, NFS_COPY_LOCATION(avoidableManagerActivityName),
    0x004066d0u>);
// Gps
NFS_BIND_CODE(0x008847e0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::gpsFactoryEntry, 0x0090d848u, nfs::sim::activity_names::Gps,
    0x00424380u>);
NFS_DIAGNOSTIC_CODE(0x008847e0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::gpsFactoryEntry, 0x0090d848u, nfs::sim::activity_names::Gps,
    0x00424380u>);
// NISListenerActivity
NFS_BIND_CODE(0x008848f0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::nisListenerActivityFactoryEntry, 0x0090dab0u, nfs::sim::activity_names::NisListener,
    0x00450570u>);
NFS_DIAGNOSTIC_CODE(0x008848f0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::nisListenerActivityFactoryEntry, 0x0090dab0u, nfs::sim::activity_names::NisListener,
    0x00450570u>);
// Explosion
NFS_BIND_CODE(0x00887310, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::explosionFactoryEntry, 0x0092c640u, NFS_COPY_LOCATION(rdata_008A7C90),
    &nfs::car::ExplosionPhysicsObject::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x00887310, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::explosionFactoryEntry, 0x0092c640u, NFS_COPY_LOCATION(rdata_008A7C90),
    &nfs::car::ExplosionPhysicsObject::CreateEntry>);
// PVehicle
NFS_BIND_CODE(0x008875b0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::pVehicleFactoryEntry, 0x0092c530u, NFS_COPY_LOCATION(pVehicleFactoryName),
    &nfs::car::PVehicle::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x008875b0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::pVehicleFactoryEntry, 0x0092c530u, NFS_COPY_LOCATION(pVehicleFactoryName),
    &nfs::car::PVehicle::CreateEntry>);
// Smackable
NFS_BIND_CODE(0x00887890, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::smackableFactoryEntry, 0x0092c5acu, NFS_COPY_LOCATION(smackableFactoryName),
    &nfs::car::SmackablePhysicsObject::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x00887890, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C66C),
    nfs::sim::smackableFactoryEntry, 0x0092c5acu, NFS_COPY_LOCATION(smackableFactoryName),
    &nfs::car::SmackablePhysicsObject::CreateEntry>);
// QuickGame
NFS_BIND_CODE(0x00888ff0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::quickGameFactoryEntry, 0x00988e44u, nfs::init::world_load_names::QuickGame,
    0x006f9a80u>);
NFS_DIAGNOSTIC_CODE(0x00888ff0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::quickGameFactoryEntry, 0x00988e44u, nfs::init::world_load_names::QuickGame,
    0x006f9a80u>);
// CareerGame
NFS_BIND_CODE(0x00889030, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::careerGameFactoryEntry, 0x00988e2cu, nfs::init::world_load_names::CareerGame,
    0x006faec0u>);
NFS_DIAGNOSTIC_CODE(0x00889030, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::careerGameFactoryEntry, 0x00988e2cu, nfs::init::world_load_names::CareerGame,
    0x006faec0u>);
// OnlineGame
NFS_BIND_CODE(0x00889070, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::onlineGameFactoryEntry, 0x00988e20u, nfs::init::world_load_names::OnlineGame,
    0x006f9e10u>);
NFS_DIAGNOSTIC_CODE(0x00889070, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::onlineGameFactoryEntry, 0x00988e20u, nfs::init::world_load_names::OnlineGame,
    0x006f9e10u>);
// NISActivity
NFS_BIND_CODE(0x008891b0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::nisActivityFactoryEntry, 0x00988e50u, NFS_COPY_LOCATION(rdata_00893AD0),
    0x006fd620u>);
NFS_DIAGNOSTIC_CODE(0x008891b0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::nisActivityFactoryEntry, 0x00988e50u, NFS_COPY_LOCATION(rdata_00893AD0),
    0x006fd620u>);
// GameplayActivity
NFS_BIND_CODE(0x008891f0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::gameplayActivityFactoryEntry, 0x00988e68u, NFS_COPY_LOCATION(gameplayActivityName),
    0x006f9fd0u>);
NFS_DIAGNOSTIC_CODE(0x008891f0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::gameplayActivityFactoryEntry, 0x00988e68u, NFS_COPY_LOCATION(gameplayActivityName),
    0x006f9fd0u>);
// SoundAI
NFS_BIND_CODE(0x00889c50, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::soundAIFactoryEntry, 0x009926e8u, NFS_COPY_LOCATION(soundAIFactoryName),
    0x007207c0u>);
NFS_DIAGNOSTIC_CODE(0x00889c50, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::soundAIFactoryEntry, 0x009926e8u, NFS_COPY_LOCATION(soundAIFactoryName),
    0x007207c0u>);
// PathFinder
NFS_BIND_CODE(0x0088d5c0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::pathFinderFactoryEntry, 0x009b3954u, NFS_COPY_LOCATION(pathFinderActivityName),
    0x00773ec0u>);
NFS_DIAGNOSTIC_CODE(0x0088d5c0, nfs::sim::CreationRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_0092C668),
    nfs::sim::pathFinderFactoryEntry, 0x009b3954u, NFS_COPY_LOCATION(pathFinderActivityName),
    0x00773ec0u>);
