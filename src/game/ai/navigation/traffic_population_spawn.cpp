#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/ai_asset_names.h"
#include "game/ai/navigation/traffic_population_internal.h"
#include "game/sim/registered_interface.h"

#include "core/hook.h"
#include "game/attrib/database/attribute_entries.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float Smaller(float, float);
}
namespace nfs::attrib {
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpawnTime(void*);
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpeedHighway(void*);
void* NFS_THISCALL Attrib_Gen_trafficpattern_SpeedStreet(void*);
void* NFS_THISCALL Attrib_Gen_trafficpattern_Vehicles(void*, int);
}
namespace nfs::message {
void* NFS_THISCALL MSetTrafficSpeed_MSetTrafficSpeed(void*, unsigned, unsigned, unsigned);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}
namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void*, const char*);
}

namespace nfs::ai::traffic_population {
using Place = unsigned char NFS_THISCALL(void*, void*);
using Model = unsigned NFS_THISCALL(void*);

struct SpeedPair { unsigned highway; unsigned street; };
SpeedPair PatternSpeeds(void* handle) {
    void* const highway = attrib::Attrib_Gen_trafficpattern_SpeedHighway(handle);
    void* const street = attrib::Attrib_Gen_trafficpattern_SpeedStreet(handle);
    // The second accessor can change the first accessor's pointed-to value.
    const unsigned highWord = Raw(Address(highway));
    const unsigned streetWord = Raw(Address(street));
    return {highWord, streetWord};
}

struct SpeedPacket { unsigned receiverCell; unsigned highway; unsigned street; };
static_assert(offsetof(SpeedPacket, street) == 8);

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SetInitialSpeed(const SpeedPacket& packet) {
    volatile unsigned frameAnchor = 0;
    // 439AEB..439B0A: Smaller's two caller-cleaned words remain pending;
    // its low word becomes the setter's sole F32 word. The receiver cell
    // and its table are captured between the two wide multiplications.
    asm volatile(
        "push 4(%%ebx)\n\tpush 8(%%ebx)\n\tcall %P[smaller]\n\t"
        "fmuls " NFS_ASM_AT(sharedMetresPerSecondPerMilePerHour, +0x0, 0x00890958) "\n\t"
        "mov (%%ebx),%%ecx\n\tmov (%%ecx),%%ecx\n\tmov (%%ecx),%%eax\n\t"
        "fmuls " NFS_ASM_AT(sharedFloatThreeQuarters, +0x0, 0x00891050) "\n\tadd $4,%%esp\n\t"
        "fstps (%%esp)\n\tcall *4(%%eax)"
        : "+m"(frameAnchor)
        : "b"(&packet), [smaller] "i"(&math::Smaller)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void PostPopulationSpeed(unsigned* scratch, unsigned target) {
    volatile unsigned frameAnchor = 0;
    // 439B3C..439B55: the CRC constructor borrows the eventual Post word.
    // Publish that word's address before name PUSH, and target after it.
    // scratch[0] is the former Fetch output; message starts at scratch+1.
    asm volatile(
        "push %%ecx\n\tmov %%esp,%%ecx\n\tmov %%esp,(%%ebx)\n\t"
        "push $" NFS_ASM_AT(aiActionName, +0x0, 0x008912e4) "\n\tmov %%esi,16(%%ebx)\n\t"
        "call %P[hash]\n\tlea 4(%%ebx),%%ecx\n\tcall %P[post]"
        : "+m"(frameAnchor)
        : "b"(scratch), "S"(target), [hash] "i"(&sweep06::UCrc32_UCrc32),
          [post] "i"(&message::Post_654af0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace nfs::ai::traffic_population

namespace nfs::ai {
using namespace traffic_population;

struct AITrafficManager::PopulationActivation {
    union { void* speedReceiver; volatile unsigned model; };
    unsigned message[7];
};

void* AITrafficManager::AcquirePopulationVehicle() {
    if (populationPatternHandle.collection == nullptr ||
        static_cast<unsigned char>(NeedsTraffic(this)) == 0u) return nullptr;
    if (!FindSpawnPoint(this,
            reinterpret_cast<world::WRoadNav*>(unk_populationSpawnNavigation)))
        return nullptr;
    const unsigned model = NextSpawn(this);
    if (model == 0u) return nullptr;
    void* const threshold = attrib::Attrib_Gen_trafficpattern_SpawnTime(TrafficPatternHandle());
    unsigned create = Address(threshold);
    // FNSTSW replaces AX only; replacing AL with the ordered-greater answer
    // retains AH and the upper pointer half in the actual creation word.
    asm volatile("flds %[elapsed]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "+a"(create)
        : [elapsed] "m"(populationRetryTimer), [limit] "m"(Raw(Address(threshold)))
        : "st", "memory");
    create = (create & 0xffffff00u) | ((create & 0x4100u) == 0u ? 1u : 0u);
    return FindOrCreateTrafficVehicle(this, model, create);
}

void* AITrafficManager::PlacePopulationVehicle(void* vehicle) {
    if (Slot<Flag>(vehicle, 0x5cu)(vehicle) != 0u) return nullptr;
    void* const navigation = Slot<Part>(vehicle, 0xacu)(vehicle);
    if (Slot<Place>(navigation, 0x58u)(navigation,
            unk_populationSpawnNavigation) == 0u) return nullptr;
    return navigation;
}

void AITrafficManager::ApplyPopulationSpeed(
        void* vehicle, PopulationActivation& activation) {
    static_assert(sizeof(PopulationActivation) == 0x20);
    static_assert(offsetof(PopulationActivation, message) == 4);
    if (reinterpret_cast<sim::RegisteredInterface*>(vehicle)->FindAndPublish(
            sim::RegisteredInterface::Kind::TrafficAI, &activation.speedReceiver) == 0u) return;
    const SpeedPair speeds = PatternSpeeds(TrafficPatternHandle());
    const SpeedPacket packet{Address(&activation.speedReceiver), speeds.highway, speeds.street};
    SetInitialSpeed(packet);
}

void AITrafficManager::PublishPopulationSpeed(
        void* vehicle, PopulationActivation& activation) {
    // Re-run both accessors after the optional setter callback.
    const SpeedPair speeds = PatternSpeeds(TrafficPatternHandle());
    message::MSetTrafficSpeed_MSetTrafficSpeed(
        activation.message, speeds.street, speeds.highway, 0u);
    void* const owner = Slot<Part>(vehicle, 4u)(vehicle);
    const unsigned target = Slot<Model>(owner, 0x70u)(owner);
    PostPopulationSpeed(reinterpret_cast<unsigned*>(&activation), target);
}

void AITrafficManager::ActivatePopulationVehicle(
        void* vehicle, void* navigation, PopulationActivation& activation) {
    Slot<Command>(navigation, 0x88u)(navigation);
    Slot<Command>(vehicle, 0x80u)(vehicle);
    ApplyPopulationSpeed(vehicle, activation);
    PublishPopulationSpeed(vehicle, activation);
}

void AITrafficManager::ResetPopulationModelTimers(
        void* vehicle, PopulationActivation& activation) {
    // 439B63 publishes the model into the same physical cell lent to Fetch.
    // Attribute callbacks can retain that cell and alter the next comparison.
    activation.model = Slot<Model>(vehicle, 0x50u)(vehicle);
    attrib::CollectionHandle* const handle = TrafficPatternHandle();
    const unsigned count = attrib::ValueCount<0x94e3c795u>(handle);
    for (unsigned i = 0u; i < count && i < 10u; ++i) {
        void* const entry = attrib::Attrib_Gen_trafficpattern_Vehicles(handle, static_cast<int>(i));
        const unsigned model = activation.model;
        const unsigned entryModel = Raw(Address(entry) + 4u);
        if (model == entryModel) populationBudgets[i] = 0.0f;
    }
}

unsigned char NFS_THISCALL AITrafficManager::SpawnPopulationVehicle(AITrafficManager* self) {
    PopulationActivation activation;
    void* const vehicle = self->AcquirePopulationVehicle();
    if (vehicle == nullptr) return 0u;
    void* const navigation = self->PlacePopulationVehicle(vehicle);
    if (navigation == nullptr) return 0u;
    self->ActivatePopulationVehicle(vehicle, navigation, activation);
    self->ResetPopulationModelTimers(vehicle, activation);
    return 1u;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00439a10, nfs::ai::AITrafficManager::SpawnPopulationVehicle);
NFS_DIAGNOSTIC_CODE(0x00439a10, nfs::ai::AITrafficManager::SpawnPopulationVehicle);
