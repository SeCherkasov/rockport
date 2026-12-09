#include "game/sim/player/game_breaker.h"
#include "game/math/scalar/scalar_selection.h"

#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/cinematic_storage.h"
#include "game/sim/registered_interface.h"
#include "game/message/events/pursuit_breaker.h"
#include "game/sim/interface_registry.h"
#include "game/sim/player/local_player.h"

#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include <cstring>

namespace nfs::sim {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* face, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(face);
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
using Object = void* NFS_THISCALL(void*);
using Ask = unsigned char NFS_THISCALL(void*);
using Plain = void NFS_THISCALL(void*);
using Level = long double NFS_THISCALL(void*);
void* FindInterface(void* object, const void* key) {
    void* const registry = *reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(object) + 4u);
    return static_cast<InterfaceRegistry*>(registry)->Find(reinterpret_cast<unsigned>(key));
}

GameBreakerServices BreakerServices(LocalPlayer* player) {
    return {
        player,
        +[](void*) { return NFS_OBJ(bss_00988E04) != 0u; },
        +[](void* context) {
            void* const entity = static_cast<LocalPlayer*>(context)->Interface(0x2c);
            return Slot<Object>(entity, 0xc)(entity);
        },
        +[](void*) { return Global<void*>(CinematicDirectorAddress()) != nullptr; },
        +[](void*, void* vehicle) {
            return FindInterface(vehicle, CodeAddress<const void*>(0x004040e0u));
        },
        +[](void*, void* meter) -> math::Calculation {
            return Slot<Level>(meter, 0x8c)(meter);
        },
        +[](void*, void* meter, unsigned query) {
            constexpr unsigned slots[] = {0xbcu, 0x20u, 0x5cu};
            return Slot<Ask>(meter, slots[query])(meter) != 0;
        },
        +[](void*) { return NFS_OBJ(bss_00988E1C) != 0u; },
        +[](void*) { return NFS_OBJ(data_00901AE8); },
        +[](void*) { return NFS_OBJ(data_00901AE4); }};
}
GameBreakerTransition BreakerTransition(LocalPlayer* player) {
    return {player, +[](void* context, unsigned char on) {
        static_cast<LocalPlayer*>(context)->SetGameBreaker(on);
    }};
}

struct BreakerEvent {
    LocalPlayer* player;
    unsigned char on;
    volatile unsigned* argument;
    volatile int stage;
};
void ReleaseBreakerEvent(void* payload) {
    auto& state = *static_cast<BreakerEvent*>(payload);
    if (state.stage >= 0) {
        state.stage = -1;
        using Account = void(void*, unsigned);
        CodeAt<Account>(0x00627420u)(reinterpret_cast<void*>(*state.argument), 12u);
    }
}
void PublishBreakerEvent(void* payload) {
    auto& state = *static_cast<BreakerEvent*>(payload);
    using Allocate = void*(unsigned);
    void* const event = CodeAt<Allocate>(0x00627400u)(12u);
    *state.argument = reinterpret_cast<unsigned>(event);
    state.stage = 0;
    if (event != nullptr) {
        message::EPursuitBreaker::Construct(
            static_cast<message::EPursuitBreaker*>(event), state.on != 0u ? 1u : 0u);
    }
    state.player->gameBreakerEnabled = state.on;
    state.stage = -1;
}

typedef unsigned RawWord __attribute__((may_alias));
typedef float RawFloat __attribute__((may_alias));
}  // namespace

void* LocalPlayer::GetSettings() const {
    const int index = settingsIndex;
    if (index < 0) return nullptr;
    const unsigned holder = Global<unsigned>(NFS_AT(bss_0091CF90));
    const unsigned records = *reinterpret_cast<const volatile unsigned*>(holder + 0x10u);
    return reinterpret_cast<void*>(records + 0x80u + static_cast<unsigned>(index) * 0x14u);
}

void LocalPlayer::SetGameBreaker(unsigned char on) {
    volatile unsigned cell = on;
    SetGameBreakerArgument(cell);
}
void LocalPlayer::SetGameBreakerArgument(volatile unsigned& argument) {
    const unsigned char on = *reinterpret_cast<volatile unsigned char*>(&argument);
    if (on == gameBreakerEnabled) return;
    BreakerEvent state{this, on, &argument, -1};
    platform::RunWithRuntimeCleanup(PublishBreakerEvent, ReleaseBreakerEvent, &state);
}

