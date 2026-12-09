#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::ai {
struct AISpawnManager;
namespace spawn {
// Borrow the original three words. Capture each output at its native boundary,
// rather than taking a snapshot before Refresh/Random callbacks.
struct __attribute__((may_alias)) LocationArguments {
    short* volatile segment;
    signed char* volatile direction;
    unsigned* volatile position;
};
#if !defined(__x86_64__)
static_assert(sizeof(LocationArguments) == 12);
static_assert(offsetof(LocationArguments, position) == 8);

#endif

struct __attribute__((may_alias)) RoadSegment {
    unsigned short head;
    unsigned short tail;
    unsigned short count;
    short connection;
    unsigned char unk_08[2];
    unsigned char flags;
    unsigned char unk_0b[11];
};
static_assert(sizeof(RoadSegment) == 0x16);
static_assert(offsetof(RoadSegment, flags) == 0xa);

struct CandidateCacheStorage {
    static constexpr int capacity = 50;
    int segments[capacity];
    float reachCeiling;
    volatile int highWater;
    volatile int expireCursor;
    volatile int writeCursor;
    volatile int scanCursor;
};
static_assert(sizeof(int) == 4 && sizeof(float) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern CandidateCacheStorage candidateCacheStorage;
#endif

// The cache holds road-segment IDs. Selection reads only the low word;
// publication and expiry use the whole signed slot.
class CandidateCache {
public:
    static unsigned Refresh(unsigned incomingReply);
    static bool HasConnection(short segment);
    static constexpr int capacity = CandidateCacheStorage::capacity;
    static int* Slots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.segments;
#else
        return reinterpret_cast<int*>(0x0090d520u);
#endif
    }
    static float& ReachCeiling() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.reachCeiling;
#else
        return *reinterpret_cast<float*>(0x0090d640u);
#endif
    }
    static volatile int& HighWater() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.highWater;
#else
        return *reinterpret_cast<volatile int*>(0x0090d644u);
#endif
    }
private:
    static volatile int& ExpireCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.expireCursor;
#else
        return *reinterpret_cast<volatile int*>(0x0090d994u);
#endif
    }
    static volatile int& WriteCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.writeCursor;
#else
        return *reinterpret_cast<volatile int*>(0x0090d998u);
#endif
    }
    static volatile int& ScanCursor() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return candidateCacheStorage.scanCursor;
#else
        return *reinterpret_cast<volatile int*>(0x0090d99cu);
#endif
    }
    struct Scan;
    static void CaptureOrigin(Scan&);
    static const float* ReadShift(Scan&);
    static void TranslateOrigin(Scan&, const float*);
    static bool RejectWeight(const RoadSegment*);
    static void AddNearby(Scan&);
    static void ExpireDistant(Scan&);
    static void Publish(int segment);
};

class CandidateSelection {
public:
    static unsigned Find(AISpawnManager*, LocationArguments&, unsigned incomingReply);
private:
    struct Probe;
    static unsigned DrawSegment(LocationArguments&, int count, short*& heldSegment);
    static void PlaceNavigator(Probe&);
    static bool CapturePosition(Probe&);
    static unsigned AdmitPosition(Probe&);
    static unsigned DestroyNavigator(Probe&);
    static void RunProbe(void*);
    static void UnwindProbe(void*);
};
}
// Full EAX is forwarded; callers branch only on AL. Both native entries borrow
// their original frame, and the location front retains native RET12.
unsigned NFS_THISCALL GetSpawnLocation_42fa40(void*, volatile void*, volatile void*, volatile void*);
unsigned AISpawnManager_RefreshSpawnData();
}
