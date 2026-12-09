#include "game/message/sequencer/event_sequencer.h"
#include "game/message/sequencer/registry_storage.h"

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/stl/algorithms/unsigned_word_bounds.h"
#include "core/original_data/shared/objects.h"
#include "game/init/original_data/objects.h"

namespace nfs::expr {
void* NFS_THISCALL FillSlots_6341f0(void* self, void* holder, void* fallback, void* context);
}
namespace nfs::message {
void NFS_THISCALL Publish_634130(void* self, int kind, int index, void* filter);
}

namespace nfs::message {
namespace {
// The state table has sorted keys followed by two-word result records.
struct StateTable {
    unsigned count;
    void* builder;
    unsigned firstKey;
};
static_assert(offsetof(StateTable, firstKey) == 8);

template<class T> T& Global(unsigned address) {
    return *OpaqueAt<T>(address);
}

[[gnu::always_inline]] inline unsigned& RegistryCountAtAction() {
    return *Opaque(&RegisteredSequencerCount());
}

void MoveRegistryForward(EventSequencerSystem** to, EventSequencerSystem** from, unsigned count) {
    __asm__ volatile("rep movsl" : "+D"(to), "+S"(from), "+c"(count)
                     : : "memory", "cc");
}

// Unlike RearmPending's raw copy, the reset path of 645bc0 copies this
// float through x87. Keep its load/store treatment of signaling NaNs.
unsigned LoadSpanDuration(const float* source) {
    unsigned bits;
    __asm__ volatile("flds %1\n\tfstps %0" : "=m"(bits) : "m"(*source) : "st");
    return bits;
}
}

bool EventSequencerSystem::Publish(unsigned wanted, unsigned filterWord) {
    SequencerSpan* const span = activeSpan;
    if (span == nullptr) return false;
    unsigned* const first = reinterpret_cast<unsigned*>(span + 1);
    const volatile SequencerSpan& live = *span;
    unsigned* const last = stl::UnsignedWordEnd(first, live.eventCount);
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, wanted);
    unsigned position = 0xffffffffu;
    if (found < last && *static_cast<const volatile unsigned*>(found) == wanted) {
        position = static_cast<unsigned>(found - first);
    }
    // The second count read belongs to the same held span (644324).
    if (position >= live.eventCount) return false;
    Publish_634130(this, 1, static_cast<int>(position),
                        reinterpret_cast<void*>(filterWord));
    return true;
}

bool EventSequencerSystem::Start(unsigned firstWord, unsigned pointBits, unsigned lastWord) {
    const unsigned key = reinterpret_cast<unsigned>(expr::FillSlots_6341f0(
        this, state, reinterpret_cast<void*>(firstWord), reinterpret_cast<void*>(lastWord)));
    auto* const table = static_cast<StateTable*>(state);
    unsigned* const first = &table->firstKey;
    const volatile StateTable& live = *table;
    unsigned* const last = stl::UnsignedWordEnd(first, live.count);
    unsigned* const found = stl::UnsignedWordLowerBound(first, last, key);
    if (!(found < last) || *static_cast<const volatile unsigned*>(found) != key) return false;
    const unsigned index = static_cast<unsigned>(found - first);
    unsigned* const pair = reinterpret_cast<unsigned*>(
        reinterpret_cast<unsigned>(table) + (live.count + index * 2u + 2u) * 4u);
    if (pair == nullptr) return false;
    nextStateName = pair[0];
    SequencerSpan* const selected = reinterpret_cast<SequencerSpan*>(pair[1]);
    StoreWord(this, offsetof(EventSequencerSystem, progress), 0xbf800000u);
    StoreWord(this, offsetof(EventSequencerSystem, currentTime), 0xbf800000u);
    const unsigned number = RegistryCountAtAction();
    RegistryCountAtAction() = number + 1u;
    activeSpan = selected;
    Opaque(RegisteredSequencerSystems())[number] = this;
    Publish(NFS_OBJ(bss_0092044C), lastWord);
    UpdateEncoded(number, pointBits);
    return true;
}

