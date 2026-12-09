#include "game/lua/bindings/native_race_startup.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
namespace nfs::lua {
// 60DBD0 racer loop: hold the getter table across F32 publication, but obtain
// the setter table again after the read callback. Equal/unordered keeps bits.
void ApplyStartupRacer(const void* owner, volatile unsigned& scratch, unsigned index,
                       const StartupSource& source) {
    void* const ctx = source.context;
    const unsigned key = source.racerKey(ctx, source.current(ctx), index);
    if (!key) return;
    void* const controls = source.controls(ctx, key);
    if (!controls) return;
    const void* const parameters = source.current(ctx)->parameters;
    const int kind = parameters ? source.raceType(ctx, parameters) : -1;
    source.setFlagIfPresent(ctx, controls, kind == 2 ? 1 : 0);
    StartupValueControl* const value = source.valueControl(ctx, controls);
    if (!value) return;
    const int floor = std::bit_cast<int>(source.attribute(ctx, owner, 0xe4211f4fu));
    volatile math::Calculation wideFloor = floor;
    StartupValueTable* const table = value->table;
    scratch = std::bit_cast<unsigned>(math::StoreCalculation32(wideFloor));
    const math::Calculation current = table->read(value);
    const unsigned rawFloor = scratch;
    const unsigned selected = current > std::bit_cast<float>(rawFloor) ?
        std::bit_cast<unsigned>(math::StoreCalculation32(current)) : rawFloor;
    value->table->set(value, selected);
}
void StartScriptRace(const void* owner, volatile unsigned& scratch,
                     const StartupSource& source) {
    void* const ctx = source.context;
    source.prepare(ctx);
    unsigned laps = source.attribute(ctx, source.current(ctx)->parameters, 0xc64bc341u);
    if (std::bit_cast<int>(source.attribute(ctx, owner, 0x5e161bbau)) > 0)
        laps = source.attribute(ctx, owner, 0x5e161bbau);
    StartupRace* target = source.current(ctx);
    bool store = true;
    if (target && target->parameters) {
        if (source.raceType(ctx, target->parameters) == 2) {
            source.current(ctx)->lapCount = 0;
            store = false;
        } else target = source.current(ctx);
    }
    if (store) target->lapCount = laps;
    const char* const name = source.name(ctx, source.current(ctx)->parameters);
    if (name && *name) {
        StartupRace* const held = source.current(ctx);
        held->nameHash = source.hashName(ctx, name);
    } else source.current(ctx)->nameHash = 0;
    if (source.demoTrack(ctx, source.current(ctx)->parameters)) source.resetBarriers(ctx);
    source.applyBarriers(ctx, source.current(ctx));
    source.startedEvent(ctx, scratch);
    source.determineLength(ctx, source.current(ctx));
    source.initializeCatchUp(ctx, source.current(ctx));
    for (unsigned i=0; std::bit_cast<int>(i) <
         static_cast<volatile StartupRace*>(source.current(ctx))->racerCount; ++i)
        ApplyStartupRacer(owner, scratch, i, source);
    if (source.screenIsUp(ctx)) source.fadeEvent(ctx, scratch);
}
}
