#include "game/world/streaming/track_streamer_loading_lifetime.h"
#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_streaming_zones.h"
#include "game/world/streaming/track_streamer_memory_budget.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/world/streaming/track_streamer_dispatch.h"
#include "game/world/roads/trackstreamer.h"
#include "game/init/game_frame_pump.h"
#include "game/file/archives/resource_file.h"
#include "core/original.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/message/events/arena.h"
#include "game/sim/world.h"
#include "game/world/streaming/track_streamer_readiness.h"

// Immediate, already implemented stage boundaries. Their owners are unchanged.
namespace nfs::file { unsigned THREAD_yield(unsigned milliseconds); }
namespace nfs::shape13 {
template<unsigned First, unsigned Second> unsigned IsOneOfTwo(int identifier);
}
namespace nfs::world {
namespace detail {
constinit unsigned char trackLoadingMaintenanceGate = 0;
}

long double FrameBudget_65c770();

namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Named views of the existing layout, not a second copy of streaming state.
// Every loop bound and post-callback field access reads the live owner again.
class LoadingProgress {
public:
    explicit LoadingProgress(TrackStreamer& owner) : owner_(owner) {}
    unsigned Phase() const { return Fields().field_188; }
    int Outstanding() const {
        return __builtin_bit_cast(int, static_cast<unsigned>(Fields().field_20));
    }
    int EntryCount() const { return Fields().field_4; }
    bool PausedForFrame() const { return Fields().field_2bc != 0; }
    void PauseForFrame(unsigned char value) { Fields().field_2bc = value; }

    bool SettleEvenPhase() {
        owner_.StartLoadingSections();
        if (Outstanding() != 0) return true;
        const bool backwards = Fields().field_190 != 0;
        const unsigned phase = Phase();
        if (!backwards && phase == 6u) {
            CompleteTrackStreaming(&owner_);
            return false;
        }
        SetTrackLoadingPhase(&owner_, phase + (backwards ? -1u : 1u));
        return true;
    }

    bool ReleaseWaitingSections() {
        unsigned released = 0;
        unsigned offset = 0;
        for (int index = 0; index < EntryCount(); ++index, offset += 0x5cu) {
            auto* const section = reinterpret_cast<TrackStreamerSectionPrefix*>(
                Fields().field_0 + offset);
            const volatile auto& entry = *section;
            if (entry.state != 4u || entry.flags != 0u) continue;
            // Native holds this phase across the identifier test callback.
            const unsigned phase = Phase();
            bool wanted = false;
            if (phase == 3u) {
                wanted = static_cast<unsigned char>(
                    shape13::IsOneOfTwo<0x59u, 0x57u>(entry.identifier)) != 0u;
            } else if (phase == 5u) {
                wanted = static_cast<unsigned char>(
                    shape13::IsOneOfTwo<0x58u, 0x55u>(entry.identifier)) != 0u;
            }
            if (wanted) {
                UnactivateTrackSection(&owner_, static_cast<TrackStreamerSectionPrefix*>(section));
                ++released;
            }
        }
        return __builtin_bit_cast(int, released) > 0;
    }

    bool FinishOddPhase() {
        volatile auto& allocationActive = TrackLoadingMaintenanceGate();
        allocationActive = 1;
        const unsigned char finished = SettleTrackMemoryBudget(&owner_);
        allocationActive = 0;
        if (__builtin_bit_cast(int, static_cast<unsigned>(Fields().field_2c)) > 0)
            init::GameFramePump::PollIdle();
        if (finished == 0) return false;
        SetTrackLoadingPhase(&owner_, Phase() + 1u);
        const unsigned entered = Phase();
        if (entered == 2u || entered == 4u)
            RestoreTrackJettisonedSections(&owner_);
        return true;
    }

    bool HasUnfinishedWork() const {
        if (Phase() != 0u) return true;
        const unsigned completed = Fields().field_28;
        const unsigned retiring = static_cast<unsigned>(Fields().field_24);
        const int requested = Fields().field_2c0;
        return __builtin_bit_cast(int, completed + retiring) < requested;
    }

    void RequestCurrentZones() {
        Fields().field_2b0 = 1;
        Fields().field_e4 = 0xffffffffu;
        Fields().field_148 = 0xffffffffu;
        if (Fields().field_2b1 != 0 || Fields().field_838 == 0) return;
        short zones[2];
        if (DetermineTrackStreamingZones(&owner_, zones) != 0)
            SwitchTrackStreamingZones(&owner_, zones);
    }
private:
    volatile TrackStreamer& Fields() const { return owner_; }
    TrackStreamer& owner_;
};
} // namespace

