#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/sim/service_factory_registry.h"
#include "game/sim/packet_dispatch.h"

#include <cstddef>
#include <type_traits>

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/copy.h"
#include "core/original_data/location.h"
#include "core/hash.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/audio/connections/car_sound_connection.h"
#include "game/audio/connections/heli_sound_connection.h"
#include "game/world/effects/one_shot_world_effect.h"
#include "game/audio/original_data/objects.h"
#include "game/net/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/sim/original_data/objects.h"
#include "game/world/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
template<class T> T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}
typedef unsigned ArgumentWord __attribute__((may_alias));
using DescribeKind = void NFS_THISCALL(const void*, volatile unsigned*);
struct __attribute__((may_alias)) DescriptionPrefix {
    DescribeKind* volatile* volatile table;
};
}  // namespace

struct __attribute__((may_alias)) ServiceFactoryRegistry::FactoryRecord {
    unsigned volatile key;
    unsigned volatile callback;
    FactoryRecord* volatile next;
};

struct ServiceFactoryRegistryStartup {
    using Record = ServiceFactoryRegistry::FactoryRecord;

    template<auto HeadLocation, auto NodeLocation, auto NameLocation, auto Factory>
    static void Register() {
        auto* const node = reinterpret_cast<ServiceFactoryRegistry::FactoryRecord*>(NodeLocation.Address());
        auto& head = Global<ServiceFactoryRegistry::FactoryRecord*>(HeadLocation.Address());

        // Hash publication precedes reading the old head.
        node->key = Named<decltype(HashString)>(&HashString)(
            reinterpret_cast<const char*>(NameLocation.Address()));
        auto* const previous = head;
        if constexpr (__is_same(decltype(Factory), unsigned)) {
            node->callback = CodeAddress(Factory);
        } else {
            node->callback = reinterpret_cast<unsigned>(Factory);
        }
        node->next = previous;
        head = node;
    }
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace {
struct ExtendedServiceFactoryStorage {
    ServiceFactoryRegistryStartup::Record record;
    unsigned char reserved[4];
};
static_assert(offsetof(ExtendedServiceFactoryStorage, record) == 0);
static_assert(sizeof(ExtendedServiceFactoryStorage) == 0x10);

template<unsigned Address>
using ServiceFactoryStorage = std::conditional_t<
    Address == 0x009B0C80u || Address == 0x009B2698u,
    ExtendedServiceFactoryStorage, ServiceFactoryRegistryStartup::Record>;
}

// The startup callback publishes complete linked-list nodes. Keep each node
// in a single subsection; the original field labels still name its members.
#define NFS_DEFINE_REGISTRY_RECORD(section, prefix, base, callback, next) \
    NFS_COPY_##section(0x##base) constinit ServiceFactoryStorage<0x##base> \
        NFS_COPY_NAME(serviceFactoryRecord_##base){}; \
    NFS_COPY_ALIAS(prefix##_##base, serviceFactoryRecord_##base, 0x00); \
    NFS_COPY_ALIAS(prefix##_##callback, serviceFactoryRecord_##base, 0x04); \
    NFS_COPY_ALIAS(prefix##_##next, serviceFactoryRecord_##base, 0x08)

NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009123C0, 009123C4, 009123C8);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00913BD8, 00913BDC, 00913BE0);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00988E94, 00988E98, 00988E9C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00988EA0, 00988EA4, 00988EA8);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00988EAC, 00988EB0, 00988EB4);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B0C30, 009B0C34, 009B0C38);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B0C80, 009B0C84, 009B0C88);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B2698, 009B269C, 009B26A0);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B2ADC, 009B2AE0, 009B2AE4);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B3A1C, 009B3A20, 009B3A24);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B3A28, 009B3A2C, 009B3A30);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B3A34, 009B3A38, 009B3A3C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009B3A5C, 009B3A60, 009B3A64);

#undef NFS_DEFINE_REGISTRY_RECORD
#endif

