#include "game/array/car_sound_state_update.h"
#include "game/math/vectors/vector_arithmetic.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/f32_nan_selection.h"
#include <bit>

namespace nfs::array {
namespace {
void UpdateBase(CarSoundManager& manager, unsigned rawStep,
                const CarSoundUpdateSource& source) {
    if (manager.enabled == 0)
        return;
    const volatile unsigned step = rawStep;
    if (source.paused() == 0) {
        math::WithPrecision([&]<class Real>() {
            const unsigned loaded = step;
            volatile math::Calculation value = static_cast<math::Calculation>(
                std::bit_cast<float>(loaded));
            const unsigned saved = step;
            const unsigned memory = manager.elapsedBits;
            const auto sum = math::RoundCalculation<Real>(
                value + static_cast<math::Calculation>(std::bit_cast<float>(memory)));
            manager.lastStepBits = saved;
            const float narrowed = static_cast<float>(sum);
            manager.elapsedBits = math::SelectLoadedFloatNaN(
                loaded, memory, std::bit_cast<unsigned>(narrowed));
        });
    } else {
        manager.lastStepBits = 0;
    }
    CarSoundState* state = manager.head;
    if (state == nullptr)
        return;
    const unsigned capturedStep = step;
    do {
        state->table->update(state, capturedStep);
        state = state->next;
    } while (state != nullptr);
}
}
void UpdateCarSoundStates(CarSoundManager& manager, unsigned rawStep,
                          const CarSoundUpdateSource& source) {
    auto* cursor = *source.connections;
    while (cursor != *source.connections + *source.connectionCount) {
        CarSoundConnection* const entry = *cursor;
        if (entry->active != 0) {
            CarSoundCar* const car = entry->car;
            if (car != nullptr) {
                const unsigned kind = manager.kind;
                if (car->kind == kind) {
                    CarSoundState* state = manager.head;
                    while (state != nullptr &&
                           (state->active == 0 || state->car != car))
                        state = state->next;
                    bool watch = true;
                    if (car->audible == 0) {
                        if (kind != 1 && kind != 2) {
                            watch = false;
                        } else {
                            void* const world = *source.world;
                            watch = world != nullptr && source.worldActive(world) != 0;
                        }
                    }
                    if (!watch) {
                        if (state != nullptr)
                            state->table->drop(state);
                    } else {
                        int chosen = 0;
                        audio::PickBetterListener(car->position, 1, &chosen,
                                                  source.listeners);
                        const auto distance = math::Distance3(
                            car->position, source.listeners.points[chosen]);
                        const bool near = distance < manager.range;
                        if (state != nullptr) {
                            if (!near)
                                state->table->drop(state);
                        } else if (near) {
                            CarSoundState* const made = manager.table->create(&manager, car);
                            if (made != nullptr &&
                                !(manager.kind == 2 && source.userMode() == 1))
                                made->table->attach(made, car);
                        }
                    }
                }
            }
        }
        ++cursor;
    }
    UpdateBase(manager, rawStep, source);
}
} // namespace nfs::array