bool LocalPlayer::IsGameBreakerClear() const { return gameBreakerEnabled == 0u; }

void LocalPlayer::ResetGameBreaker(unsigned full) {
    volatile unsigned cell = full;
    ResetGameBreakerArgument(cell);
}
void LocalPlayer::ResetGameBreakerArgument(volatile unsigned& full) {
    const unsigned char captured = *reinterpret_cast<volatile unsigned char*>(&full);
    const volatile float level = captured != 0u
        ? NFS_OBJ(sharedUnitAndBaseInterface, .unity) : NFS_OBJ(sharedFloatZero);
    full = 0u;
    gameBreakerLevel = level;
    SetGameBreakerArgument(full);
}

bool LocalPlayer::CanDoGameBreaker() {
    return CanUseGameBreaker(BreakerServices(this));
}

bool LocalPlayer::ToggleGameBreaker() {
    return ToggleGameBreakerState({gameBreakerEnabled, gameBreakerLevel},
                                  BreakerServices(this), BreakerTransition(this));
}

void LocalPlayer::AdvanceGameBreaker(float fall, float rise) {
    AdvanceGameBreakerArguments(fall, rise);
}
void LocalPlayer::AdvanceGameBreakerArguments(const volatile float& fall,
                                             const volatile float& rise) {
    AdvanceGameBreakerState({gameBreakerEnabled, gameBreakerLevel}, fall, rise,
                            BreakerServices(this), BreakerTransition(this));
}

bool LocalPlayer::CanDoForceFeedback() {
    void* const input = Interface(0x4c);
    Slot<Plain>(input, 0x14)(input);
    if (NFS_OBJ(data_008F86E0) == 0u) return false;
    void* const hub = NFS_OBJ(bss_0092C678);
    if (hub == nullptr) return false;
    void* const pause = FindInterface(hub, CodeAddress<const void*>(0x006200e0u));
    if (pause == nullptr || Slot<Ask>(pause, 8)(pause)) return false;
    void* const entity = Interface(0x2c);
    void* const vehicle = Slot<Object>(entity, 0xc)(entity);
    if (vehicle == nullptr) return false;
    void* const state = FindInterface(vehicle, CodeAddress<const void*>(0x00403770u));
    if (state == nullptr || Slot<Ask>(state, 0xc)(state)) return false;
    // Native push ECX supplies the initial contents of the query scratch.
    void* found = this;
    if (!static_cast<::nfs::sim::RegisteredInterface*>(vehicle)->FindAndPublishKey(
        ::nfs::CodeAddress(0x004040e0u), &found)) return false;
    return !Slot<Ask>(found, 0xbc)(found);
}

bool LocalPlayer::OnTask(unsigned task, float dt) {
    volatile unsigned cell = task;
    return OnTaskArguments(cell, dt);
}
bool LocalPlayer::OnTaskArguments(volatile unsigned& task, const volatile float& dt) {
    const unsigned capturedTask = task;
    if (capturedTask != taskToken) return false;
    void* const system = NFS_OBJ(bss_009885E0);
    task = 0u;
    if (system != nullptr) {
        const long double scale = *reinterpret_cast<const volatile float*>(
            reinterpret_cast<unsigned>(system) + 0x24u);
        if (scale > NFS_OBJ(rdata_008B01A4, .field_00)) {
            *reinterpret_cast<volatile RawFloat*>(&task) = static_cast<long double>(dt) / scale;
        }
    }
    const unsigned capturedDt = *reinterpret_cast<const volatile RawWord*>(&dt);
    float hudDt;
    std::memcpy(&hudDt, &capturedDt, sizeof(hudDt));
    UpdateHudArgument(*reinterpret_cast<const volatile RawWord*>(&hudDt));
    const unsigned rate = task;
    float ownedDt;
    std::memcpy(&ownedDt, &capturedDt, sizeof(ownedDt));
    float ownedRate;
    std::memcpy(&ownedRate, &rate, sizeof(ownedRate));
    AdvanceGameBreakerArguments(ownedDt, ownedRate);
    UpdateForceFeedback();
    return true;
}
}  // namespace nfs::sim

#endif

