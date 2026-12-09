#include "game/world/streaming/track_streamer_readiness.h"
#include "game/sim/bound_interface_registry.h"
#include "game/world/roads/trackstreamer.h"
#include "game/race/status/race_status.h"
#include "game/race/racers/racer_gameplay.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/parameters/race_parameters.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::race {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> volatile T& Borrowed(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
RacerInfo* NextRacer(RacerInfo* racer) {
    return reinterpret_cast<RacerInfo*>(Address(racer) + sizeof(RacerInfo));
}
float Constant(unsigned address) { return Borrowed<float>(address); }
struct __attribute__((may_alias)) RacerOwnerPair { unsigned racer; void* owner; };
struct __attribute__((may_alias)) OwnerInterfaces { unsigned unk_00; void* interfaces; };
using RetireSlot = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) SlotTable { unsigned unk_00[27]; RetireSlot* retire; };
using BusySlot = unsigned char NFS_THISCALL(void*);
struct __attribute__((may_alias)) LoadingTable { unsigned unk_00[6]; BusySlot* busy; };
static_assert(sizeof(RacerOwnerPair) == 8);
static_assert(offsetof(OwnerInterfaces, interfaces) == 4);
static_assert(offsetof(SlotTable, retire) == 0x6c);
static_assert(offsetof(LoadingTable, busy) == 0x18);
}

void RaceStatus::ServiceBinTransition() {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    const unsigned phase = fields.racePhase;
    if (phase == 1 && fields.binTransitionRequested != 0) {
        fields.binEntryPending = 1;
        fields.binTransitionRequested = 0;
    }
    if (phase == 0 && fields.binEntryPending != 0) {
        // The active shell's bin byte is the existing cross-module boundary.
        const unsigned shell = Borrowed<unsigned>(NFS_AT(bss_0091CF90));
        const unsigned profile = Borrowed<unsigned>(shell + 0x10u);
        volatile unsigned number = Borrowed<unsigned char>(profile + 0xb0u);
        EnterBin(number);
        fields.binEntryPending = 0;
    }
    if (fields.racePhase == 0) {
        const unsigned pending = fields.pendingActivity;
        using Drop = unsigned char NFS_THISCALL(void*, void*, unsigned);
        if (pending != 0 && CodeAt<Drop>(0x005ebc80)(
                attrib::GameplayManager::Current(), reinterpret_cast<void*>(pending), 0) != 0)
            fields.pendingActivity = 0;
    }
}

void RaceStatus::StepRacers(volatile unsigned& step, int count) {
    int drivers = 0;
    RacerInfo* racer = racers;
    for (int remaining = count; remaining != 0; --remaining) {
        if (static_cast<volatile RacerInfo*>(racer)->driver != nullptr) ++drivers;
        racer = NextRacer(racer);
    }
    volatile float weightedProgress = 0.0f;
    volatile float totalWeight = 0.0f;
    racer = racers;
    for (int remaining = count; remaining != 0; --remaining) {
        // Native 602D60 rereads the caller word on every iteration.
        const unsigned encodedStep = step;
        racer->UpdateProgress(__builtin_bit_cast(float, encodedStep));
        auto& record = *static_cast<volatile RacerInfo*>(racer);
        if (record.racerHandle != 0) {
            const float progress = record.distancePercent;
            float weighted = weightedProgress;
            float total = totalWeight;
            AccumulateRaceProgress(weighted, total, drivers, record.driver != nullptr, progress);
            weightedProgress = weighted;
            totalWeight = total;
        }
        racer = NextRacer(racer);
    }
    static_cast<volatile RaceStatus*>(this)->catchUp.averageRaceProgress =
        RaceProgressAverage(weightedProgress, totalWeight);
    SortStandings();
    racer = racers;
    for (int remaining = count; remaining != 0; --remaining) {
        RacerInfo::RecordProgressSplit(racer);
        racer = NextRacer(racer);
    }
}

void RaceStatus::RetireExpiredRacer(RacerInfo* racer) {
    auto& record = *static_cast<volatile RacerInfo*>(racer);
    if (record.driver != nullptr || record.finished != 0) return;
    const unsigned handle = record.racerHandle;
    if (handle == 0) return;
    // Native captures count before the base, then performs a wrapped scale8.
    const unsigned count = ::nfs::sim::ReadBoundInterfaceCount();
    const unsigned base = ::nfs::sim::ReadBoundInterfaceDataWord();
    auto* const pair = static_cast<RacerOwnerPair*>(stl::FindPairByKey_5d51f0(
        reinterpret_cast<void*>(base), reinterpret_cast<void*>(base + count * 8u), handle));
    if (pair == nullptr) return;
    void* const owner = static_cast<volatile RacerOwnerPair*>(pair)->owner;
    if (owner == nullptr) return;
    void* const interfaces = static_cast<volatile OwnerInterfaces*>(owner)->interfaces;
    void* const found = stl::SortedFindValue8(interfaces, CodeAddress(0x004040e0));
    if (found == nullptr) return;
    const auto* const table = Borrowed<const SlotTable*>(Address(found));
    table->retire(found, 1);
}

void RaceStatus::ExpireRaceTime(volatile unsigned& scratch) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (fields.timeExpired != 0) return;
    const long double remaining = RemainingTime();
    if (!(remaining <= static_cast<long double>(Constant(NFS_AT(sharedFloatZero))))) return;
    PostExpiredTime(scratch);
    const int count = fields.racerCount;
    fields.timeExpired = 1;
    if (count <= 0) return;
    unsigned index = 0;
    RacerInfo* racer = racers;
    do {
        RetireExpiredRacer(racer);
        ++index;
        racer = NextRacer(racer);
    } while (__builtin_bit_cast(int, index) < fields.racerCount);
}

void RaceStatus::FinishFrameLoading(volatile unsigned& scratch) {
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (fields.loadingNotificationArmed == 0) return;
    unsigned char held;
    if (HasUnreadyAudible(this) || HasUnreadyRenderable(this)) held = 1;
    else held = attrib::GameplayManager::AreStockCarsStopped(attrib::GameplayManager::Current()) ? 0 : 1;
    // Native uses only the low byte of the original incoming word here.
    Borrowed<unsigned char>(Address(&scratch)) = held;
    void* const streamer = &::nfs::world::TrackStreamer::Current();
    const bool loading = world::TrackLoadingInProgress(streamer);
    void* const listener = Borrowed<void*>(NFS_AT(bss_0092C67C));
    unsigned char busy = 0;
    if (listener != nullptr) {
        const auto* const table = Borrowed<const LoadingTable*>(Address(listener));
        if (table->busy(listener) != 0) busy = 1;
    }
    const unsigned char freshHeld = Borrowed<unsigned char>(Address(&scratch));
    if (freshHeld != 0 || busy != 0) return;
    if (loading && world::TrackStreamer::IsLoadPending(
            static_cast<world::TrackStreamer*>(streamer)) != 0) return;
    PostLoadingComplete(scratch);
    fields.loadingNotificationArmed = 0;
}

void RaceStatus::UpdateFrame(volatile unsigned& scratch) {
    ServiceBinTransition();
    auto& fields = *static_cast<volatile RaceStatus*>(this);
    if (fields.racePhase == 1) {
        const int count = fields.racerCount;
        if (count > 0) {
            StepRacers(scratch, count);
            PostFrameTime(scratch);
            NotifyElapsedSecond(scratch);
            if (FrameTimeLimitEnabled()) {
                SynchronizeFrameClock();
                ExpireRaceTime(scratch);
            }
        }
    }
    FinishFrameLoading(scratch);
}
} // namespace nfs::race