struct ServiceFactoryRegistry::PostedRequest {
    unsigned volatile owner;
    unsigned volatile description;
    unsigned volatile hash;
};

ServiceFactoryRegistry::FactoryRecord* ServiceFactoryRegistry::Find(
        FactoryRecord* record, unsigned key) {
    static_assert(sizeof(FactoryRecord) == 12);
    static_assert(__builtin_offsetof(FactoryRecord, callback) == 4);
    static_assert(__builtin_offsetof(FactoryRecord, next) == 8);
    while (record != nullptr) {
        if (record->key == key) return record;
        record = record->next;
    }
    return nullptr;
}

ServiceFactoryRegistry::FactoryRecord* ServiceFactoryRegistry::PrepareCreation(
        volatile unsigned* arguments, volatile unsigned* packet) {
    FactoryRecord* const first = static_cast<FactoryRecord*>(NFS_OBJ(bss_00988EC4));
    if (first == nullptr) return nullptr;
    auto* const cells = reinterpret_cast<volatile ArgumentWord*>(arguments);
    const unsigned key = cells[0];
    FactoryRecord* const factory = Find(first, key);
    if (factory == nullptr) return nullptr;

    // These are ordered raw transfers from the borrowed incoming cells. The
    // fourth outgoing word belongs to the front's frame and remains untouched.
    const unsigned firstWord = cells[1];
    packet[0] = firstWord;
    const unsigned secondWord = cells[2];
    packet[1] = secondWord;
    const unsigned thirdWord = cells[3];
    packet[2] = thirdWord;
    return factory;
}

void* ServiceFactoryRegistry::MakeByKey(unsigned, unsigned, unsigned, unsigned) {
    // Keep the native outgoing packet at entry ESP-16. In particular its last
    // word is the untouched physical cell at entry ESP-4, not an invented value.
    // The callback is fetched only after the three packet stores and remains a
    // cdecl call with sixteen bytes by value.
    asm volatile("lea 4(%%esp),%%eax\n\tsub $16,%%esp\n\t"
        "mov %%esp,%%edx\n\tpush %%edx\n\tpush %%eax\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\ttest %%eax,%%eax\n\tjz 1f\n\t"
        "call *4(%%eax)\n\t1: lea 16(%%esp),%%esp\n\tret"
        :: "i"(&ServiceFactoryRegistry::PrepareCreation) : "memory");
}

void* ServiceFactoryRegistry::PostArguments(volatile unsigned* arguments) {
    static_assert(sizeof(PostedRequest) == 12);
    auto* const cells = reinterpret_cast<volatile ArgumentWord*>(arguments);
    const unsigned hash = cells[0];
    const unsigned owner = cells[1];
    const unsigned description = cells[2];

    PostedRequest request;
    request.hash = hash;
    request.owner = owner;
    auto* const table = reinterpret_cast<volatile DescriptionPrefix*>(description)->table;
    request.description = description;
    table[0](reinterpret_cast<const void*>(description), &cells[1]);

    // The description writes its key into the actual incoming owner cell. The
    // packet retains the owner captured before that callback; the list and key
    // are loaded afterwards, with no key read when the list is empty.
    FactoryRecord* const first = static_cast<FactoryRecord*>(NFS_OBJ(bss_00988EC0));
    if (first == nullptr) return nullptr;
    const unsigned key = cells[1];
    FactoryRecord* const factory = Find(first, key);
    if (factory == nullptr) return nullptr;
    using PostFactory = void*(PostedRequest*);
    auto* const create = reinterpret_cast<PostFactory*>(factory->callback);
    return create(&request);
}

void* ServiceFactoryRegistry::Post(unsigned, void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
        "lea 4(%%esp),%%esp\n\tret"
        :: "i"(&ServiceFactoryRegistry::PostArguments) : "memory");
}

