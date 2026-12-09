#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/original_data/objects.h"
#include "game/ai/racing/race_action_speed.h"
#include "game/ai/racing/race_speed_policy.h"
#include "game/math/legacy/table.h"
#include "game/ai/legacy/getspeedlimit.h"

namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
void* NFS_THISCALL GetValuePtr(void*, unsigned, int);
}
namespace nfs::ai {
long double NFS_THISCALL GetSpeed_409ed0(void*);
using namespace race_speed;
namespace {
bool DriverEnhanced(AIActionRace& action) {
    Driver* driver = Driving(action);
    if (driver->table->mode(driver) == nullptr) return false;
    driver = Driving(action);
    void* const car = driver->table->mode(driver);
    return static_cast<Mode*>(car)->table->enhanced(car) != 0;
}
RaceSpeedSource SpeedSource(AIActionRace& action) {
    return {&action, Live(action.maximumSpeed), Live(action.minimumGrip), Live(action.maximumGrip),
        Live(action.engagedWithOpponent), Live(action.fleePursuitGoal),
        [](void* p) -> void* { auto* d = Driving(*static_cast<AIActionRace*>(p)); return d->table->navigator(d); },
        [](void*, void* nav) { return Live(static_cast<world::WRoadNav*>(nav)->field_2c0) != 0; },
        [](void*, float skill) -> math::Calculation { return math::TableGetValue_6533b0(reinterpret_cast<void*>(NFS_AT(data_008EB420)), skill); },
        [](void*, float road, float low, float fraction, float high) -> math::Calculation { return GetSpeedLimit(road, low, fraction, high); },
        [](void* p, float* out) { auto* b = BodyOf(*static_cast<AIActionRace*>(p)); b->table->heading(b, out); },
        [](void*, void* nav) -> const float* { return reinterpret_cast<const float*>(&static_cast<world::WRoadNav*>(nav)->field_bc); },
        [](void* p) -> void* { auto* d = Driving(*static_cast<AIActionRace*>(p)); return d->table->target(d); },
        [](void*, void* target) -> const float* { return static_cast<Target*>(target)->position; },
        [](void* p) -> const float* { return reinterpret_cast<const float*>(&static_cast<AIActionRace*>(p)->field_68); },
        [](void*, void* nav) -> const float* { return static_cast<world::WRoadNav*>(nav)->position; },
        [](void* p) { auto* b = BodyOf(*static_cast<AIActionRace*>(p)); return b->table->position(b); },
        [](void*, void* target) -> const float* {
            void* found;
            if (CodeAt<FindFn>(0x0040e240u)(target, &found) == 0) return nullptr;
            auto* leader = static_cast<Driver*>(found);
            return static_cast<world::WRoadNav*>(leader->table->navigator(leader))->position;
        },
        [](void*, void* target) -> math::Calculation { return GetSpeed_409ed0(target); },
        [](void* p) {
            auto* d = Driving(*static_cast<AIActionRace*>(p));
            void* attributes = d->table->attributes(d);
            return static_cast<AttributeCap*>(static_cast<AttributeHandle*>(attributes)->data)->speed;
        },
        [](void* p) { return DriverEnhanced(*static_cast<AIActionRace*>(p)); },
        [](void* p) {
            auto* d = Driving(*static_cast<AIActionRace*>(p));
            void* const attributes = d->table->attributes(d);
            const void* found = attrib::GetValuePtr(attributes, 0xec57e16bu, 0);
            if (!found) found = Named<decltype(attrib::DefaultValuePtr)>(&attrib::DefaultValuePtr)(4u);
            return *static_cast<const volatile unsigned*>(found);
        },
        [](void*) { RaceState* const race = CurrentRace(); return race != nullptr && Live(race->enhanced) != 0; }
    };
}
} // namespace
long double AIActionRace::GetPotentialSpeed(volatile RaceSpeedArguments& arguments) {
    const auto source = SpeedSource(*this);
    const RaceSpeedTuning tuning{Scalar(NFS_AT(rdata_0089098C)), Scalar(NFS_AT(rdata_008910C8)),
                                 Scalar(NFS_AT(rdata_008910C0)), Scalar(NFS_AT(rdata_008910B8))};
    return PotentialRaceSpeed(arguments, source, tuning);
}
} // namespace nfs::ai
