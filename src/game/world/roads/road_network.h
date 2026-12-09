#pragma once

#include "core/original.h"

namespace nfs::ai { struct WRoadSegment; }

namespace nfs::world {
struct WRoadNav;
struct RoadJunction;
struct RoadSegmentConnection;

// Race overrides on the network's segment and shortcut tables.
class RoadNetwork final {
public:
    static const ai::WRoadSegment* SegmentAt(int index);
    static RoadSegmentConnection* FindAttachedDirectionalSegment(
        const RoadJunction* junction, unsigned short excludingCode); // 766680, cdecl2
    // 7749C0 ignores incoming ECX, borrows two stack words, full EAX/RET8.
    static int NFS_STDCALL RightMostTrafficEntrance(unsigned nodeIndex,
        unsigned arrivalIndex) __attribute__((naked, noipa));
    static void ResetRaceSegments();                       // 7651A0
    static void NFS_STDCALL LinkRaceSegments(int first, int second); // 7651F0
    static void NFS_STDCALL MarkRacePath(WRoadNav* path);    // 765240
    static void ResetShortcuts();                          // 7652F0
    static unsigned ResetBarriers();                       // 7653B0, full EAX
    static void ResolveShortcuts();                        // 788890
    static unsigned char NFS_STDCALL SegmentShortcutNumber(const void* segment); // 7661A0

private:
    struct TrafficEntrance;
    static int SelectTrafficEntrance(const volatile unsigned*, TrafficEntrance*)
        __attribute__((noipa, force_align_arg_pointer));
    struct ShortcutResolution;
    static void ResolveShortcutRoads(void* payload);
    static void ReleaseShortcutNavigator(void* payload);
    static void MarkShortcutSegments();
    static void MarkIncomingPath(volatile unsigned* ownerOrCount);
};
} // namespace nfs::world
