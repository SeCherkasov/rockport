#include "game/race/events/event_timer.h"

#include "game/math/calculation.h"
#include "game/string/string.h"

#if !defined(__x86_64__)
#include "core/original.h"
#endif

#include <cstring>
#if defined(__x86_64__)
#include <bit>
#include <type_traits>
#endif

#if !defined(__x86_64__)
namespace nfs::message {
void* NFS_THISCALL InitId_5dde40(void* self, unsigned payload);
void* NFS_THISCALL Post_654af0(void* self, unsigned channel);
}
#endif

namespace nfs::race {

#if defined(__x86_64__)
namespace {
bool BothNaNs(unsigned first, unsigned second) {
    return (first & 0x7fffffffu) > 0x7f800000u &&
           (second & 0x7fffffffu) > 0x7f800000u;
}

unsigned SelectNaNPayload(unsigned loaded, unsigned memory) {
    // FLD quiets the loaded operand before arithmetic reads memory. A quiet
    // operand wins over a signaling operand; two quiet NaNs select the larger
    // payload, preferring positive when payloads tie.
    const unsigned first = loaded | 0x00400000u;
    const unsigned second = memory | 0x00400000u;
    const unsigned firstPayload = first & 0x7fffffffu;
    const unsigned secondPayload = second & 0x7fffffffu;
    return (memory & 0x00400000u) == 0 ? first :
        firstPayload > secondPayload ? first :
        firstPayload < secondPayload ? second : (first & second);
}
} // namespace
#endif

void EventTimer::Initialize() {
    active = 0;
    elapsed = 0.0f;
    period = 1.0f;
    nameHash = 0;
    name[0] = '\0';
}

void EventTimer::Update(float step, const EventTimerNotificationTarget& target) {
    if (active == 0) {
        return;
    }
    const bool expired = math::WithPrecision([&]<class Real>() {
#if defined(__x86_64__)
        const float previous = elapsed;
        const unsigned stepBits = std::bit_cast<unsigned>(step);
        const unsigned elapsedBits = std::bit_cast<unsigned>(previous);
#endif
        Real sum = static_cast<Real>(step) + static_cast<Real>(elapsed);
        // Materialize one wide addition before the rounded copy; otherwise GCC
        // can recompute a second addition for the store with reversed operands.
#if !defined(__x86_64__)
        asm volatile("" : "+t"(sum) : : "memory");
#endif
        elapsed = static_cast<float>(sum);
#if defined(__x86_64__)
        const unsigned stepMagnitude = stepBits & 0x7fffffffu;
        const unsigned elapsedMagnitude = elapsedBits & 0x7fffffffu;
        if (BothNaNs(stepBits, elapsedBits)) {
            const unsigned selected = SelectNaNPayload(stepBits, elapsedBits);
            std::memcpy(&elapsed, &selected, sizeof selected);
            return false;
        }
        if constexpr (std::is_same_v<Real, float>) {
            if (stepMagnitude < 0x7f800000u &&
                elapsedMagnitude < 0x7f800000u &&
                (std::bit_cast<unsigned>(sum) & 0x7fffffffu) >= 0x7f7fffffu) {
                // PC24 retains x87's exponent range for the comparison even
                // when its binary32 store overflows or saturates. Scale this
                // rare addition by two, retaining ordinary float rounding.
                const float halfStep = step * 0.5f;
                const float halfPrevious = previous * 0.5f;
                const float halfSum = halfStep + halfPrevious;
                return static_cast<double>(halfSum) * 2.0 >=
                       static_cast<double>(period);
            }
        }
#endif
        // Original 0x005ddf64 stores a rounded copy, then compares the wide sum.
#if !defined(__x86_64__)
        asm volatile("" : "+t"(sum) : : "memory");
#endif
        return sum >= static_cast<Real>(period);
    });
    if (!expired) {
        return;
    }
    const EventTimerNotification notification{0x20d60dbfu, name};
    target.post(target.context, notification);
    // Posting may change the timer. Reload both fields before subtraction.
#if defined(__x86_64__)
    const unsigned periodBits = std::bit_cast<unsigned>(period);
    const unsigned elapsedBits = std::bit_cast<unsigned>(elapsed);
#endif
    elapsed = elapsed - period;
#if defined(__x86_64__)
    if (BothNaNs(periodBits, elapsedBits)) {
        // The original loads period and subtracts it from memory elapsed.
        const unsigned selected = SelectNaNPayload(periodBits, elapsedBits);
        std::memcpy(&elapsed, &selected, sizeof selected);
    }
#endif
}

#if !defined(__x86_64__)
namespace {
void PostTimerNotification(void*, const EventTimerNotification& notification) {
    alignas(4) unsigned char storage[0x14];
    void* const built = message::InitId_5dde40(
        storage, reinterpret_cast<unsigned>(notification.name));
    message::Post_654af0(built, notification.channel);
}
} // namespace

void EventTimer::Update(float step) {
    Update(step, LegacyNotificationTarget());
}

EventTimerNotificationTarget EventTimer::LegacyNotificationTarget() {
    return {nullptr, PostTimerNotification};
}
#endif

void EventTimer::Load(const SavedEventTimer& source) {
    // These are word copies, including NaN payloads; no float conversion.
    std::memcpy(&elapsed, &source.elapsed, sizeof(float));
    std::memcpy(&period, &source.period, sizeof(float));
    active = source.active;
    str::CopyBounded(name, source.name, 0x13);
    nameHash = str::Hash(name);
}

void EventTimer::Save(SavedEventTimer& destination) const {
    std::memcpy(&destination.elapsed, &elapsed, sizeof(float));
    std::memcpy(&destination.period, &period, sizeof(float));
    destination.active = active;
    str::CopyBounded(destination.name, name, 0x13);
}

}  // namespace nfs::race
