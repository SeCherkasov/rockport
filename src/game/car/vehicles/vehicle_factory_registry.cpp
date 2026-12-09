#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/sim/physics_runtime_symbols.h"
#include "game/input/player/input_player_name.h"
#include "game/car/legacy/vehiclefactory.h"
#include "core/original_data/copy.h"
#include "core/original_data/location.h"
#include "game/ai/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "game/car/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/damage/damagecopcar_factory.h"
#include "game/car/damage/damage_racer_factory.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/racing/aivehicleracecar.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/car/render/draw_car_factories.h"
#include "game/car/render/draw_race_car_construction.h"

#include <type_traits>

namespace nfs::car {
namespace {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct DrawRacerFactoryStorage {
    FactoryRegistryRecord record;
    unsigned char reserved[4];
};
static_assert(offsetof(DrawRacerFactoryStorage, record) == 0);
static_assert(sizeof(DrawRacerFactoryStorage) == 0x10);

template<unsigned Address>
using VehicleFactoryStorage = std::conditional_t<Address == 0x009378C0u,
    DrawRacerFactoryStorage, FactoryRegistryRecord>;

// The startup callback publishes complete linked-list nodes. Keep each node
// in a single subsection; the original field labels still name its members.
#define NFS_DEFINE_REGISTRY_RECORD(section, prefix, base, callback, next) \
    NFS_COPY_##section(0x##base) constinit VehicleFactoryStorage<0x##base> \
        NFS_COPY_NAME(vehicleFactoryRecord_##base){}; \
    NFS_COPY_ALIAS(prefix##_##base, vehicleFactoryRecord_##base, 0x00); \
    NFS_COPY_ALIAS(prefix##_##callback, vehicleFactoryRecord_##base, 0x04); \
    NFS_COPY_ALIAS(prefix##_##next, vehicleFactoryRecord_##base, 0x08)

NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0092C4D8, 0092C4DC, 0092C4E0);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937810, 00937814, 00937818);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093781C, 00937820, 00937824);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937828, 0093782C, 00937830);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937834, 00937838, 0093783C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937840, 00937844, 00937848);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093784C, 00937850, 00937854);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937858, 0093785C, 00937860);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937864, 00937868, 0093786C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937870, 00937874, 00937878);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00937890, 00937894, 00937898);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093789C, 009378A0, 009378A4);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009378A8, 009378AC, 009378B0);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009378C0, 009378C4, 009378C8);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009381D4, 009381D8, 009381DC);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009381E4, 009381E8, 009381EC);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009381F0, 009381F4, 009381F8);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938204, 00938208, 0093820C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938218, 0093821C, 00938220);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938224, 00938228, 0093822C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938230, 00938234, 00938238);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093823C, 00938240, 00938244);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938250, 00938254, 00938258);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093825C, 00938260, 00938264);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938268, 0093826C, 00938270);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938274, 00938278, 0093827C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938280, 00938284, 00938288);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093828C, 00938290, 00938294);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093829C, 009382A0, 009382A4);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382AC, 009382B0, 009382B4);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382B8, 009382BC, 009382C0);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382C4, 009382C8, 009382CC);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382D4, 009382D8, 009382DC);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382E0, 009382E4, 009382E8);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 009382F4, 009382F8, 009382FC);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938300, 00938304, 00938308);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093830C, 00938310, 00938314);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938318, 0093831C, 00938320);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938324, 00938328, 0093832C);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938330, 00938334, 00938338);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 0093833C, 00938340, 00938344);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938348, 0093834C, 00938350);
NFS_DEFINE_REGISTRY_RECORD(BSS, bss, 00938358, 0093835C, 00938360);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D730, 0090D734, 0090D738);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D7E0, 0090D7E4, 0090D7E8);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D810, 0090D814, 0090D818);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D81C, 0090D820, 0090D824);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D860, 0090D864, 0090D868);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D86C, 0090D870, 0090D874);
NFS_DEFINE_REGISTRY_RECORD(DATA, data, 0090D8D8, 0090D8DC, 0090D8E0);

#undef NFS_DEFINE_REGISTRY_RECORD
#endif

