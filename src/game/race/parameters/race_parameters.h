#pragma once

#include "core/original.h"
#include "game/math/calculation.h"
#include "game/race/parameters/packed_race_record.h"
#if !defined(__x86_64__)
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/instances/attrib.h"
#else
namespace nfs::attrib {
class GameplayVault;
struct CollectionHandle;
template<unsigned Key> unsigned NFS_THISCALL ValueCount(CollectionHandle*);
}
#endif

#include <cstddef>

namespace nfs::race {

// The native route queries borrow these two caller words across callbacks.
struct __attribute__((may_alias)) RoutePointArguments {
    volatile unsigned index;
    unsigned* volatile destination;
};
static_assert(offsetof(RoutePointArguments, index) == 0);
#if !defined(__x86_64__)
static_assert(offsetof(RoutePointArguments, destination) == 4);
static_assert(sizeof(RoutePointArguments) == 8);
#endif

// Database-backed race settings. A packed record bypasses attribute loading
// only in the readers whose original contract provides that fast path.
struct __attribute__((may_alias)) RaceParameters {
    static attrib::CollectionHandle* NFS_THISCALL ReadGameplayObject(const RaceParameters*) __attribute__((noipa));
#if defined(__x86_64__)
    const void* vtable;
#else
    unsigned vtable;
#endif
    PackedRaceRecord* record;
    ::nfs::attrib::CollectionHandle* attributes;
    attrib::GameplayVault* firstPending;
    attrib::GameplayVault* secondPending;

    RaceParameters* Initialize(unsigned collectionKey, PackedRaceRecord* packed);
    void Destroy();
    RaceParameters* Delete(unsigned flags);
    ::nfs::attrib::CollectionHandle* EnsureAttributes();

    unsigned ReadStartPosition(unsigned* out) const;
    unsigned ReadStartHeading(unsigned* out) const;
    unsigned ReadFinishPosition(unsigned* out) const;
    unsigned ReadFinishHeading(unsigned* out) const;
    static unsigned NFS_THISCALL ReadStartPositionEntry(const RaceParameters*, unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ReadStartHeadingEntry(const RaceParameters*, unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ReadFinishPositionEntry(const RaceParameters*, unsigned*)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ReadFinishHeadingEntry(const RaceParameters*, unsigned*)
        __attribute__((naked, noipa));
    void* ReadRoutePoint(unsigned index, unsigned* out) const;
    static void* NFS_THISCALL ReadRoutePointEntry(
        const RaceParameters* parameters, unsigned index, unsigned* out)
        __attribute__((naked, noipa));
    void* ReadRouteHeading(unsigned index, unsigned* out) const;
    static void* NFS_THISCALL ReadRouteHeadingEntry(
        const RaceParameters*, unsigned index, unsigned* out)
        __attribute__((naked, noipa));
    void BoundingBox(float* low, float* high) const;
    void PackRecord(PackedRaceRecord* out) const;
    int RaceType() const;

    bool DependenciesReady() const;
    static unsigned NFS_THISCALL DependenciesReadyEntry(const RaceParameters*)
        __attribute__((noipa, force_align_arg_pointer));

    void Refresh() const;
    static void NFS_THISCALL RefreshEntry(RaceParameters* parameters);
    const void* Attribute(unsigned key, int index, unsigned width) const;
    template<class T> T Read(unsigned key, int index = 0) const {
        Refresh();
        return *static_cast<const T*>(Attribute(key, index, sizeof(T)));
    }
    template<unsigned Key> unsigned Count() const {
        Refresh();
        return ::nfs::attrib::ValueCount<Key>(attributes);
    }
    unsigned char ReadFlag(unsigned key, unsigned bit) const;
    unsigned CollectionKey() const;
    unsigned char IsCollectorsEdition() const;
    long double ForceHeatLevel() const;
    void* Shortcut(int index) const;
    void* LinkedRoute(int index) const;
    const char* BarrierName(int index) const;
    unsigned char BarrierHasPrefix(int index) const;
    void* Activity() const;
    void* OpponentCharacter(int index) const;
    int RegionIndex() const;
    bool RecordBit() const;
    math::Calculation CashValue() const;
    int RecordInteger() const;
    math::Calculation RecordScalar() const;
    unsigned NameHash() const;
    int BandIndex() const;
    int PackedInteger() const;
    math::Calculation NormalizedScalar() const;
    int BandIndexOrCops() const;
    unsigned EventHash() const;
    float RaceLengthMeters() const;
    int LapCount() const;
    const char* EventID() const;
    // Unlock-all can return before touching a null parameters pointer.
    static unsigned char IsAvailable(void* parameters, int kind);

    float TimeLimit() const { return Read<float>(0x7585f041u); }
    float StartTime() const { return Read<float>(0x839602abu); }
    float CatchUpIntegral() const { return Read<float>(0x4545ab74u); }
    float CatchUpDerivative() const { return Read<float>(0x515aa4e4u); }
    const char* CatchUpSkill() const { return Read<const char*>(0x8069b5a9u); }
    const char* CatchUpSpread() const { return Read<const char*>(0xa18a07bau); }
    unsigned char CatchUpOverride() const { return Read<unsigned char>(0x9eb17c1eu); }
    unsigned char CatchUpEnabled() const { return Read<unsigned char>(0x10db04e6u); }
    unsigned char OverrideOpponents() const { return ReadFlag(0xff5ee5d6u, 5u); }
    unsigned char CheckpointsVisible() const { return Read<unsigned char>(0x2ad67092u); }
    unsigned KnockoutsPerLap() const;
    static unsigned NFS_THISCALL KnockoutsPerLapEntry(const RaceParameters* parameters);
    unsigned BarrierCount() const;
    unsigned RoutePointCount() const;
    // These providers receive the live attributes after an existing refresh.
    static unsigned NFS_THISCALL CountBarrierAttributes(attrib::CollectionHandle* attributes);
    static unsigned NFS_THISCALL CountRoutePointAttributes(attrib::CollectionHandle* attributes);
    unsigned char ClosedRoute() const { return ReadFlag(0x6a9a6f5bu, 8u); }
    unsigned char CopsEnabled() const { return ReadFlag(0x3918e889u, 11u); }

private:
    unsigned DependencyReadinessReply() const;
    struct __attribute__((may_alias)) GeometryOutputArguments {
        unsigned* volatile destination;
    };
#if !defined(__x86_64__)
    static_assert(sizeof(GeometryOutputArguments) == 4);
#endif
    static_assert(offsetof(GeometryOutputArguments, destination) == 0);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        ReadEndpointBorrowed(const RaceParameters*, const GeometryOutputArguments*,
                             unsigned attributeKey, bool heading);
    static void* __attribute__((noipa, force_align_arg_pointer))
        ReadRoutePointBorrowed(const RaceParameters*, const RoutePointArguments*);
    static void* __attribute__((noipa, force_align_arg_pointer))
        ReadRouteHeadingBorrowed(const RaceParameters*, const RoutePointArguments*);
};
#if !defined(__x86_64__)
static_assert(offsetof(RaceParameters, record) == 4);
static_assert(offsetof(RaceParameters, attributes) == 8);
static_assert(offsetof(RaceParameters, firstPending) == 0x0c);
static_assert(offsetof(RaceParameters, secondPending) == 0x10);
static_assert(sizeof(RaceParameters) == 0x14);
#endif

}  // namespace nfs::race
