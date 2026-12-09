#pragma once

#include "core/config.h"
#include "core/log.h"
#include "game/sim/tasks/simtask.h"
#include "platform/perf_capture.h"
#include "platform/runtime_cleanup.h"
#include "platform/win32/render_fp_environment.h"
#include <bit>
#include <charconv>
#include <cstdlib>
#include <cstdint>

namespace nfs::sim::callback_capture {

// Private, opt-in extension of perf_capture. No allocation or per-task logging.
// Addresses identify actual slot-1 entries, not guessed subsystem ownership.
using Callback = void NFS_THISCALL (*)(void*, void*, float);
constexpr unsigned ExactGroups = 31;
struct Settings {
    std::uint64_t first = 0, end = 0;
};
// Read once, before dispatch. Never parse environment data on a task callback.
inline const Settings settings = [] {
    Settings result;
    const char* const text = std::getenv("NFSMW_SIM_CALLBACK_CAPTURE");
    if (text == nullptr) return result;
    const char* end = text;
    while (*end != '\0' && end - text < 64) ++end;
    if (*end != '\0') return result;
    std::uint64_t first = 0, count = 0;
    const auto start = std::from_chars(text, end, first);
    if (start.ec != std::errc{} || start.ptr == end || *start.ptr != ':') return result;
    const auto length = std::from_chars(start.ptr + 1, end, count);
    if (length.ec != std::errc{} || length.ptr != end || first == 0 || count == 0 || count > 120)
        return result;
    if (first + count < first) return result;
    result.first = first;
    result.end = first + count;
    return result;
}();
struct Group {
    std::uintptr_t entry = 0;
    unsigned mode = 0;
    std::uint64_t calls = 0, completed = 0, unwound = 0;
    std::uint64_t inclusive = 0, exclusive = 0, maximum = 0;
    std::uint64_t invalidClock = 0, invalidExclusive = 0, changedFrame = 0;
};
struct Span;
struct State {
    platform::perf::FrameContext frame{};
    Group groups[ExactGroups + 1]{};
    unsigned used = 0, batchDepth = 0;
    Span* active = nullptr;
    std::uint64_t lastFrame = 0, visited[2]{};
    unsigned frames = 0;
    bool started = false, dumped = false, mixedProfile = false, mixedFlow = false;
};
inline thread_local State state;
using FpGuard = platform::render::detail::ScopedNativeFpEnvironment;

inline std::uint64_t Now() {
    FpGuard guard;
    return platform::perf::Timestamp();
}

inline void Dump(bool partial) {
    if (!state.started || state.dumped || state.batchDepth != 0) return;
    state.dumped = true;
    FpGuard guard;
    const auto began = platform::perf::Timestamp();
    for (unsigned index = 0; index <= ExactGroups; ++index) {
        const auto& group = state.groups[index];
        if (group.calls == 0) continue;
        LogInfo("PERF_SIM_CALLBACK v=2 frame=%llu last_frame=%llu window_first=%llu window_end=%llu frames=%u partial=%u stamp=%u profile=%u flow=%u mixed_profile=%u mixed_flow=%u entry=%llx mode=%u overflow=%u calls=%llu completed=%llu unwound=%llu inclusive_ns=%llu exclusive_ns=%llu max_ns=%llu invalid_clock=%llu invalid_exclusive=%llu changed_frame=%llu basis=RunEncoded_callback_wall aggregation=window nested=inclusive_and_exclusive",
            static_cast<unsigned long long>(state.frame.frame),
            static_cast<unsigned long long>(state.lastFrame),
            static_cast<unsigned long long>(settings.first),
            static_cast<unsigned long long>(settings.end), state.frames, partial ? 1u : 0u,
            state.frame.renderStamp, state.frame.profile, state.frame.flowState,
            state.mixedProfile ? 1u : 0u, state.mixedFlow ? 1u : 0u,
            static_cast<unsigned long long>(group.entry), group.mode,
            index == ExactGroups ? 1u : 0u,
            static_cast<unsigned long long>(group.calls),
            static_cast<unsigned long long>(group.completed),
            static_cast<unsigned long long>(group.unwound),
            static_cast<unsigned long long>(group.inclusive),
            static_cast<unsigned long long>(group.exclusive),
            static_cast<unsigned long long>(group.maximum),
            static_cast<unsigned long long>(group.invalidClock),
            static_cast<unsigned long long>(group.invalidExclusive),
            static_cast<unsigned long long>(group.changedFrame));
    }
    const auto ended = platform::perf::Timestamp();
    LogInfo("PERF_SIM_CALLBACK_WINDOW v=1 first=%llu end=%llu frames=%u groups=%u overflow_calls=%llu partial=%u dump_ns=%llu valid_dump_clock=%u max_rows=33 aggregation=thread_window",
        static_cast<unsigned long long>(settings.first),
        static_cast<unsigned long long>(settings.end), state.frames, state.used,
        static_cast<unsigned long long>(state.groups[ExactGroups].calls), partial ? 1u : 0u,
        static_cast<unsigned long long>(began != 0 && ended >= began ? ended - began : 0),
        began != 0 && ended >= began ? 1u : 0u);
}

inline bool Enabled() {
    // The ordinary path reads only the cached opt-in bit. In particular,
    // perf_capture=1 alone never starts clocks, TLS aggregation or logging.
    if (settings.end == 0) return false;
    if (state.batchDepth != 0) return true;
    if (state.dumped || !PerfCaptureEnabled()) return false;
    const auto frame = platform::perf::CurrentFrame().frame;
    if (frame >= settings.end) { Dump(false); return false; }
    return frame >= settings.first;
}

inline void BeginBatch() {
    ++state.batchDepth;
    const auto& current = platform::perf::CurrentFrame();
    if (!state.started) { state.frame = current; state.started = true; }
    state.lastFrame = current.frame;
    state.mixedProfile |= current.profile != state.frame.profile;
    state.mixedFlow |= current.flowState != state.frame.flowState;
    if (current.frame >= settings.first && current.frame < settings.end) {
        const auto index = static_cast<unsigned>(current.frame - settings.first);
        const auto bit = std::uint64_t{1} << (index & 63u);
        if ((state.visited[index >> 6] & bit) == 0) {
            state.visited[index >> 6] |= bit;
            ++state.frames;
        }
    }
}

inline void EndBatch(bool unwound = false) {
    if (--state.batchDepth == 0 && unwound) Dump(true);
}

inline unsigned FindGroup(Callback callback, unsigned mode) {
    const auto entry = reinterpret_cast<std::uintptr_t>(callback);
    for (unsigned index = 0; index < state.used; ++index) {
        if (state.groups[index].entry == entry && state.groups[index].mode == mode)
            return index;
    }
    if (state.used == ExactGroups) return ExactGroups;
    const unsigned index = state.used++;
    state.groups[index].entry = entry;
    state.groups[index].mode = mode;
    return index;
}

struct Span {
    Callback callback;
    void* receiver;
    void* identifier;
    unsigned valueBits;
    Span* parent = nullptr;
    unsigned group = 0;
    std::uint64_t started = 0, children = 0;
    std::uint64_t frame = 0;
    bool childrenValid = true, completed = false, direct = false;
};

// The callback is outside every FP guard: its control/status changes remain
// visible to RunEncoded's original post-callback arithmetic, including unwind.
__attribute__((noinline)) inline void Invoke(Callback callback, void* receiver,
                                            void* identifier, float value,
                                            unsigned mode) {
    Span span{callback, receiver, identifier, std::bit_cast<unsigned>(value)};
    span.direct = state.batchDepth == 0;
    if (span.direct) BeginBatch();
    span.group = FindGroup(callback, mode);
    ++state.groups[span.group].calls;
    span.parent = state.active;
    state.active = &span;
    span.frame = platform::perf::CurrentFrame().frame;
    span.started = Now();
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& span = *static_cast<Span*>(payload);
            span.callback(span.receiver, span.identifier,
                          std::bit_cast<float>(span.valueBits));
            span.completed = true;
        },
        [](void* payload) {
            auto& span = *static_cast<Span*>(payload);
            const auto ended = Now();
            auto& group = state.groups[span.group];
            if (span.completed) ++group.completed;
            else ++group.unwound;
            if (platform::perf::CurrentFrame().frame != span.frame)
                ++group.changedFrame;
            const bool valid = span.started != 0 && ended >= span.started;
            if (valid) {
                const auto elapsed = ended - span.started;
                group.inclusive += elapsed;
                if (elapsed > group.maximum) group.maximum = elapsed;
                if (span.childrenValid && span.children <= elapsed)
                    group.exclusive += elapsed - span.children;
                else ++group.invalidExclusive;
                if (span.parent != nullptr) span.parent->children += elapsed;
            } else {
                ++group.invalidClock;
                ++group.invalidExclusive;
                if (span.parent != nullptr) span.parent->childrenValid = false;
            }
            state.active = span.parent;
            if (span.direct) EndBatch(!span.completed);
        }, &span);
}

// Native cleanup restores batch ownership even if a callback unwinds through
// the queue. Nested queues share the outer batch and do not reset its groups.
inline void RunBatch(void (*operation)(void*), void* payload) {
    BeginBatch();
    struct Invocation { void (*operation)(void*); void* payload; bool completed = false; } call{operation, payload};
    platform::RunWithRuntimeCleanup(
        [](void* value) {
            auto& call = *static_cast<Invocation*>(value);
            call.operation(call.payload);
            call.completed = true;
        },
        [](void* value) { EndBatch(!static_cast<Invocation*>(value)->completed); }, &call);
}

}  // namespace nfs::sim::callback_capture
