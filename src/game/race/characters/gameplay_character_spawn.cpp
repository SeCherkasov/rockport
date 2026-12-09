#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/race/session/runtime_launch_options.h"
#include "game/race/characters/gameplay_character.h"
#include "game/attrib/vaults/gameplay_manager.h"

#include "core/hash.h"
#include "core/original.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/string/string.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
void* NFS_THISCALL InitParamsSpec_4105e0(void*, unsigned, unsigned, unsigned,
                                      unsigned, unsigned, unsigned, unsigned, unsigned);
void NFS_THISCALL WRoadNav_DetermineVehicleHalfWidth(void*);
}
namespace nfs::message {
void* NFS_THISCALL MSetTrafficSpeed_MSetTrafficSpeed(void*, unsigned, unsigned, unsigned);
}
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }
namespace nfs::world { void NFS_THISCALL ResetCookieTrail_774230(void*); }

namespace nfs::race {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct __attribute__((may_alias)) InterfaceMap {
    unsigned vtable;
    void* interfaces;
};
struct SpawnRequest {
    unsigned header[3];
    unsigned char unk_0c[0x24];
};
struct TrafficSpeedMessage {
    unsigned kind;
    unsigned unk_04;
    unsigned bytes;
    unsigned unk_0c;
    unsigned payload[3];
};
static_assert(offsetof(InterfaceMap, interfaces) == 4);
static_assert(sizeof(SpawnRequest) == 0x30);
static_assert(offsetof(TrafficSpeedMessage, unk_0c) == 0x0c);
static_assert(sizeof(TrafficSpeedMessage) == 0x1c);

template<class Function> Function* VirtualMethod(void* object, unsigned offset) {
    const unsigned table = static_cast<volatile InterfaceMap*>(object)->vtable;
    return reinterpret_cast<Function**>(table)[offset / 4u];
}

const void* Attribute(attrib::CollectionHandle* attributes, unsigned key, unsigned bytes) {
    const void* value = attrib::GetValuePtr(attributes, key, 0);
    return value != nullptr ? value : attrib::DefaultValuePtr(bytes);
}

void* FindInterface(void* object, unsigned key) {
    void* const interfaces = static_cast<volatile InterfaceMap*>(object)->interfaces;
    return stl::SortedFindValue8(interfaces, CodeAddress(key));
}

bool PositiveSpeed(const volatile unsigned& word) {
    unsigned char positive;
    // Native 5fda3c..5fda4a accepts only ordered, strictly positive speed.
    // Read the raw field in x87 once, without quieting it in an earlier copy.
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\tsete %0"
        : "=qm"(positive)
        : "m"(word), "m"(Global<float>(NFS_AT(sharedFloatZero)))
        : "ax", "st", "cc", "memory");
    return positive != 0;
}
}

void GameplayCharacter::RequestSpawnVehicle() {
    auto& storage = *static_cast<volatile GameplayCharacter*>(this);
    const char* const name = *static_cast<const char* const*>(
        Attribute(&object.attributes, 0xf833c06f, 4));
    // This second lookup and its fallback are observable even though its
    // returned value is dropped at 5fd85d..5fd870.
    static_cast<void>(Attribute(&object.attributes, 0xfd3cf790, 4));
    const bool cop = str::Compare(name,
        reinterpret_cast<const char*>(NFS_AT(copMidsizeName))) == 0;
    const unsigned kind = cop ? 4u : 1u;

    if (Global<unsigned>(NFS_AT(bss_00926064)) != 0) {
        unsigned blocker = static_cast<volatile ::nfs::race::RuntimeLaunchOptions&>(::nfs::race::RuntimeLaunchOptions::Current()).disableCops;
        if (!cop) {
            blocker = Global<unsigned>(NFS_AT(bss_00926094));
        }
        if (blocker != 0) {
            return;
        }
    }

    void* vehicle = attrib::GameplayManager::TakeStockCar(
        ::nfs::attrib::GameplayManager::Current(), name);
    bool found = vehicle != nullptr;
    if (!found) {
        // The world is captured before hashing the name at 5fd8c5..5fd8d7.
        void* const world = ::nfs::attrib::GameplayManager::Current();
        const unsigned nameKey = HashString(name);
        SpawnRequest request;
        attrib::InitParamsSpec_4105e0(&request, reinterpret_cast<unsigned>(world), kind,
            nameKey, reinterpret_cast<unsigned>(&unk_50),
            reinterpret_cast<unsigned>(&unk_40), 0, 0, 0);
        const volatile SpawnRequest& published = request;
        const unsigned first = published.header[0];
        const unsigned second = published.header[1];
        const unsigned third = published.header[2];
        // This is the separate native string-hash entry, not the attribute
        // name wrapper used above. All header words precede this call.
        const unsigned key = ::nfs::HashString_5cc240(
            reinterpret_cast<const char*>(NFS_AT(pVehicleFactoryName)));
        // 41cb10 reads these four words; its native caller's extra unwritten
        // outgoing word is not consumed by the dispatcher.
        using Post = void*(unsigned, unsigned, unsigned, unsigned);
        vehicle = CodeAt<Post>(0x0041cb10)(key, first, second, third);
        if (vehicle == nullptr) {
            vehicle = attrib::GameplayManager::TakeRandomStockCar(
                ::nfs::attrib::GameplayManager::Current());
            if (vehicle == nullptr) {
                return;
            }
            found = true;
        }
    }
    if (found) {
        storage.flags |= 1u;
    }

    VirtualMethod<void NFS_THISCALL(void*, void*)>(&interface, 4)(&interface, vehicle);
    void* const target = storage.attachedObject;
    VirtualMethod<void NFS_THISCALL(void*, unsigned)>(target, 0x54)(target, kind);
    storage.state = 2;
}