template<auto NodeAddress, auto NameAddress, auto Factory, auto Hash = &HashString>
unsigned RegisterVehicleFactory() {
    auto* const node = reinterpret_cast<FactoryRegistryRecord*>(NodeAddress.Address());
    auto& entry = static_cast<volatile FactoryRegistryRecord&>(*node);
    auto& head = *reinterpret_cast<FactoryRegistryRecord* volatile*>(NFS_AT(bss_0092C660));

    // Keep the hash entry already used by each registration.
    entry.key = Named<decltype(HashString)>(Hash)(
        reinterpret_cast<const char*>(NameAddress.Address()));
    auto* const previous = head;
    if constexpr (__is_same(decltype(Factory), unsigned)) {
        entry.make = reinterpret_cast<const void*>(CodeAddress(Factory));
    } else {
        entry.make = reinterpret_cast<const void*>(Factory);
    }
    entry.next = previous;
    head = node;
    return reinterpret_cast<unsigned>(previous);
}

}  // namespace

// Registry keys are hash words. Callbacks take one raw word, with distinct
// C++ unsigned/pointer types, and return a full pointer in EAX. Preserve the
// original physical dispatch and the caller-owned cleanup.
__attribute__((naked)) void* CreateFromVehicleRegistry_675e80(
    [[maybe_unused]] unsigned key, [[maybe_unused]] unsigned owner) {
    // This registry mixes unsigned and pointer callback parameters. Keep its
    // raw one-word dispatch rather than call them through an incompatible C++
    // function type. The original also leaves EDX alone on a miss, ECX alone
    // when the head is NULL, and removes the callback's word after its return.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [%c[head]]\n\t"
        "test eax,eax\n\t"
        "je 2f\n\t"
        "mov ecx,DWORD PTR [esp+0x4]\n\t"
        "lea ecx,[ecx]\n\t"
        "1:\n\t"
        "cmp DWORD PTR [eax],ecx\n\t"
        "je 3f\n\t"
        "mov eax,DWORD PTR [eax+0x8]\n\t"
        "test eax,eax\n\t"
        "jne 1b\n\t"
        "2:\n\t"
        "xor eax,eax\n\t"
        "ret\n\t"
        "3:\n\t"
        "mov ecx,DWORD PTR [esp+0x8]\n\t"
        "push ecx\n\t"
        "call DWORD PTR [eax+0x4]\n\t"
        "add esp,0x4\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [head] "i"(NFS_AT(bss_0092C660))
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00675e80, nfs::car::CreateFromVehicleRegistry_675e80);
NFS_DIAGNOSTIC_CODE(0x00675e80, nfs::car::CreateFromVehicleRegistry_675e80);