bool EventSequencerSystem::TerminateAction(unsigned system, unsigned index, unsigned bound,
                                          unsigned char reset, unsigned last) {
    bool removed = false;
    if (reset != 0) {
        pending0 = 0;
        pending1 = 0;
        pending2 = 0;
        pending3 = 0;
        queuedStateName = nextStateName;
        SequencerSpan* const span = activeSpan;
        durationBits = span != nullptr ? LoadSpanDuration(&span->endTime) : 0;
    }
    if (activeSpan != nullptr) {
        Publish(system, last);
        // Publish can change both the span and duration.
        SequencerSpan* const span = activeSpan;
        if (span->endTime < 0.0f) {
            durationBits = 0;
        } else {
            float duration;
            __builtin_memcpy(&duration, &durationBits, sizeof(duration));
            const float remaining = duration - span->endTime;
            StoreWord(this, offsetof(EventSequencerSystem, durationBits), remaining);
        }
        const unsigned count = RegistryCountAtAction();
        StoreWord(this, offsetof(EventSequencerSystem, resumeTime), 0xbf800000u);
        activeSpan = nullptr;
        if (index < count) {
            const unsigned vacated = count - 1u;
            auto* const registry = Opaque(RegisteredSequencerSystems());
            if (index < vacated) {
                MoveRegistryForward(registry + index, registry + index + 1u,
                                    vacated - index);
            }
            registry[vacated] = nullptr;
            RegistryCountAtAction() = vacated;
            removed = true;
        }
        Enter(bound, nextStateName);
    }
    if (pending0 == 0) {
        durationBits = 0;
        return removed;
    }
    // The native loop writes back-to-front while carrying the displaced word.
    unsigned carry = 0;
    unsigned displaced = pending3;
    pending3 = carry;
    carry = displaced;
    displaced = pending2;
    pending2 = carry;
    carry = displaced;
    displaced = pending1;
    pending1 = carry;
    carry = displaced;
    const unsigned head = pending0;
    pending0 = carry;
    Start(head, bound, last);
    return removed;
}

void EventSequencerSystem::Stop(unsigned bound, unsigned char reset, unsigned last) {
    const unsigned count = RegistryCountAtAction();
    unsigned index = 0xffffffffu;
    for (unsigned cursor = 0; cursor < count; ++cursor) {
        if (RegisteredSequencerSystems()[cursor] == this) {
            index = cursor;
            break;
        }
    }
    TerminateAction(Global<unsigned>(NFS_AT(bss_0092040C)), index, bound, reset, last);
}
}  // namespace nfs::message

namespace nfs::init {
bool NFS_THISCALL Publish_6442e0(void* self, unsigned wanted, unsigned value) {
    return static_cast<message::EventSequencerSystem*>(self)->Publish(wanted, value);
}
bool NFS_THISCALL Start_644c80(void* self, unsigned first, unsigned second, unsigned third) {
    return static_cast<message::EventSequencerSystem*>(self)->Start(first, second, third);
}
void NFS_THISCALL Terminate_634090(void* self, void* first, int second, int third) {
    static_cast<message::EventSequencerSystem*>(self)->Stop(
        reinterpret_cast<unsigned>(first), static_cast<unsigned char>(second),
        static_cast<unsigned>(third));
}
}

NFS_BIND_CODE(0x006442e0, nfs::init::Publish_6442e0);
NFS_DIAGNOSTIC_CODE(0x006442e0, nfs::init::Publish_6442e0);
NFS_BIND_CODE(0x00644c80, nfs::init::Start_644c80);
NFS_DIAGNOSTIC_CODE(0x00644c80, nfs::init::Start_644c80);
NFS_BIND_CODE(0x00634090, nfs::init::Terminate_634090);
NFS_DIAGNOSTIC_CODE(0x00634090, nfs::init::Terminate_634090);
