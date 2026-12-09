#include "game/lua/bindings/native_character_simulation.h"
#include "game/math/precision_arithmetic.h"
#include "game/sim/clock.h"
#include <cstring>
namespace nfs { unsigned HashString(const char*); }
namespace nfs::lua {
// 604D40 -> 601320. The owner supplies lifecycle, while copies, conversion and
// publication into the live character state remain in this numerical path.
void SpawnScriptCharacter(CharacterSpawnArguments& arguments,
                          const CharacterSimulationSource& source) {
    void* const instance = arguments.instance;
    if (!instance) return;
    void* const character = arguments.character;
    if (!character) return;
    unsigned position[3], direction[3];
    if (!source.position(source.context, instance, position) ||
        !source.direction(source.context, instance, direction)) return;
    const unsigned scaleWord = arguments.scale;
    const CharacterPlacementSource* const placement = arguments.source;
    source.unspawn(source.context, character);
    auto& state = source.state(source.context, character);
    math::WithPrecision([&]<class Real> {
        volatile math::Calculation scale = __builtin_bit_cast(float, scaleWord);
        volatile math::Calculation scaled = math::RoundCalculation<Real>(scale * 0.44703f);
        std::memcpy(state.position, position, 12);
        std::memcpy(state.heading, direction, 12);
        state.speed = math::StoreCalculation32(scaled);
    });
    // Sequential copies intentionally permit source/destination overlap.
    const auto* livePlacement = static_cast<const volatile CharacterPlacementSource*>(placement);
    auto& live = static_cast<volatile CharacterPlacementState&>(state);
    for (unsigned i=0; i<3; ++i) live.sourceFirst[i] = livePlacement->first[i];
    for (unsigned i=0; i<3; ++i) live.sourceSecond[i] = livePlacement->second[i];
    state.placementFlags = 0;
    source.advanceSpawn(source.context, character);
    source.addPending(source.context, character);
    live.flags = static_cast<unsigned char>(live.flags | 2u);
}
// 60A6E0: the second link answer is the vehicle, including a null answer.
void SendScriptStimulus(void* character, const char* volatile& name,
                       const CharacterSimulationSource& source) {
    void* vehicle = source.spawnedVehicle(source.context, character);
    if (!vehicle) return;
    void* const link = source.linkInterface(source.context, vehicle);
    if (link && source.linkedObject(source.context, link))
        vehicle = source.linkedObject(source.context, link);
    void* const face = source.receiverInterface(source.context, vehicle);
    StimulusReceiver* const receiver = face ? source.receiver(source.context, face) : nullptr;
    if (!receiver) return;
    const unsigned hash = ::nfs::HashString(name);
    StimulusTable* const table = receiver->table;
    volatile math::Calculation sampled = sim::SimulationClock::ElapsedSeconds();
    const float now = math::StoreCalculation32(sampled);
    table->deliver(receiver, hash, now, 0, 2);
}
}