void* ServiceFactoryRegistry::FireArguments(volatile unsigned* arguments) {
    auto* const cells = reinterpret_cast<volatile ArgumentWord*>(arguments);
    const unsigned packet = cells[1];
    auto* const table = reinterpret_cast<volatile DescriptionPrefix*>(packet)->table;
    table[0](reinterpret_cast<const void*>(packet), &cells[1]);

    FactoryRecord* const first = static_cast<FactoryRecord*>(NFS_OBJ(bss_00988EBC));
    if (first == nullptr) return nullptr;
    const unsigned key = cells[1];
    FactoryRecord* const factory = Find(first, key);
    if (factory == nullptr) return nullptr;
    using FireFactory = void*(void*);
    auto* const fire = reinterpret_cast<FireFactory*>(factory->callback);
    // The key callback has overwritten the incoming packet cell. The factory
    // still receives the packet captured before that callback, as native ESI did.
    return fire(reinterpret_cast<void*>(packet));
}

void* ServiceFactoryRegistry::Fire(unsigned, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
        "lea 4(%%esp),%%esp\n\tret"
        :: "i"(&ServiceFactoryRegistry::FireArguments) : "memory");
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006eff90, nfs::sim::ServiceFactoryRegistry::MakeByKey);
NFS_DIAGNOSTIC_CODE(0x006eff90, nfs::sim::ServiceFactoryRegistry::MakeByKey);
NFS_BIND_CODE(0x006f2540, nfs::sim::ServiceFactoryRegistry::Post);
NFS_DIAGNOSTIC_CODE(0x006f2540, nfs::sim::ServiceFactoryRegistry::Post);
NFS_BIND_CODE(0x006f25a0, nfs::sim::ServiceFactoryRegistry::Fire);
NFS_DIAGNOSTIC_CODE(0x006f25a0, nfs::sim::ServiceFactoryRegistry::Fire);

// CarSoundConn
NFS_BIND_CODE(0x00885770, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_00913BD8), NFS_COPY_LOCATION(rdata_00896840),
    &nfs::audio::CreateCarSoundConn_4cc790>);
NFS_DIAGNOSTIC_CODE(0x00885770, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_00913BD8), NFS_COPY_LOCATION(rdata_00896840),
    &nfs::audio::CreateCarSoundConn_4cc790>);
// HeliSoundConn
NFS_BIND_CODE(0x008857d0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009123C0), NFS_COPY_LOCATION(rdata_00896878),
    &nfs::audio::CreateHeliSoundConn_4cc8b0>);
NFS_DIAGNOSTIC_CODE(0x008857d0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009123C0), NFS_COPY_LOCATION(rdata_00896878),
    &nfs::audio::CreateHeliSoundConn_4cc8b0>);
// LocalPlayer
NFS_BIND_CODE(0x00888ec0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988EA0), NFS_COPY_LOCATION(rdata_008B0614),
    0x006fd280u>);
NFS_DIAGNOSTIC_CODE(0x00888ec0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988EA0), NFS_COPY_LOCATION(rdata_008B0614),
    0x006fd280u>);
// OnlineLocalPlayer
NFS_BIND_CODE(0x00888f10, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988EAC), NFS_COPY_LOCATION(rdata_008B0634),
    0x006fd310u>);
NFS_DIAGNOSTIC_CODE(0x00888f10, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988EAC), NFS_COPY_LOCATION(rdata_008B0634),
    0x006fd310u>);
// OnlineRemotePlayer
NFS_BIND_CODE(0x00888f50, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988E94), NFS_COPY_LOCATION(rdata_008B0620),
    0x006fb8b0u>);
NFS_DIAGNOSTIC_CODE(0x00888f50, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC4),
    NFS_COPY_LOCATION(bss_00988E94), NFS_COPY_LOCATION(rdata_008B0620),
    0x006fb8b0u>);
// SmackableRenderConn
NFS_BIND_CODE(0x0088b4b0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B0C30), NFS_COPY_LOCATION(rdata_008A94D0),
    0x0074d6a0u>);
NFS_DIAGNOSTIC_CODE(0x0088b4b0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B0C30), NFS_COPY_LOCATION(rdata_008A94D0),
    0x0074d6a0u>);
