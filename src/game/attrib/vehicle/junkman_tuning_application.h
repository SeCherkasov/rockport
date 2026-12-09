#pragma once

namespace nfs::attrib {
struct CollectionHandle;

// Apply a requested three-component tuning to a copy, committing only after
// every slot accepts its share. The incoming triple cell is borrowed until
// the copy and both bounds have been obtained.
class JunkmanTuningApplication final {
public:
    static bool __attribute__((naked)) Apply(CollectionHandle* target,
                                            const void* wanted);

private:
    struct Application;
    static bool ApplyArguments(volatile unsigned* arguments);
    static void Complete(void* payload);
    static void ReleaseOnUnwind(void* payload);
    static void InitializeWork(Application& application);
    static bool ReadBounds(Application& application);
    static void ResolvePositions(Application& application);
    static bool ApplySlots(Application& application);
    static void Finish(Application& application, bool applied);
    static bool ResolveSlotBlend(unsigned slot, const volatile float* positions,
                                  volatile float& rounded);
    static float __attribute__((naked)) PositionFromWords(
        unsigned value, unsigned low, unsigned high);
    static long double __attribute__((naked)) CeilShareWord(unsigned share);
    static unsigned char __attribute__((naked)) ApplySlotWords(
        CollectionHandle* target, unsigned slot, int level, unsigned share);
};
}  // namespace nfs::attrib
