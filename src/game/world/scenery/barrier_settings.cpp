#include "game/world/roads/road_barrier_resolution.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/world/scenery/barrier_settings.h"
#include "game/world/collision/collision_world_state.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/attrib/instances/default_value.h"
#include "core/original.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {

namespace {
constexpr unsigned kBarrierOptions = 0xe244f26bu;
}

const char* BarrierScenerySettings::ReadOption(attrib::CollectionHandle* settings,
                                              unsigned index) {
    void* value = attrib::GetValuePtr(settings, kBarrierOptions,
                                    __builtin_bit_cast(int, index));
    if (value == nullptr) value = attrib::DefaultValuePtr(sizeof(const char*));
    return *static_cast<const char* volatile*>(value);
}

void NFS_THISCALL BarrierScenerySettings::Apply(attrib::CollectionHandle* settings) {
    unsigned optionWord = reinterpret_cast<unsigned>(settings);
    unsigned count = race::RaceParameters::CountBarrierAttributes(settings);
    for (unsigned index = 0; index < count; ++index) {
        const char* text = ReadOption(settings, index);
        if (text != nullptr && *text == '*') ++text;

        // The second lookup is independent: callbacks may replace an option.
        const char* const option = ReadOption(settings, index);
        // Native overwrites only the low byte of its saved receiver word.
        // The complete word, including the retained upper bytes, is passed on.
        reinterpret_cast<unsigned char*>(&optionWord)[0] =
            option != nullptr && *option == '*' ? 1u : 0u;
        SceneryGroupRegistry::EnableNamed(text, optionWord);
        count = race::RaceParameters::CountBarrierAttributes(settings);
    }
    CollisionWorldState::Reset(::nfs::world::VolatileCollisionWorld().root);
    RoadBarrierResolution::Resolve(reinterpret_cast<void*>(::nfs::world::VolatileRoadNetwork().bookkeeping));
}

} // namespace nfs::world

NFS_BIND_CODE(0x005dd090, nfs::world::BarrierScenerySettings::Apply);
NFS_DIAGNOSTIC_CODE(0x005dd090, nfs::world::BarrierScenerySettings::Apply);