// CarRenderConn
NFS_BIND_CODE(0x0088b820, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B0C80), NFS_COPY_LOCATION(rdata_008AB128),
    0x0075e6c0u>);
NFS_DIAGNOSTIC_CODE(0x0088b820, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B0C80), NFS_COPY_LOCATION(rdata_008AB128),
    0x0075e6c0u>);
// HeliRenderConn
NFS_BIND_CODE(0x0088b860, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B2ADC), NFS_COPY_LOCATION(rdata_008AB160),
    0x0075e780u>);
NFS_DIAGNOSTIC_CODE(0x0088b860, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B2ADC), NFS_COPY_LOCATION(rdata_008AB160),
    0x0075e780u>);
// VehicleFragmentConn
NFS_BIND_CODE(0x0088b8a0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B2698), NFS_COPY_LOCATION(rdata_008AB198),
    0x0074d710u>);
NFS_DIAGNOSTIC_CODE(0x0088b8a0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B2698), NFS_COPY_LOCATION(rdata_008AB198),
    0x0074d710u>);
// WorldBodyConn
NFS_BIND_CODE(0x0088d630, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B3A28), NFS_COPY_LOCATION(rdata_008A9490),
    0x00786a30u>);
NFS_DIAGNOSTIC_CODE(0x0088d630, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B3A28), NFS_COPY_LOCATION(rdata_008A9490),
    0x00786a30u>);
// WorldEffectConn
NFS_BIND_CODE(0x0088d690, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B3A1C), NFS_COPY_LOCATION(rdata_008B0454),
    0x00789220u>);
NFS_DIAGNOSTIC_CODE(0x0088d690, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EC0),
    NFS_COPY_LOCATION(bss_009B3A1C), NFS_COPY_LOCATION(rdata_008B0454),
    0x00789220u>);
// World_OneShotEffect
NFS_BIND_CODE(0x0088d6f0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EBC),
    NFS_COPY_LOCATION(bss_009B3A34), NFS_COPY_LOCATION(rdata_008B0418),
    &nfs::world::DispatchOneShotWorldEffect>);
NFS_DIAGNOSTIC_CODE(0x0088d6f0, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EBC),
    NFS_COPY_LOCATION(bss_009B3A34), NFS_COPY_LOCATION(rdata_008B0418),
    &nfs::world::DispatchOneShotWorldEffect>);
// World_UpdateBody
NFS_BIND_CODE(0x0088d730, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EBC),
    NFS_COPY_LOCATION(bss_009B3A5C), NFS_COPY_LOCATION(rdata_008A6750),
    0x00784f70u>);
NFS_DIAGNOSTIC_CODE(0x0088d730, nfs::sim::ServiceFactoryRegistryStartup::Register<
    NFS_COPY_LOCATION(bss_00988EBC),
    NFS_COPY_LOCATION(bss_009B3A5C), NFS_COPY_LOCATION(rdata_008A6750),
    0x00784f70u>);

namespace nfs::sim {

void PacketDispatch::RestoreBaseTable(volatile unsigned& table) {
    table = NFS_AT(simulationPacketBaseDispatch);
}

namespace {

// The native packet leaves do not consume EAX, EDX or EFLAGS.
template <unsigned EntryAddress>
__attribute__((naked, noipa))
void NFS_THISCALL RestorePacketDispatch(PacketDispatch*) {
    asm volatile("movl $%c[table],%c[dispatch](%%ecx)\n\tret"
                 :
                 : [table] "i"(NFS_AT(simulationPacketBaseDispatch)),
                   [dispatch] "i"(offsetof(PacketDispatch, table))
                 : "memory");
}

__attribute__((naked, noipa))
PacketDispatch* NFS_THISCALL InitializePacketDispatch(PacketDispatch*) {
    asm volatile("movl %%ecx,%%eax\n\t"
                 "movl $%c[table],%c[dispatch](%%eax)\n\tret"
                 :
                 : [table] "i"(NFS_AT(simulationPacketBaseDispatch)),
                   [dispatch] "i"(offsetof(PacketDispatch, table))
                 : "memory");
}

// The base slot reads the incoming flag before its inline table store;
// derived slots call their own restore entry and read that flag afterward.
__attribute__((naked, noipa))
PacketDispatch* NFS_THISCALL DeletePacketBase(PacketDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(simulationPacketBaseDispatch),
                                   &memory::runtime::ReleaseUnspecified);
}

}  // namespace
}  // namespace nfs::sim

