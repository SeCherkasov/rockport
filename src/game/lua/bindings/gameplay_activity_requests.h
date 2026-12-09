#pragma once

namespace nfs::lua {

// Gameplay requests own event creation; the event arena retains queued storage.
class GameplayActivityRequests final {
public:
    static void __attribute__((naked, noipa)) EnterTrigger(unsigned trigger);
    static void __attribute__((naked, noipa)) ExitTrigger(unsigned trigger);
    static void Pause();
    static void ReturnToCarLot();
    static void ReturnToSafeHouse();
    static void Fade();
    static void __attribute__((naked, noipa)) ReloadWorld(unsigned region);

private:
    enum class EventKind : unsigned { EnterTrigger, ExitTrigger, ReloadWorld, Pause, Frontend, Fade };
    struct Request;
    static void ConstructRequest(void* payload);
    static void UnwindRequest(void* payload);
    static void __attribute__((noipa)) CreateIncoming(
        unsigned volatile* actual, EventKind kind);
    enum class FrontendDestination : int { SafeHouse = 2, CarLot = 5 };
    static void RequestFrontend(FrontendDestination destination, const char* package);
};

} // namespace nfs::lua