void GameplayCharacter::PollSpawnVehicle() {
    auto& storage = *static_cast<volatile GameplayCharacter*>(this);
    void* const target = storage.attachedObject;
    const unsigned char busy =
        VirtualMethod<unsigned char NFS_THISCALL(void*)>(target, 0x5c)(target);
    if (busy == 0 || *static_cast<const unsigned char*>(
            Attribute(&object.attributes, 0xa1009a23, 1)) != 0) {
        storage.state = 3;
    }
}

void GameplayCharacter::PlaceSpawnVehicle() {
    auto& storage = *static_cast<volatile GameplayCharacter*>(this);
    float height = 0.0f;
    if (world::WCollisionMgr::HeightAtPoint(
            reinterpret_cast<const float*>(&unk_40), &height, nullptr) == 0) {
        return;
    }
    void* const body = FindInterface(storage.attachedObject, 0x00402830);
    if (body == nullptr) {
        return;
    }
    void* const driver = FindInterface(body, 0x00403700);
    if (driver != nullptr) {
        void* const route =
            VirtualMethod<void* NFS_THISCALL(void*)>(driver, 0x64)(driver);
        using BindRoute = void NFS_THISCALL(void*, void*, void*);
        CodeAt<BindRoute>(0x00423900)(route, &unk_60, &unk_70);
        void* const runner =
            VirtualMethod<void* NFS_THISCALL(void*)>(driver, 0x48)(driver);
        attrib::WRoadNav_DetermineVehicleHalfWidth(runner);
        world::ResetCookieTrail_774230(runner);
    }

    // Each of these native calls reloads the attachment after the preceding
    // callback. The body interface above remains captured for this phase.
    void* const starting = storage.attachedObject;
    VirtualMethod<void NFS_THISCALL(void*)>(starting, 0x80)(starting);
    void* const placing = storage.attachedObject;
    VirtualMethod<void NFS_THISCALL(void*, void*, void*)>(placing, 0x68)(
        placing, &unk_40, &unk_50);

    if (PositiveSpeed(storage.unk_5c)) {
        void* const target = storage.attachedObject;
        const unsigned speed = storage.unk_5c;
        // The native argument is a raw MOV/PUSH of the float payload.
        using SetSpeed = void NFS_THISCALL(void*, unsigned);
        VirtualMethod<SetSpeed>(target, 0x94)(target, speed);

        unsigned bits;
        // Reload after SetSpeed, multiply wide, then round exactly once to
        // the message word (FLD5fda5b/FMUL5fda5e/FSTP5fda6a).
        asm volatile("flds %1\n\tfmuls %2\n\tfstps %0"
            : "=m"(bits)
            : "m"(storage.unk_5c), "m"(Global<float>(NFS_AT(sharedMilesPerHourPerMetrePerSecond)))
            : "st", "memory");
        TrafficSpeedMessage update;
        message::MSetTrafficSpeed_MSetTrafficSpeed(&update, bits, bits, 1);
        const unsigned receiver =
            VirtualMethod<unsigned NFS_THISCALL(void*)>(body, 0x70)(body);
        static_cast<volatile TrafficSpeedMessage*>(&update)->unk_0c = receiver;
        unsigned holder;
        sweep06::UCrc32_UCrc32(&holder,
            reinterpret_cast<const char*>(NFS_AT(aiActionName)));
        using Dispatch = void NFS_THISCALL(void*, unsigned);
        CodeAt<Dispatch>(0x00654af0)(&update, holder);
    }
    void* const carrier = FindInterface(body, 0x00403950);
    if (carrier != nullptr) {
        const unsigned speed = storage.unk_5c;
        VirtualMethod<void NFS_THISCALL(void*, unsigned)>(carrier, 4)(carrier, speed);
    }
    storage.state = 4;
}

bool GameplayCharacter::AdvanceSpawn() {
    auto& storage = *static_cast<volatile GameplayCharacter*>(this);
    // Independent tests permit all three phases in one call, including any
    // state changes published by their callbacks.
    if (storage.state == 1) {
        RequestSpawnVehicle();
    }
    if (storage.state == 2) {
        PollSpawnVehicle();
    }
    if (storage.state == 3) {
        PlaceSpawnVehicle();
    }
    return storage.state == 4;
}

}  // namespace nfs::race