// AIVehicleEmpty
NFS_BIND_CODE(0x008841e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D860), NFS_COPY_LOCATION(rdata_0089302C), &nfs::ai::AIVehicle::CreateWithQueryInterfaces, &nfs::HashString_5cc240>);
NFS_DIAGNOSTIC_CODE(0x008841e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D860), NFS_COPY_LOCATION(rdata_0089302C), &nfs::ai::AIVehicle::CreateWithQueryInterfaces, &nfs::HashString_5cc240>);
// AIVehicleHuman
NFS_BIND_CODE(0x00884220, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D81C), NFS_COPY_LOCATION(rdata_0089303C), 0x0043f040u, &nfs::HashString_5cc240>);
NFS_DIAGNOSTIC_CODE(0x00884220, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D81C), NFS_COPY_LOCATION(rdata_0089303C), 0x0043f040u, &nfs::HashString_5cc240>);
// AIVehicle
NFS_BIND_CODE(0x00884260, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D810), NFS_COPY_LOCATION(rdata_00892BB8), 0x0043cf40u, &nfs::HashString_5cc240>);
NFS_DIAGNOSTIC_CODE(0x00884260, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D810), NFS_COPY_LOCATION(rdata_00892BB8), 0x0043cf40u, &nfs::HashString_5cc240>);
// AIVehicleCopCar
NFS_BIND_CODE(0x008842a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D8D8), NFS_COPY_LOCATION(rdata_0089304C), 0x0043d2c0u, &nfs::HashString_5cc240>);
NFS_DIAGNOSTIC_CODE(0x008842a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D8D8), NFS_COPY_LOCATION(rdata_0089304C), 0x0043d2c0u, &nfs::HashString_5cc240>);
// AIVehicleRacecar
NFS_BIND_CODE(0x00884320, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D7E0), NFS_COPY_LOCATION(rdata_008916B0), &nfs::ai::AIVehicleRacecar::Create>);
NFS_DIAGNOSTIC_CODE(0x00884320, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D7E0), NFS_COPY_LOCATION(rdata_008916B0), &nfs::ai::AIVehicleRacecar::Create>);
// AIVehicleTraffic
NFS_BIND_CODE(0x00884360, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D86C), NFS_COPY_LOCATION(rdata_0089305C), &nfs::ai::AIVehicleTraffic::Create>);
NFS_DIAGNOSTIC_CODE(0x00884360, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D86C), NFS_COPY_LOCATION(rdata_0089305C), &nfs::ai::AIVehicleTraffic::Create>);
// AIVehicleHelicopter
NFS_BIND_CODE(0x008843a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D730), NFS_COPY_LOCATION(rdata_00893070), &nfs::ai::AIVehicleHelicopter::Create>);
NFS_DIAGNOSTIC_CODE(0x008843a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(data_0090D730), NFS_COPY_LOCATION(rdata_00893070), &nfs::ai::AIVehicleHelicopter::Create>);
// RBSmackable
NFS_BIND_CODE(0x008878d0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0092C4D8), NFS_COPY_LOCATION(rdata_008AAA04), 0x0067f600u>);
NFS_DIAGNOSTIC_CODE(0x008878d0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0092C4D8), NFS_COPY_LOCATION(rdata_008AAA04), 0x0067f600u>);
// RigidBody
NFS_BIND_CODE(0x00887e80, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938268), ::nfs::sim::kRigidBodyTypeName, 0x006b7610u>);
NFS_DIAGNOSTIC_CODE(0x00887e80, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938268), ::nfs::sim::kRigidBodyTypeName, 0x006b7610u>);
// SimpleRigidBody
NFS_BIND_CODE(0x00887ec0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937890), NFS_COPY_LOCATION(simpleRigidBodyFactoryName), 0x006b79c0u>);
NFS_DIAGNOSTIC_CODE(0x00887ec0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937890), NFS_COPY_LOCATION(simpleRigidBodyFactoryName), 0x006b79c0u>);
// RBVehicle
NFS_BIND_CODE(0x00887fe0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093825C), NFS_COPY_LOCATION(rdata_008ADD54), 0x006b9490u>);
NFS_DIAGNOSTIC_CODE(0x00887fe0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093825C), NFS_COPY_LOCATION(rdata_008ADD54), 0x006b9490u>);
// RBTractor
NFS_BIND_CODE(0x00888020, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938224), NFS_COPY_LOCATION(rdata_008ACC00), 0x006b95c0u>);
NFS_DIAGNOSTIC_CODE(0x00888020, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938224), NFS_COPY_LOCATION(rdata_008ACC00), 0x006b95c0u>);
// RBTrailer
NFS_BIND_CODE(0x00888060, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937828), NFS_COPY_LOCATION(rdata_008ADD60), 0x006b8440u>);
NFS_DIAGNOSTIC_CODE(0x00888060, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937828), NFS_COPY_LOCATION(rdata_008ADD60), 0x006b8440u>);
// RBCop
NFS_BIND_CODE(0x008880a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382E0), NFS_COPY_LOCATION(rdata_008ADD6C), 0x006b96c0u>);
NFS_DIAGNOSTIC_CODE(0x008880a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382E0), NFS_COPY_LOCATION(rdata_008ADD6C), 0x006b96c0u>);
// RBRemote
NFS_BIND_CODE(0x008880e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938318), NFS_COPY_LOCATION(rdata_008AA298), 0x006b97f0u>);
NFS_DIAGNOSTIC_CODE(0x008880e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938318), NFS_COPY_LOCATION(rdata_008AA298), 0x006b97f0u>);
// EffectsVehicle
NFS_BIND_CODE(0x00888120, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938280), NFS_COPY_LOCATION(rdata_008ADD74), 0x006a7e20u>);
NFS_DIAGNOSTIC_CODE(0x00888120, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938280), NFS_COPY_LOCATION(rdata_008ADD74), 0x006a7e20u>);
// EffectsCar
NFS_BIND_CODE(0x00888160, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382AC), NFS_COPY_LOCATION(rdata_008ADD84), 0x006a7ed0u>);
NFS_DIAGNOSTIC_CODE(0x00888160, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382AC), NFS_COPY_LOCATION(rdata_008ADD84), 0x006a7ed0u>);
// EffectsPlayer
NFS_BIND_CODE(0x008881a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093784C), NFS_COPY_LOCATION(rdata_008AA24C), 0x006a8230u>);
NFS_DIAGNOSTIC_CODE(0x008881a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093784C), NFS_COPY_LOCATION(rdata_008AA24C), 0x006a8230u>);
// EffectsSmackable
NFS_BIND_CODE(0x008881e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093829C), NFS_COPY_LOCATION(rdata_008AA9F0), 0x006a82f0u>);
NFS_DIAGNOSTIC_CODE(0x008881e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093829C), NFS_COPY_LOCATION(rdata_008AA9F0), 0x006a82f0u>);
// EffectsFragment
NFS_BIND_CODE(0x00888220, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937810), NFS_COPY_LOCATION(rdata_008ADD90), 0x006a84f0u>);
NFS_DIAGNOSTIC_CODE(0x00888220, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937810), NFS_COPY_LOCATION(rdata_008ADD90), 0x006a84f0u>);
// DamageVehicle
NFS_BIND_CODE(0x00888260, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938324), NFS_COPY_LOCATION(rdata_008AD648), 0x006bacc0u>);
NFS_DIAGNOSTIC_CODE(0x00888260, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938324), NFS_COPY_LOCATION(rdata_008AD648), 0x006bacc0u>);
// DamageRacer
NFS_BIND_CODE(0x008882a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938330), NFS_COPY_LOCATION(rdata_008ADDA0), &nfs::car::DamageRacerFactory::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x008882a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938330), NFS_COPY_LOCATION(rdata_008ADDA0), &nfs::car::DamageRacerFactory::CreateEntry>);
// DamageDragster
NFS_BIND_CODE(0x008882e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009378C0), NFS_COPY_LOCATION(rdata_008AA26C), 0x006bae00u>);
NFS_DIAGNOSTIC_CODE(0x008882e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009378C0), NFS_COPY_LOCATION(rdata_008AA26C), 0x006bae00u>);
// DamageHeli
NFS_BIND_CODE(0x00888320, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938250), NFS_COPY_LOCATION(rdata_008ADDAC), 0x006baea0u>);
NFS_DIAGNOSTIC_CODE(0x00888320, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938250), NFS_COPY_LOCATION(rdata_008ADDAC), 0x006baea0u>);
// DamageCopCar
NFS_BIND_CODE(0x00888360, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938218), NFS_COPY_LOCATION(rdata_008ADDB8), &nfs::car::DamageCopCarFactory::CreateEntry>);
NFS_DIAGNOSTIC_CODE(0x00888360, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938218), NFS_COPY_LOCATION(rdata_008ADDB8), &nfs::car::DamageCopCarFactory::CreateEntry>);
// PInput
NFS_BIND_CODE(0x008883a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093830C), NFS_COPY_LOCATION(rdata_008916C4), 0x006a87e0u>);
NFS_DIAGNOSTIC_CODE(0x008883a0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093830C), NFS_COPY_LOCATION(rdata_008916C4), 0x006a87e0u>);
// InputPlayer
NFS_BIND_CODE(0x008883e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381D4), ::nfs::input::kInputPlayerTypeName, 0x006b8c20u>);
NFS_DIAGNOSTIC_CODE(0x008883e0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381D4), ::nfs::input::kInputPlayerTypeName, 0x006b8c20u>);
// InputPlayerDrag
NFS_BIND_CODE(0x00888420, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937840), NFS_COPY_LOCATION(rdata_008AA288), 0x006b8cc0u>);
NFS_DIAGNOSTIC_CODE(0x00888420, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937840), NFS_COPY_LOCATION(rdata_008AA288), 0x006b8cc0u>);
// InputNIS
NFS_BIND_CODE(0x00888460, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382B8), NFS_COPY_LOCATION(rdata_008AA2A4), 0x006a8e80u>);
NFS_DIAGNOSTIC_CODE(0x00888460, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382B8), NFS_COPY_LOCATION(rdata_008AA2A4), 0x006a8e80u>);
// SuspensionRacer
NFS_BIND_CODE(0x008884d0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093823C), NFS_COPY_LOCATION(rdata_008ABF20), 0x006b6a10u>);
NFS_DIAGNOSTIC_CODE(0x008884d0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093823C), NFS_COPY_LOCATION(rdata_008ABF20), 0x006b6a10u>);
// SuspensionTraffic
NFS_BIND_CODE(0x008885f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937864), NFS_COPY_LOCATION(rdata_008ADDC8), 0x006b6ab0u>);
NFS_DIAGNOSTIC_CODE(0x008885f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937864), NFS_COPY_LOCATION(rdata_008ADDC8), 0x006b6ab0u>);
// SuspensionSimple
NFS_BIND_CODE(0x00888630, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938204), NFS_COPY_LOCATION(suspensionSimpleFactoryName), 0x006b6b50u>);
NFS_DIAGNOSTIC_CODE(0x00888630, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938204), NFS_COPY_LOCATION(suspensionSimpleFactoryName), 0x006b6b50u>);
// SuspensionTrailer
NFS_BIND_CODE(0x00888670, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382D4), NFS_COPY_LOCATION(rdata_008ADDDC), 0x006b6bf0u>);
NFS_DIAGNOSTIC_CODE(0x00888670, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382D4), NFS_COPY_LOCATION(rdata_008ADDDC), 0x006b6bf0u>);
// SuspensionSpline
NFS_BIND_CODE(0x008886b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938348), NFS_COPY_LOCATION(rdata_008AA2C0), 0x006b6c90u>);
NFS_DIAGNOSTIC_CODE(0x008886b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938348), NFS_COPY_LOCATION(rdata_008AA2C0), 0x006b6c90u>);
// EngineRacer
NFS_BIND_CODE(0x008886f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937858), NFS_COPY_LOCATION(rdata_008ADDF0), 0x006b6d30u>);
NFS_DIAGNOSTIC_CODE(0x008886f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937858), NFS_COPY_LOCATION(rdata_008ADDF0), 0x006b6d30u>);
// EngineDragster
NFS_BIND_CODE(0x00888730, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382F4), NFS_COPY_LOCATION(rdata_008AA25C), 0x006b3e80u>);
NFS_DIAGNOSTIC_CODE(0x00888730, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382F4), NFS_COPY_LOCATION(rdata_008AA25C), 0x006b3e80u>);
// EngineSpline
NFS_BIND_CODE(0x00888770, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382C4), NFS_COPY_LOCATION(rdata_008AA2B0), 0x006b6da0u>);
NFS_DIAGNOSTIC_CODE(0x00888770, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009382C4), NFS_COPY_LOCATION(rdata_008AA2B0), 0x006b6da0u>);
// SimpleChopper
NFS_BIND_CODE(0x008887b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937870), NFS_COPY_LOCATION(rdata_008ADDFC), 0x006b6e10u>);
NFS_DIAGNOSTIC_CODE(0x008887b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937870), NFS_COPY_LOCATION(rdata_008ADDFC), 0x006b6e10u>);
// EngineTraffic
NFS_BIND_CODE(0x008887f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093828C), NFS_COPY_LOCATION(rdata_008ADE0C), 0x006b6eb0u>);
NFS_DIAGNOSTIC_CODE(0x008887f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093828C), NFS_COPY_LOCATION(rdata_008ADE0C), 0x006b6eb0u>);
// DrawHeli
NFS_BIND_CODE(0x00888830, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938274), NFS_COPY_LOCATION(rdata_008ADE1C), 0x006bafe0u>);
NFS_DIAGNOSTIC_CODE(0x00888830, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938274), NFS_COPY_LOCATION(rdata_008ADE1C), 0x006bafe0u>);
// DrawTraffic
NFS_BIND_CODE(0x00888870, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009378A8), NFS_COPY_LOCATION(rdata_008ADE28), &nfs::car::DrawCarFactories::CreateTraffic>);
NFS_DIAGNOSTIC_CODE(0x00888870, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009378A8), NFS_COPY_LOCATION(rdata_008ADE28), &nfs::car::DrawCarFactories::CreateTraffic>);
// DrawNISCar
NFS_BIND_CODE(0x008888b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093833C), NFS_COPY_LOCATION(rdata_008ADE34), &nfs::car::DrawCarFactories::CreateKind6>);
NFS_DIAGNOSTIC_CODE(0x008888b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093833C), NFS_COPY_LOCATION(rdata_008ADE34), &nfs::car::DrawCarFactories::CreateKind6>);
// DrawCopCar
NFS_BIND_CODE(0x008888f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381F0), NFS_COPY_LOCATION(rdata_008ADE40), &nfs::car::DrawCarFactories::CreateKind3>);
NFS_DIAGNOSTIC_CODE(0x008888f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381F0), NFS_COPY_LOCATION(rdata_008ADE40), &nfs::car::DrawCarFactories::CreateKind3>);
// DrawRaceCar
NFS_BIND_CODE(0x00888930, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938300), NFS_COPY_LOCATION(rdata_008ADE4C), &nfs::car::DrawRaceCarConstruction::Create>);
NFS_DIAGNOSTIC_CODE(0x00888930, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938300), NFS_COPY_LOCATION(rdata_008ADE4C), &nfs::car::DrawRaceCarConstruction::Create>);
// SoundTraffic
NFS_BIND_CODE(0x00888970, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093789C), NFS_COPY_LOCATION(rdata_008ADE58), 0x006b48e0u>);
NFS_DIAGNOSTIC_CODE(0x00888970, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093789C), NFS_COPY_LOCATION(rdata_008ADE58), 0x006b48e0u>);
// SoundCop
NFS_BIND_CODE(0x008889b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381E4), NFS_COPY_LOCATION(rdata_008ADE68), 0x006b4aa0u>);
NFS_DIAGNOSTIC_CODE(0x008889b0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_009381E4), NFS_COPY_LOCATION(rdata_008ADE68), 0x006b4aa0u>);
// SoundRacer
NFS_BIND_CODE(0x008889f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937834), NFS_COPY_LOCATION(rdata_008ADE74), 0x006b4c20u>);
NFS_DIAGNOSTIC_CODE(0x008889f0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00937834), NFS_COPY_LOCATION(rdata_008ADE74), 0x006b4c20u>);
// ResetCar
NFS_BIND_CODE(0x00888a30, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938230), NFS_COPY_LOCATION(rdata_008ABA04), 0x006b0630u>);
NFS_DIAGNOSTIC_CODE(0x00888a30, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938230), NFS_COPY_LOCATION(rdata_008ABA04), 0x006b0630u>);
// SoundHeli
NFS_BIND_CODE(0x00888a70, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938358), NFS_COPY_LOCATION(rdata_008ADE80), 0x006b09c0u>);
NFS_DIAGNOSTIC_CODE(0x00888a70, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_00938358), NFS_COPY_LOCATION(rdata_008ADE80), 0x006b09c0u>);
// SpikeStrip
NFS_BIND_CODE(0x00888ab0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093781C), NFS_COPY_LOCATION(rdata_008ADE8C), 0x006b0a50u>);
NFS_DIAGNOSTIC_CODE(0x00888ab0, nfs::car::RegisterVehicleFactory<
    NFS_COPY_LOCATION(bss_0093781C), NFS_COPY_LOCATION(rdata_008ADE8C), 0x006b0a50u>);