NFS_BIND_CODE(0x004aaac0, nfs::sim::InitializePacketDispatch);
NFS_DIAGNOSTIC_CODE(0x004aaac0, nfs::sim::InitializePacketDispatch);
NFS_BIND_CODE(0x004aaaf0, nfs::sim::RestorePacketDispatch<0x004aaaf0>);
NFS_DIAGNOSTIC_CODE(0x004aaaf0, nfs::sim::RestorePacketDispatch<0x004aaaf0>);
NFS_BIND_CODE(0x004aab00, nfs::sim::DeletePacketBase);
NFS_DIAGNOSTIC_CODE(0x004aab00, nfs::sim::DeletePacketBase);
NFS_BIND_CODE(0x004ae7e0, nfs::sim::RestorePacketDispatch<0x004ae7e0>);
NFS_DIAGNOSTIC_CODE(0x004ae7e0, nfs::sim::RestorePacketDispatch<0x004ae7e0>);
NFS_BIND_CODE(0x004b8bd0, nfs::memory::DeleteOwnedStorage<0x004b8bd0, &nfs::sim::RestorePacketDispatch<0x004ae7e0>>);
NFS_DIAGNOSTIC_CODE(0x004b8bd0, nfs::memory::DeleteOwnedStorage<0x004b8bd0, &nfs::sim::RestorePacketDispatch<0x004ae7e0>>);
NFS_BIND_CODE(0x00620450, nfs::sim::RestorePacketDispatch<0x00620450>);
NFS_DIAGNOSTIC_CODE(0x00620450, nfs::sim::RestorePacketDispatch<0x00620450>);
NFS_BIND_CODE(0x0062a750, nfs::memory::DeleteOwnedStorage<0x0062a750, &nfs::sim::RestorePacketDispatch<0x00620450>>);
NFS_DIAGNOSTIC_CODE(0x0062a750, nfs::memory::DeleteOwnedStorage<0x0062a750, &nfs::sim::RestorePacketDispatch<0x00620450>>);
NFS_BIND_CODE(0x00668c40, nfs::sim::RestorePacketDispatch<0x00668c40>);
NFS_DIAGNOSTIC_CODE(0x00668c40, nfs::sim::RestorePacketDispatch<0x00668c40>);
NFS_BIND_CODE(0x0066ada0, nfs::sim::RestorePacketDispatch<0x0066ada0>);
NFS_DIAGNOSTIC_CODE(0x0066ada0, nfs::sim::RestorePacketDispatch<0x0066ada0>);
NFS_BIND_CODE(0x006700c0, nfs::memory::DeleteOwnedStorage<0x006700c0, &nfs::sim::RestorePacketDispatch<0x00668c40>>);
NFS_DIAGNOSTIC_CODE(0x006700c0, nfs::memory::DeleteOwnedStorage<0x006700c0, &nfs::sim::RestorePacketDispatch<0x00668c40>>);
NFS_BIND_CODE(0x00672100, nfs::memory::DeleteOwnedStorage<0x00672100, &nfs::sim::RestorePacketDispatch<0x0066ada0>>);
NFS_DIAGNOSTIC_CODE(0x00672100, nfs::memory::DeleteOwnedStorage<0x00672100, &nfs::sim::RestorePacketDispatch<0x0066ada0>>);
NFS_BIND_CODE(0x0068c470, nfs::sim::RestorePacketDispatch<0x0068c470>);
NFS_DIAGNOSTIC_CODE(0x0068c470, nfs::sim::RestorePacketDispatch<0x0068c470>);
NFS_BIND_CODE(0x0068c800, nfs::sim::RestorePacketDispatch<0x0068c800>);
NFS_DIAGNOSTIC_CODE(0x0068c800, nfs::sim::RestorePacketDispatch<0x0068c800>);
NFS_BIND_CODE(0x0068c990, nfs::sim::RestorePacketDispatch<0x0068c990>);
NFS_DIAGNOSTIC_CODE(0x0068c990, nfs::sim::RestorePacketDispatch<0x0068c990>);
NFS_BIND_CODE(0x00693cf0, nfs::sim::RestorePacketDispatch<0x00693cf0>);
NFS_DIAGNOSTIC_CODE(0x00693cf0, nfs::sim::RestorePacketDispatch<0x00693cf0>);
NFS_BIND_CODE(0x00694070, nfs::sim::RestorePacketDispatch<0x00694070>);
NFS_DIAGNOSTIC_CODE(0x00694070, nfs::sim::RestorePacketDispatch<0x00694070>);
NFS_BIND_CODE(0x0069bf20, nfs::memory::DeleteOwnedStorage<0x0069bf20, &nfs::sim::RestorePacketDispatch<0x0068c470>>);
NFS_DIAGNOSTIC_CODE(0x0069bf20, nfs::memory::DeleteOwnedStorage<0x0069bf20, &nfs::sim::RestorePacketDispatch<0x0068c470>>);
NFS_BIND_CODE(0x0069bf40, nfs::memory::DeleteOwnedStorage<0x0069bf40, &nfs::sim::RestorePacketDispatch<0x0068c800>>);
NFS_DIAGNOSTIC_CODE(0x0069bf40, nfs::memory::DeleteOwnedStorage<0x0069bf40, &nfs::sim::RestorePacketDispatch<0x0068c800>>);
NFS_BIND_CODE(0x0069bf60, nfs::memory::DeleteOwnedStorage<0x0069bf60, &nfs::sim::RestorePacketDispatch<0x0068c990>>);
NFS_DIAGNOSTIC_CODE(0x0069bf60, nfs::memory::DeleteOwnedStorage<0x0069bf60, &nfs::sim::RestorePacketDispatch<0x0068c990>>);
NFS_BIND_CODE(0x006a3de0, nfs::memory::DeleteOwnedStorage<0x006a3de0, &nfs::sim::RestorePacketDispatch<0x00693cf0>>);
NFS_DIAGNOSTIC_CODE(0x006a3de0, nfs::memory::DeleteOwnedStorage<0x006a3de0, &nfs::sim::RestorePacketDispatch<0x00693cf0>>);
NFS_BIND_CODE(0x006a3e00, nfs::memory::DeleteOwnedStorage<0x006a3e00, &nfs::sim::RestorePacketDispatch<0x00694070>>);
NFS_DIAGNOSTIC_CODE(0x006a3e00, nfs::memory::DeleteOwnedStorage<0x006a3e00, &nfs::sim::RestorePacketDispatch<0x00694070>>);
NFS_BIND_CODE(0x006e8700, nfs::sim::RestorePacketDispatch<0x006e8700>);
NFS_DIAGNOSTIC_CODE(0x006e8700, nfs::sim::RestorePacketDispatch<0x006e8700>);
NFS_BIND_CODE(0x006e8850, nfs::sim::RestorePacketDispatch<0x006e8850>);
NFS_DIAGNOSTIC_CODE(0x006e8850, nfs::sim::RestorePacketDispatch<0x006e8850>);
NFS_BIND_CODE(0x006ecc90, nfs::memory::DeleteOwnedStorage<0x006ecc90, &nfs::sim::RestorePacketDispatch<0x006e8700>>);
NFS_DIAGNOSTIC_CODE(0x006ecc90, nfs::memory::DeleteOwnedStorage<0x006ecc90, &nfs::sim::RestorePacketDispatch<0x006e8700>>);
NFS_BIND_CODE(0x006eccb0, nfs::memory::DeleteOwnedStorage<0x006eccb0, &nfs::sim::RestorePacketDispatch<0x006e8850>>);
NFS_DIAGNOSTIC_CODE(0x006eccb0, nfs::memory::DeleteOwnedStorage<0x006eccb0, &nfs::sim::RestorePacketDispatch<0x006e8850>>);
NFS_BIND_CODE(0x007365c0, nfs::sim::RestorePacketDispatch<0x007365c0>);
NFS_DIAGNOSTIC_CODE(0x007365c0, nfs::sim::RestorePacketDispatch<0x007365c0>);
NFS_BIND_CODE(0x00736700, nfs::sim::RestorePacketDispatch<0x00736700>);
NFS_DIAGNOSTIC_CODE(0x00736700, nfs::sim::RestorePacketDispatch<0x00736700>);
NFS_BIND_CODE(0x00736840, nfs::sim::RestorePacketDispatch<0x00736840>);
NFS_DIAGNOSTIC_CODE(0x00736840, nfs::sim::RestorePacketDispatch<0x00736840>);
NFS_BIND_CODE(0x00736980, nfs::sim::RestorePacketDispatch<0x00736980>);
NFS_DIAGNOSTIC_CODE(0x00736980, nfs::sim::RestorePacketDispatch<0x00736980>);
NFS_BIND_CODE(0x007420f0, nfs::memory::DeleteOwnedStorage<0x007420f0, &nfs::sim::RestorePacketDispatch<0x007365c0>>);
NFS_DIAGNOSTIC_CODE(0x007420f0, nfs::memory::DeleteOwnedStorage<0x007420f0, &nfs::sim::RestorePacketDispatch<0x007365c0>>);
NFS_BIND_CODE(0x00742110, nfs::memory::DeleteOwnedStorage<0x00742110, &nfs::sim::RestorePacketDispatch<0x00736700>>);
NFS_DIAGNOSTIC_CODE(0x00742110, nfs::memory::DeleteOwnedStorage<0x00742110, &nfs::sim::RestorePacketDispatch<0x00736700>>);
NFS_BIND_CODE(0x00742130, nfs::memory::DeleteOwnedStorage<0x00742130, &nfs::sim::RestorePacketDispatch<0x00736840>>);
NFS_DIAGNOSTIC_CODE(0x00742130, nfs::memory::DeleteOwnedStorage<0x00742130, &nfs::sim::RestorePacketDispatch<0x00736840>>);
NFS_BIND_CODE(0x00742150, nfs::memory::DeleteOwnedStorage<0x00742150, &nfs::sim::RestorePacketDispatch<0x00736980>>);
NFS_DIAGNOSTIC_CODE(0x00742150, nfs::memory::DeleteOwnedStorage<0x00742150, &nfs::sim::RestorePacketDispatch<0x00736980>>);
NFS_BIND_CODE(0x007683f0, nfs::sim::RestorePacketDispatch<0x007683f0>);
NFS_DIAGNOSTIC_CODE(0x007683f0, nfs::sim::RestorePacketDispatch<0x007683f0>);
NFS_BIND_CODE(0x00768560, nfs::sim::RestorePacketDispatch<0x00768560>);
NFS_DIAGNOSTIC_CODE(0x00768560, nfs::sim::RestorePacketDispatch<0x00768560>);
NFS_BIND_CODE(0x00770b50, nfs::memory::DeleteOwnedStorage<0x00770b50, &nfs::sim::RestorePacketDispatch<0x007683f0>>);
NFS_DIAGNOSTIC_CODE(0x00770b50, nfs::memory::DeleteOwnedStorage<0x00770b50, &nfs::sim::RestorePacketDispatch<0x007683f0>>);
NFS_BIND_CODE(0x00770b70, nfs::memory::DeleteOwnedStorage<0x00770b70, &nfs::sim::RestorePacketDispatch<0x00768560>>);
NFS_DIAGNOSTIC_CODE(0x00770b70, nfs::memory::DeleteOwnedStorage<0x00770b70, &nfs::sim::RestorePacketDispatch<0x00768560>>);
