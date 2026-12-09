#include "game/ai/pursuit/pursuit_perf.h"
#include "game/render/scene/render_frame_stamp.h"
#include "platform/win32/render_fp_environment.h"
#include "core/config.h"
#include "core/log.h"

#include <array>
#include <chrono>

namespace nfs::ai::pursuit_perf {
namespace {
constexpr unsigned Capacity = 32768, OwnerCapacity = 128;
enum class EventKind : unsigned char { Observe, Invalid, End };
enum class Source : unsigned char { Task, Inactive, Lifetime, Capacity, Clock };
struct Event {
    std::uint64_t sequence, steady, id;
    unsigned stamp, reason;
    int heat;
    EventKind kind;
    Source source;
    unsigned char player, targetActive, heatKnown;
};
static_assert(sizeof(Event) <= 48);
struct Owner { const void* address; std::uint64_t id; };
// Demand-zero BSS: disabled capture touches none of the event pages. No
// allocation, logging or buffer rollover on the simulation path.
constinit std::array<Event, Capacity> events{};
constinit std::array<Owner, OwnerCapacity> owners{};
unsigned used = 0;
unsigned ownerCount = 0;
bool flushed = false;
std::uint64_t sequence = 0, nextId = 0, dropped = 0, lostOwners = 0, clockFailures = 0;

Owner* Find(const void* owner) {
    if (!ownerCount) return nullptr;
    for (auto& held : owners) if (held.address == owner) return &held;
    return nullptr;
}
void Record(std::uint64_t id, EventKind kind, Source source, bool player,
            bool targetActive, bool heatKnown, int heat, unsigned reason) {
    if (used == Capacity) { ++dropped; return; }
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment environment;
    const auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    if (now <= 0) {
        ++clockFailures;
        kind = EventKind::Invalid;
        source = Source::Clock;
        id = 0;
        heatKnown = false;
    }
    events[used++] = {++sequence, now > 0 ? static_cast<std::uint64_t>(now) : 0,
        id, ::nfs::render::ReadRenderFrameStampVolatile(), reason, heat,
        kind, source, static_cast<unsigned char>(player),
        static_cast<unsigned char>(targetActive), static_cast<unsigned char>(heatKnown)};
}
}

void Observe(const void* owner, bool player, bool heatKnown, int heat, unsigned reason) {
    if (!PerfFramesEnabled() || flushed) return;
    Owner* held = Find(owner);
    // Do not spend records on unrelated AI; loss of player classification for
    // an already tracked lifetime still invalidates that lifetime's evidence.
    if (!held && !player) return;
    if (!held) {
        for (auto& candidate : owners) if (!candidate.address) {
            held = &candidate;
            break;
        }
        if (!held || nextId == ~std::uint64_t{0}) {
            ++lostOwners;
            Record(0, EventKind::Invalid, Source::Capacity, false, false, false, 0, 0);
            return;
        }
        *held = {owner, ++nextId};
        ++ownerCount;
    }
    const bool valid = player && heatKnown && reason == 0;
    Record(held->id, valid ? EventKind::Observe : EventKind::Invalid,
        // Preserve the task getter observation separately from active admission.
        // Invalid/end-state records still break every qualified pursuit span.
        Source::Task, player, true, heatKnown, heatKnown ? heat : 0, reason);
}
void Inactive(const void* owner, unsigned reason) {
    if (!PerfFramesEnabled() || flushed) return;
    if (const Owner* held = Find(owner))
        Record(held->id, EventKind::Invalid, Source::Inactive, false, false, false, 0, reason);
}
void End(const void* owner) {
    if (!PerfFramesEnabled() || flushed) return;
    if (Owner* held = Find(owner)) {
        Record(held->id, EventKind::End, Source::Lifetime, false, false, false, 0, 0);
        *held = {};
        --ownerCount;
    }
}
void Flush() {
    if (!PerfFramesEnabled() || flushed) return;
    flushed = true;
    // Only the common process flush calls this, before closing the logger.
    // Repeated observations confirm their own timestamps, never later frames.
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment environment;
    constexpr const char* kinds[] = {"observe", "invalid", "end"};
    constexpr const char* sources[] = {"task", "inactive", "lifetime", "capacity", "clock"};
    for (unsigned i = 0; i < used; ++i) {
        const auto& event = events[i];
        LogInfo("PERF_PURSUIT v=1 seq=%llu steady_ns=%llu id=%llu event=%s player=%u target_active=%u heat_valid=%u heat=%d stamp=%u reason=%u source=%s",
            static_cast<unsigned long long>(event.sequence),
            static_cast<unsigned long long>(event.steady), static_cast<unsigned long long>(event.id),
            kinds[static_cast<unsigned>(event.kind)], static_cast<unsigned>(event.player),
            static_cast<unsigned>(event.targetActive), static_cast<unsigned>(event.heatKnown),
            event.heat, event.stamp, event.reason, sources[static_cast<unsigned>(event.source)]);
    }
    LogInfo("PERF_PURSUIT_DUMP v=1 events=%u capacity=%u dropped=%llu lost_owners=%llu clock_failures=%llu complete=1",
        used, Capacity, static_cast<unsigned long long>(dropped),
        static_cast<unsigned long long>(lostOwners), static_cast<unsigned long long>(clockFailures));
}
}  // namespace nfs::ai::pursuit_perf
