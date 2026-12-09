#include "game/containers/partition_sort.h"
#include "game/stl/original_data/low_rdata.h"
#include "game/world/render/view_listener_registry.h"
#include "game/memory/legacy/memory.h"
#include "game/render/passes/effect_draw_queue.h"
#include "game/render/scene/preparation_timings.h"
#include "game/render/scene/render_frame_stamp.h"
#include "platform/clock.h"
#include "platform/perf_scene_capture.h"
#include "core/config.h"
#include "core/log.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstddef>
#include <array>
#include <cstdint>

namespace nfs::stl { void NFS_THISCALL Reserve_6e3ac0(void* vector, unsigned count); }

namespace nfs::render::preparation_timings {
namespace {
struct Totals {
    std::uint64_t calls = 0, inclusive = 0, exclusive = 0;
    std::uint64_t visited = 0, emitted = 0;
};
struct ActiveScope {
    std::uint64_t token = 0, children = 0;
};
struct State {
    long long frequency = 0, started = 0;
    unsigned firstFrame = 0;
    unsigned frame = 0, depth = 0;
    std::uint64_t nextToken = 0;
    std::array<ActiveScope, 32> stack{};
    std::array<Totals, static_cast<unsigned>(Stage::Count)> totals{};
};
State state;

void Report(long long now) {
    if (now - state.started < state.frequency * 5) return;
    const unsigned frames = RenderFrameStamp() - state.firstFrame;
    if (frames == 0) return;
    const double milliseconds = 1000.0 / static_cast<double>(state.frequency);
    const double perFrame = milliseconds / frames;
    const auto& model = state.totals[static_cast<unsigned>(Stage::Model)];
    const auto& sort = state.totals[static_cast<unsigned>(Stage::Sort)];
    const auto& draw = state.totals[static_cast<unsigned>(Stage::Draw)];
    ::nfs::LogInfo(
        "Scene CPU preparation: frames=%u intervalMs=%.0f "
        "model=%.3f/%.3f ms/f calls=%llu elements=%llu emitted=%llu "
        "sort=%.3f/%.3f ms/f calls=%llu records=%llu "
        "draw=%.3f/%.3f ms/f calls=%llu records=%llu (inclusive/exclusive)",
        frames, (now - state.started) * milliseconds,
        model.inclusive * perFrame, model.exclusive * perFrame,
        static_cast<unsigned long long>(model.calls),
        static_cast<unsigned long long>(model.visited),
        static_cast<unsigned long long>(model.emitted),
        sort.inclusive * perFrame, sort.exclusive * perFrame,
        static_cast<unsigned long long>(sort.calls),
        static_cast<unsigned long long>(sort.visited),
        draw.inclusive * perFrame, draw.exclusive * perFrame,
        static_cast<unsigned long long>(draw.calls),
        static_cast<unsigned long long>(draw.visited));
    state.totals = {};
    state.started = now;
    state.firstFrame = RenderFrameStamp();
}
}  // namespace

Scope::Scope(Stage stage) : stage_(stage) {
    if (!::nfs::PerfOverlayEnabled() && !::nfs::PerfCaptureEnabled()) {
        if (state.depth == 0 && state.started != 0) {
            state.started = 0;
            state.totals = {};
        }
        return;
    }
    const unsigned frame = RenderFrameStamp();
    if (frame != state.frame) {
        if (state.depth != 0) {
            // Native unwind can skip ordinary C++ destructors. Discard the
            // incomplete measurement window before observing another frame.
            state.depth = 0;
            state.started = 0;
            state.totals = {};
        }
        state.frame = frame;
    }
    // Overflow is an unmeasured scope and must never pop another owner.
    if (state.depth == state.stack.size()) return;
    if (state.frequency == 0)
        ::nfs::platform::QueryPerformanceFrequency(&state.frequency);
    if (state.frequency <= 0 ||
        !::nfs::platform::QueryPerformanceCounter(&started_)) {
        started_ = 0;
        return;
    }
    if (state.started == 0) {
        state.started = started_;
        state.firstFrame = RenderFrameStamp();
    }
    slot_ = state.depth++;
    token_ = ++state.nextToken;
    state.stack[slot_] = {token_, 0};
}

void Scope::Finish() {
    if (started_ == 0 || slot_ >= state.stack.size() ||
        state.depth != slot_ + 1 || state.stack[slot_].token != token_) return;
    long long now = started_;
    ::nfs::platform::QueryPerformanceCounter(&now);
    const std::uint64_t inclusive = now >= started_
        ? static_cast<std::uint64_t>(now - started_) : 0;
    auto& totals = state.totals[static_cast<unsigned>(stage_)];
    ++totals.calls;
    totals.inclusive += inclusive;
    const auto children = state.stack[slot_].children;
    totals.exclusive += inclusive >= children ? inclusive - children : 0;
    totals.visited += visited_;
    totals.emitted += emitted_;
    if (::nfs::PerfCaptureEnabled())
        ::nfs::platform::perf::RecordScene(static_cast<unsigned>(stage_), inclusive,
            inclusive >= children ? inclusive - children : 0, visited_, emitted_, state.frequency);
    --state.depth;
    if (state.depth != 0) state.stack[state.depth - 1].children += inclusive;
    else Report(now);
}
}  // namespace nfs::render::preparation_timings