void TrackStreamer::AdvanceLoading() {
    LoadingProgress progress(*this);
    while (!progress.PausedForFrame()) {
        const unsigned entering = progress.Phase();
        if (entering == 0u) return;
        if ((entering == 2u || entering == 4u || entering == 6u) &&
            !progress.SettleEvenPhase()) return;
        const unsigned state = progress.Phase();
        if (state != 1u && state != 3u && state != 5u) return;
        if (progress.Outstanding() > 0) return;
        if (progress.ReleaseWaitingSections()) {
            progress.PauseForFrame(1);
            return;
        }
        if (!progress.FinishOddPhase()) return;
    }
    // The next call consumes a frame pause without doing another stage step.
    progress.PauseForFrame(0);
}
void TrackStreamer::AdvanceLoadingTimed() {
    (void)FrameBudget_65c770();
    AdvanceLoading();
    (void)FrameBudget_65c770();
}
void TrackStreamer::WaitForLoading() {
    LoadingProgress progress(*this);
    while (progress.HasUnfinishedWork()) {
        AdvanceLoading();
        (void)file::ResourceLoading::Service();
#if defined(__linux__)
        // Linux SleepEx does not dispatch APCs. Keep the call and loop recheck,
        // but do not delay a round that the preceding callbacks completed.
        (void)file::THREAD_yield(progress.HasUnfinishedWork() ? 8u : 0u);
#else
        (void)file::THREAD_yield(8u);
#endif
    }
}
void TrackStreamer::BlockUntilLoaded() {
    LoadingProgress(*this).RequestCurrentZones();
    WaitForLoading();
}
void NFS_THISCALL AdvanceTrackLoading(TrackStreamer* owner) {
    owner->AdvanceLoading();
}
void NFS_THISCALL AdvanceTrackLoadingTimed(TrackStreamer* owner) {
    owner->AdvanceLoadingTimed();
}
void NFS_THISCALL WaitForTrackLoading(TrackStreamer* owner) {
    owner->WaitForLoading();
}
void NFS_THISCALL BlockUntilTrackLoaded(TrackStreamer* owner) {
    owner->BlockUntilLoaded();
}
// Original 0x0064B770. The fade events and the pause count change in
// opposite order when entering and leaving the track loading screen.
void ServiceTrackLoadingBar() {
    using Pause = void(const char* reason);
    using FadeOn = void NFS_THISCALL(void* event, int value);
    using FadeOff = void NFS_THISCALL(void* event, unsigned reason);
    auto* const streamer = &TrackStreamer::Current();
    const auto* const reason = reinterpret_cast<const char*>(NFS_AT(rdata_008A89A0));

    if (NFS_OBJ(bss_009258BC) == 0u) {
        if (sim::SimulationWorld::CurrentState() != 3 ||
            !TrackNeedsLoadingBar(streamer)) {
            return;
        }
        NFS_OBJ(bss_009258BC) = 1u;
        CodeAt<Pause>(0x00516ee0u)(reason);
        if (void* event = message::EventArena::Allocate(0xcu)) {
            CodeAt<FadeOn>(0x0062c9a0u)(event, 1);
        }
        return;
    }
    if (TrackNeedsLoadingBar(streamer)) {
        return;
    }
    NFS_OBJ(bss_009258BC) = 0u;
    if (void* event = message::EventArena::Allocate(0xcu)) {
        CodeAt<FadeOff>(0x00621e80u)(event, 0x0016a259u);
    }
    CodeAt<Pause>(0x00516f00u)(reason);
}
} // namespace nfs::world

NFS_BIND_CODE(0x0072fd70, nfs::world::AdvanceTrackLoading);
NFS_DIAGNOSTIC_CODE(0x0072fd70, nfs::world::AdvanceTrackLoading);
NFS_BIND_CODE(0x00730370, nfs::world::AdvanceTrackLoadingTimed);
NFS_DIAGNOSTIC_CODE(0x00730370, nfs::world::AdvanceTrackLoadingTimed);
NFS_BIND_CODE(0x00730390, nfs::world::WaitForTrackLoading);
NFS_DIAGNOSTIC_CODE(0x00730390, nfs::world::WaitForTrackLoading);
NFS_BIND_CODE(0x007317a0, nfs::world::BlockUntilTrackLoaded);
NFS_DIAGNOSTIC_CODE(0x007317a0, nfs::world::BlockUntilTrackLoaded);

NFS_BIND_CODE(0x0064b770, nfs::world::ServiceTrackLoadingBar);
NFS_DIAGNOSTIC_CODE(0x0064b770, nfs::world::ServiceTrackLoadingBar);
