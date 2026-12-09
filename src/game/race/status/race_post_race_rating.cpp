#include "game/race/status/race_post_race_rating_internal.h"

#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/world.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sweep06 { unsigned NFS_THISCALL TailDelegate_404a70(void*); }
#endif

namespace nfs::math { float Larger(float, float); }

namespace nfs::race {
#if !defined(__x86_64__)
namespace {
using Ready = unsigned char NFS_THISCALL(void*);
struct __attribute__((may_alias)) SourceTable { unsigned unk_00[9]; Ready* ready; };
struct __attribute__((may_alias)) Source { SourceTable* table; };
struct __attribute__((may_alias)) ProfileShell { unsigned char unk_00[0x10]; void* profile; };
struct __attribute__((may_alias)) RatedProfile { unsigned char unk_00[0xa8]; unsigned fractionStorage; };
static_assert(offsetof(SourceTable, ready) == 0x24);
static_assert(offsetof(ProfileShell, profile) == 0x10);
static_assert(offsetof(RatedProfile, fractionStorage) == 0xa8);
}


namespace {
PostRaceRatingRuntime BindPostRaceRatingRuntime(RaceStatus& status) {
    static const PostRaceRatingQueries queries{
        [](void* context, unsigned index) { return static_cast<RaceStatus*>(context)->RacerAt(index); },
        [](void*) { return static_cast<unsigned>(sim::SimulationWorld::UserMode()); },
        [](const void* parameters) { return static_cast<const RaceParameters*>(parameters)->Read<unsigned char>(0x40f9929fu); },
        [](void* context) { return sweep06::TailDelegate_404a70(context); },
        [](void*, void* source) {
            auto* const object = static_cast<Source*>(source);
            SourceTable* const table = static_cast<volatile Source*>(object)->table;
            return static_cast<volatile SourceTable*>(table)->ready(source);
        },
        [](const void* parameters) { return static_cast<const RaceParameters*>(parameters)->LapCount(); },
        [](void*) -> unsigned short* {
            auto* const shell = *reinterpret_cast<ProfileShell* volatile*>(NFS_AT(bss_0091CF90));
            auto* const profile = static_cast<RatedProfile*>(static_cast<volatile ProfileShell*>(shell)->profile);
            return reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned char*>(&profile->fractionStorage) + 0x10);
        }
    };
    return {&status, status.postRaceRatingAdjusted, status.mode, status.racerCount,
            status.racePhase, status.parameters, status.lengths.total,
            status.catchUp.postRaceRating, queries};
}
} // namespace

void RaceStatus::AdjustPostRaceRating(int reason, void* source) {
    volatile PostRaceRatingArguments arguments{
        static_cast<unsigned>(reason), reinterpret_cast<std::uintptr_t>(source)};
    AdjustPostRaceRating(arguments);
}

void RaceStatus::AdjustPostRaceRating(volatile PostRaceRatingArguments& arguments) {
    ::nfs::race::AdjustPostRaceRating(BindPostRaceRatingRuntime(*this), arguments);
}

#endif

void AdjustPostRaceRating(const PostRaceRatingRuntime& runtime, volatile PostRaceRatingArguments& arguments) {
    detail::PostRaceRatingAdjustment(runtime, arguments).Run();
}