namespace nfs::render {

void* StepOwnerRecord_6d79d0(void* owner);

namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset = 0) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
using QueueNotification = void NFS_THISCALL(void* record, void* owner, unsigned zero);
void Notify(void* record, void* owner) {
    auto* callback = At<QueueNotification*>(At<void*>(record), 0xc);
    callback(record, owner, 0);
}
}

constinit int EffectDrawQueue::batchMarker_ = -1;
constinit EffectDrawQueue::Counts EffectDrawQueue::pendingCounts_{};
constinit EffectDrawQueue::SortKeyStorage EffectDrawQueue::sortKeys_{};

void EffectDrawQueue::NotifyAndFlush(void* owner) {
    if (Global<int>(NFS_AT(data_00903320)) == 0) return;
    void* const record = StepOwnerRecord_6d79d0(owner);
    if (Global<int>(NFS_AT(bss_00982CFC)) == 0) {
        if (record != nullptr) Notify(record, owner);
    } else {
        const volatile auto& listeners = ::nfs::world::RenderViewListeners().descriptor;
        unsigned base = reinterpret_cast<unsigned>(listeners.data);
        unsigned entry = base;
        unsigned count = static_cast<unsigned>(listeners.count);
        while (entry != base + count * 4u) {
            void* const object = Global<void*>(entry);
            if (object != nullptr && At<int>(object, 0x28) >= 2) {
                Notify(object, owner);
                base = reinterpret_cast<unsigned>(listeners.data);
            }
            count = static_cast<unsigned>(listeners.count);
            entry += 4u;
        }
    }
    SortAndFlush();
}

void NotifyAndSortDrawList_6e2f90(void* owner) { EffectDrawQueue::NotifyAndFlush(owner); }

void EffectDrawQueue::Flush() {
    DrawPending();
    ResetBatchMarker();
}

int EffectDrawQueue::PendingRecordCount() {
    return PendingCounts().records;
}

void EffectDrawQueue::ResetBatchMarker() {
    static_cast<volatile int&>(BatchMarker()) = -1;
}

void EffectDrawQueue::SortAndFlush() {
    volatile Counts& counts = PendingCounts();
    const int count = counts.records;
    preparation_timings::Scope timing(preparation_timings::Stage::Sort);
    timing.SetWork(count > 0 ? static_cast<unsigned>(count) : 0u);
    if (count == 0) {
        counts.batches = 0;
        return;
    }
    auto* const first = static_cast<volatile SortKeyStorage&>(SortKeys()).begin;
    // Records contain two words. Keep the original signed count calculation.
    auto* const last = first + count * 8;
    nfs::containers::PartitionSort::SortEffectDrawRecords(first, last,
        static_cast<int>(last - first) >> 3);
    Flush();
}

void SortDrawList_6e2f10() { EffectDrawQueue::SortAndFlush(); }
void SortDrawList_6e2f50() { EffectDrawQueue::SortAndFlush(); }
void FlushEffects_6e0e20() { EffectDrawQueue::Flush(); }

void EffectDrawQueue::PrepareStorage() {
    static_assert(offsetof(SortKeyStorage, begin) == 4);
    static_assert(offsetof(SortKeyStorage, end) == 8);
    static_assert(offsetof(SortKeyStorage, capacityEnd) == 12);
    static_assert(sizeof(SortKeyStorage) == 16);
    // Preserve the native allocation and unwind contract of the reserve routine.
    stl::Reserve_6e3ac0(&SortKeys(), RecordCapacity);
}

void EffectDrawQueue::ReleaseStorage() {
    volatile SortKeyStorage& keys = SortKeys();
    unsigned char* const first = keys.begin;
    if (first != nullptr) {
        const int entries = static_cast<int>(keys.capacityEnd - first) >> 3;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, first,
            static_cast<unsigned>(entries) << 3,
            reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
    }
    keys.begin = nullptr;
    keys.end = nullptr;
    keys.capacityEnd = nullptr;
}

void Destroy_88ea70() { EffectDrawQueue::ReleaseStorage(); }

}  // namespace nfs::render

NFS_BIND_CODE(0x006e2f10, nfs::render::SortDrawList_6e2f10);
NFS_BIND_CODE(0x006e2f90, nfs::render::NotifyAndSortDrawList_6e2f90);
NFS_DIAGNOSTIC_CODE(0x006e2f90, nfs::render::NotifyAndSortDrawList_6e2f90);
NFS_DIAGNOSTIC_CODE(0x006e2f10, nfs::render::SortDrawList_6e2f10);
NFS_BIND_CODE(0x006e2f50, nfs::render::SortDrawList_6e2f50);
NFS_DIAGNOSTIC_CODE(0x006e2f50, nfs::render::SortDrawList_6e2f50);
NFS_BIND_CODE(0x006e0e20, nfs::render::FlushEffects_6e0e20);
NFS_DIAGNOSTIC_CODE(0x006e0e20, nfs::render::FlushEffects_6e0e20);

NFS_BIND_CODE(0x0088ea70, nfs::render::Destroy_88ea70);
NFS_DIAGNOSTIC_CODE(0x0088ea70, nfs::render::Destroy_88ea70);
