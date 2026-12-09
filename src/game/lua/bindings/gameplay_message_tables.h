#pragma once

namespace nfs::lua {
struct ValueStack;

// Each table is published in key/value/store order. Callbacks may change the
// second original formal before its native capture point.
class GameplayMessageTables {
public:
    static void __attribute__((naked, noipa)) EngineRev(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) AudioReflection(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) BreakerStopCops(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) TrafficSpeed(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) GameplayMoment(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) ControlPathfinder(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) Finished(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) RaceTime(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) SpeechStatus(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) SpawnCop(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) MilestoneProgress(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) MilestoneReached(ValueStack*, void* message);
    static void __attribute__((naked, noipa)) SimTick(ValueStack*, void* message);
    static unsigned __attribute__((naked, noipa)) EnterSafeHouse(ValueStack*, void* message);
    static unsigned __attribute__((naked, noipa)) NISComplete(ValueStack*, void* message);
    static unsigned __attribute__((naked, noipa)) ChallengePassed(ValueStack*, void* message);
    static unsigned __attribute__((naked, noipa)) Timer(ValueStack*, void* message);
private:
    struct Arguments;
    static unsigned PublishTextIncoming(const volatile Arguments*, const char* key);
    static unsigned __attribute__((noipa)) EnterSafeHouseIncoming(const volatile Arguments*);
    static unsigned __attribute__((noipa)) NISCompleteIncoming(const volatile Arguments*);
    static unsigned __attribute__((noipa)) ChallengePassedIncoming(const volatile Arguments*);
    static unsigned __attribute__((noipa)) TimerIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) EngineRevIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) AudioReflectionIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) BreakerStopCopsIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) TrafficSpeedIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) GameplayMomentIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) ControlPathfinderIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) FinishedIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) RaceTimeIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) SpeechStatusIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) SpawnCopIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) MilestoneProgressIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) MilestoneReachedIncoming(const volatile Arguments*);
    static void __attribute__((noipa)) SimTickIncoming(const volatile Arguments*);
};
} // namespace nfs::lua