namespace detail {
bool PostRaceRatingAdjustment::Eligible() {
    if (runtime.adjusted != 0 || runtime.mode != 2 ||
        runtime.racerCount < 2 || runtime.queries.userMode(runtime.context) != 0 || runtime.racePhase != 1)
        return false;
    void* const parameters = runtime.parameters;
    if (parameters != nullptr && runtime.queries.ratingDisabled(parameters) != 0)
        return false;
    // Native mask 0x41/JNP rejects ordered <= 0; unordered continues.
    return !(runtime.totalLength <= 0.0f);
}

bool PostRaceRatingAdjustment::CaptureFinishGroups() {
    ratingBits = RatingBits(runtime.rating);
    count = runtime.racerCount;
    for (int index = 0; index < count; ++index) {
        RacerInfo* const racer = runtime.queries.racerAt(runtime.context, static_cast<unsigned>(index));
        auto& record = *static_cast<volatile RacerInfo*>(racer);
        if (record.driver != nullptr) {
            if (record.finished != 0 && record.position == 1) otherWinner = racer;
        } else {
            if (record.stopFlags[3] != 0) return false;
            if (record.finished != 0 && record.position == 1) winner = racer;
            else if (runtime.queries.raceKind(runtime.context) == 3 && record.stopFlags[0] != 0)
                finisher = racer;
        }
    }
    return true;
}

void PostRaceRatingAdjustment::GatherDistanceGroups(bool excludeStopped) {
    arguments.second = 0;
    arguments.first = 0;
    for (int index = 0; index < count; ++index) {
        auto& record = *static_cast<volatile RacerInfo*>(runtime.queries.racerAt(runtime.context, static_cast<unsigned>(index)));
        if (record.stopFlags[0] != 0) continue;
        if (excludeStopped && (record.stopFlags[1] != 0 || record.stopFlags[2] != 0)) continue;
        const bool firstGroup = record.driver == nullptr;
        const float distance = __builtin_bit_cast(float, RatingBits(record.distancePercent));
        const float previous = firstGroup ? arguments.First() : arguments.Second();
        const float larger = math::Larger(previous, distance);
        if (firstGroup) arguments.First(larger);
        else arguments.Second(larger);
    }
}

void PostRaceRatingAdjustment::AdjustWinningGroup() {
    arguments.first = 0;
    for (int index = 0; index < count; ++index) {
        RacerInfo* const racer = runtime.queries.racerAt(runtime.context, static_cast<unsigned>(index));
        auto& record = *static_cast<volatile RacerInfo*>(racer);
        if (racer == winner || record.finished != 0 || record.stopFlags[1] != 0 ||
            record.stopFlags[2] != 0) continue;
        const float distance = __builtin_bit_cast(float, RatingBits(record.distancePercent));
        const float previous = arguments.First();
        arguments.First(math::Larger(previous, distance));
    }
    const math::Calculation behind = RemainingDistance(arguments.First());
    arguments.Second(static_cast<float>(behind));
    if (behind > 0.0 && arguments.First() > 0.0f) {
        // The numeric stage retains the native 200..750 winning ramp.
        Nudge(WinningRatingTerm(arguments.Second()));
    }
}

bool PostRaceRatingAdjustment::AdjustLosingGroup() {
    bool changed = false;
    for (int index = 0; index < count; ++index) {
        auto& record = *static_cast<volatile RacerInfo*>(runtime.queries.racerAt(runtime.context, static_cast<unsigned>(index)));
        if (record.driver != nullptr || record.finished != 0) continue;
        arguments.first = RatingBits(record.distancePercent);
        const math::Calculation behind = RemainingDistance(arguments.First());
        arguments.Second(static_cast<float>(behind));
        if (behind > 0.0) {
            const math::Calculation ramp = LapRatingRamp(arguments.Second());
            // 5FF766 reloads the original first word after InverseLerp.
            Nudge(math::WithPrecision([&]<class Real>() -> math::Calculation {
                const auto change = RatingRound<Real>(ramp * arguments.First());
                return RatingRound<Real>(change * RatingPercent());
            }));
            changed = true;
        }
    }
    return changed;
}

void PostRaceRatingAdjustment::Publish() {
    runtime.adjusted = 1;
    unsigned short* const fraction = runtime.queries.profileFraction(runtime.context);
    *fraction = EncodeRatingFraction(__builtin_bit_cast(float, ratingBits));
    *reinterpret_cast<volatile RatingWord*>(&runtime.rating) = ratingBits;
}

void PostRaceRatingAdjustment::Run() {
    if (!Eligible() || !CaptureFinishGroups()) return;
    // Native reads reason only after all finish-group callbacks.
    const unsigned reason = arguments.first;
    if (reason == 0 || reason == 1) {
        void* const source = reinterpret_cast<void*>(arguments.second);
        if (source == nullptr) return;
        if (runtime.queries.sourceReady(runtime.context, source) == 0) return;
        GatherDistanceGroups(false);
        if (count > 0) AdjustGroupGap();
    } else if (reason == 5) {
        GatherDistanceGroups(true);
        if (count > 0) AdjustGroupGap();
    } else if (runtime.queries.raceKind(runtime.context) == 5) {
        if (!AdjustMetricRace()) return;
    } else if (winner != nullptr) {
        AdjustWinningGroup();
    } else if (otherWinner != nullptr) {
        if (!AdjustLosingGroup()) return;
    } else if (finisher != nullptr) {
        if (!AdjustLastLap()) return;
    } else return;
    Publish();
}
}  // namespace detail
}  // namespace nfs::race