namespace nfs::sim {
namespace {
// Exact values of the retail F32 operands. Hex literals also prevent x87
// excess-precision constant folding from promoting the decimal spelling.
constexpr float kMilesPerHourPerMetrePerSecond = 0x1.1e55bp+1f;
constexpr float kDrainScale = 0x1.99999ap-4f;
}

bool CanUseGameBreaker(const GameBreakerServices& services) {
    return math::WithPrecision([&]<class Real>() {
        if (services.twoPlayers(services.context)) return false;
        void* const vehicle = services.vehicle(services.context);
        if (vehicle == nullptr || services.cinematicActive(services.context)) return false;
        void* const meter = services.meter(services.context, vehicle);
        if (meter == nullptr) return false;
        // The provider's result remains wide until the multiplication. Its
        // product is rounded in the current precision before the threshold.
        const Real measure = static_cast<Real>(services.measure(services.context, meter) * kMilesPerHourPerMetrePerSecond);
        if (measure < 30.0f) return false;
        if (services.rejectMeter(services.context, meter, 0)) return false;
        if (services.rejectMeter(services.context, meter, 1)) return false;
        return !services.rejectMeter(services.context, meter, 2);
    });
}

bool ToggleGameBreakerState(GameBreakerState state,
                            const GameBreakerServices& services,
                            const GameBreakerTransition& transition) {
    const bool allowed = CanUseGameBreaker(services);
    if (state.enabled != 0u) {
        transition.setEnabled(transition.context, 0);
        return true;
    }
    if (allowed && state.level > 0.0f) {
        transition.setEnabled(transition.context, 1);
        return true;
    }
    return false;
}

void AdvanceGameBreakerState(GameBreakerState state,
                             const volatile float& fall,
                             const volatile float& rise,
                             const GameBreakerServices& services,
                             const GameBreakerTransition& transition) {
    math::WithPrecision([&]<class Real>() {
        if (CanUseGameBreaker(services)) {
            void* const subject = services.vehicle(services.context);
            if (subject != nullptr) {
                void* const meter = services.meter(services.context, subject);
                if (meter != nullptr) {
                    const math::Calculation raw = services.measure(services.context, meter);
                    const unsigned char enabled = state.enabled;
                    const volatile Real measure = static_cast<Real>(raw * kMilesPerHourPerMetrePerSecond);
                    if (enabled != 0u) {
                        if (!services.drainDisabled(services.context)) {
                            const Real change = static_cast<Real>(rise) * Real(kDrainScale);
                            const volatile float lowered = static_cast<Real>(state.level) - change;
                            state.level = math::Larger(lowered, 0.0f);
                        }
                    } else if (measure > services.rechargeThreshold(services.context)) {
                        const Real change = static_cast<Real>(fall) /
                            static_cast<Real>(services.rechargeSeconds(services.context));
                        const volatile float raised = change + static_cast<Real>(state.level);
                        state.level = math::Smaller(raised, 1.0f);
                    }
                    if (!(state.level <= 0.0f)) return;
                }
            }
        }
        transition.setEnabled(transition.context, 0);
    });
}

namespace {
struct OwnerTransition {
    GameBreakerOwner& owner;
    const GameBreakerEventSink& events;

    GameBreakerTransition View() {
        return {this, +[](void* context, unsigned char on) {
            auto& operation = *static_cast<OwnerTransition*>(context);
            operation.owner.SetEnabled(on, operation.events);
        }};
    }
};
}  // namespace

void GameBreakerOwner::SetEnabled(unsigned char on, const GameBreakerEventSink& events) {
    if (on == enabled) return;
    events.publish(events.context, on);
    enabled = on;
}

bool GameBreakerOwner::CanDo(const GameBreakerServices& services) const {
    return CanUseGameBreaker(services);
}

bool GameBreakerOwner::Toggle(const GameBreakerServices& services,
                              const GameBreakerEventSink& events) {
    OwnerTransition operation{*this, events};
    return ToggleGameBreakerState({enabled, level}, services, operation.View());
}

void GameBreakerOwner::Advance(const volatile float& fall, const volatile float& rise,
                               const GameBreakerServices& services,
                               const GameBreakerEventSink& events) {
    OwnerTransition operation{*this, events};
    AdvanceGameBreakerState({enabled, level}, fall, rise, services, operation.View());
}
}  // namespace nfs::sim
