#pragma once
#if defined(__x86_64__)
#include "game/lua/bindings/native_race_startup.h"
#else

namespace nfs::lua {
// Starts a configured race and publishes its per-racer startup settings.
class ScriptRaceStartup final {
public:
    static void Start(void* context);
    static void* SetActivity(void* activity);

private:
    struct Session;
    struct PendingEvent;
    static void StartIncoming(volatile unsigned* context);
    static void PrepareSystems();
    static void SettleRaceSettings(Session& session);
    static void ApplyRacerSettings(Session& session);
    static void ApplyRacer(Session& session, unsigned index);
    static void PublishStartedEvent(volatile unsigned* original);
    static void PublishFadeEvent(volatile unsigned* original);
    static void ConstructStartedEvent(void* context);
    static void ConstructFadeEvent(void* context);
    static void CancelEvent(void* context);
};
} // namespace nfs::lua

#endif
