#include "game/sim/game_speed.h"
#include "game/math/precision_arithmetic.h"
#include "game/sim/quick_game_computation.h"
#include "game/sim/quick_game_time_interpolation.h"

#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/sim/interface_index_storage.h"
#include "game/sim/quick_game.h"
#include "game/sim/quick_game_time_interpolation.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sim {
namespace {
template<class T> T volatile& Global(unsigned address) {
    return *reinterpret_cast<T volatile*>(address);
}
template<class T> T volatile& At(void* object, unsigned offset) {
    return *reinterpret_cast<T volatile*>(reinterpret_cast<unsigned>(object) + offset);
}
}
float QuickGame::ManageTime(float step, float current) {
    return ManageTimeArguments(step, current);
}
float QuickGame::ManageTimeArguments(const float& step, float& current) {
    const QuickGameTimeServices services{
        nullptr,
        +[](void*) { return ::nfs::sim::GameSpeedOverride(); },
        +[](void*) -> void* {
            if (Global<unsigned>(RegisteredInterfaceIndices::Address(kWorldPlayerCountOffset)) == 0u)
                return nullptr;
            return At<void*>(Global<void*>(RegisteredInterfaceIndices::Address(kWorldPlayerWordsOffset)), 0);
        },
        +[](void*) {
            void* const owner = NFS_OBJ(bss_00919650, .field_40);
            return owner != nullptr ? At<float>(owner, 0xcc) : 1.0f;
        },
        +[](void*) { return NFS_OBJ(bss_00988E04) == 1u; },
        +[](void*) { return Global<void*>(CinematicDirectorAddress()) != nullptr; },
        +[](void*, void* player) {
            using Ask = unsigned char NFS_THISCALL(void*);
            return At<Ask*>(At<void*>(player, 0), 0x40)(player) != 0;
        }};
    return ManageQuickGameTime(recoveringTime, step, current, services);
}
}  // namespace nfs::sim

#endif

namespace nfs::sim {
void SetGameSpeedPercent(float& overrideValue, int percent, float scale) {
    overrideValue = math::WithPrecision([&]<class Real>() {
        return math::StoreCalculation32(math::IntegerFloatProduct<Real>(percent, scale));
    });
}

float ManageQuickGameTime(unsigned char volatile& recoveringTime,
                         const float& step, float& current,
                         const QuickGameTimeServices& services) {
    const float override = services.speedOverride(services.context);
    if (override != 1.0f) return services.speedOverride(services.context);
    void* const player = services.firstPlayer(services.context);
    volatile float target = services.timeTarget(services.context);
    if (services.twoPlayers(services.context)) return 1.0f;
    double rate;
    if (target < 1.0f) {
        if (!(target > 0.01f)) target = 0.01f;
        else target = target;
        rate = 0.0;
        recoveringTime = 0;
    } else if (!services.cinematicActive(services.context)) {
        if (player != nullptr && services.playerGameBreaker(services.context, player)) {
            rate = 2.0;
            recoveringTime = 1;
            target = 0.25f;
        } else if (recoveringTime != 0 &&
                   static_cast<const volatile float&>(current) < 1.0f) {
            rate = 0.5;
            target = 1.0f;
        } else {
            target = 1.0f;
            rate = 0.0;
            recoveringTime = 0;
        }
    } else {
        target = 1.0f;
        rate = 0.0;
        recoveringTime = 0;
    }
    if (target == static_cast<const volatile float&>(current))
        return static_cast<const volatile float&>(current);
    if (!(rate > 0.0)) {
        static_cast<volatile float&>(current) = target;
        return static_cast<const volatile float&>(current);
    }
    return InterpolateGameTime(step, current, target, rate);
}
}  // namespace nfs::sim
