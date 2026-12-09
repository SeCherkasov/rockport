#include "game/message/sequencer/event_sequencer.h"
#include "game/message/events/event_scratch.h"

#include <bit>
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/opaque.h"

namespace nfs::sweep23 {
float* LowerBoundFloat_63ff80(float* first, float* last, const float* value);
}
namespace nfs::message {
void FireEventList_633f40(void* list);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using OwnerIndex = int NFS_THISCALL(void* owner, int offset);
using Filter = bool NFS_THISCALL(void* filter, void* system, void* context);

float* Times(SequencerSpan* span) {
    return reinterpret_cast<float*>(reinterpret_cast<unsigned>(span) +
                                    0x10u + span->eventCount * 4u);
}
}

// Keep integer transport up to this body. Terminate supplies unconsumed float
// words; an ordinary float forwarding call could quiet them before entry.
__attribute__((noinline)) void EventSequencerSystem::FireTimedEncoded(
        unsigned fromBits, unsigned toBits) {
    SequencerSpan* const span = activeSpan;
    float* const first = Times(span);
    float* const last = first + span->timedEventCount;
    float key;
    __builtin_memcpy(&key, &fromBits, sizeof(key));
    float* const found = sweep23::LowerBoundFloat_63ff80(first, last, &key);
    unsigned index = found < last ? static_cast<unsigned>(found - first) : 0xffffffffu;
    SequencerSpan* const current = activeSpan;
    float* const times = Times(current);
    if (index >= current->timedEventCount) return;
    float from;
    __builtin_memcpy(&from, &fromBits, sizeof(from));
    if (times[index] == from) ++index;
    if (index >= span->timedEventCount) return;
    do {
        float to;
        __builtin_memcpy(&to, &toBits, sizeof(to));
        if (!(times[index] <= to)) return;
        FillWords(EventScratch::Words(), 0, EventScratch::kWordCount);
        int slot = 0;
        if (definition != nullptr) {
            void* const capturedOwner = owner;
            const unsigned distance = reinterpret_cast<unsigned>(this) -
                                      At<unsigned>(capturedOwner, 0x24);
            const int offset = std::bit_cast<int>(distance) >> 6;
            slot = Slot<OwnerIndex>(capturedOwner, 0x20)(capturedOwner, offset);
        }
        EventScratch::Word(EventScratch::Slot::SequencerSlot) = static_cast<unsigned>(slot);
        EventScratch::Word(EventScratch::Slot::SequencerState) = stateName;
        EventScratch::Word(EventScratch::Slot::SequencerOwnerWord) = At<unsigned>(owner, 8);
        void* const filter = At<void*>(owner, 0x20);
        if (filter == nullptr || Slot<Filter>(filter, 4)(
                filter, this, EventScratch::Words())) {
            const unsigned flag = At<unsigned char>(owner, 0x2c) != 0 ? 1 : 0;
            // The existing cdecl provider ignores the second stack argument.
            // Still perform the original owner-byte read, including after a
            // filter callback that can replace owner.
            Keep(flag);
            SequencerSpan* const lists = activeSpan;
            const unsigned at = lists->timedEventCount + lists->eventCount * 2u + index;
            FireEventList_633f40(At<void*>(lists, 0x10u + at * 4u));
        }
        ++index;
    } while (index < activeSpan->timedEventCount);
}
}  // namespace nfs::message

namespace nfs::init {
void NFS_THISCALL FireTimed_644350(void* self, float from, float to) {
    unsigned fromBits;
    unsigned toBits;
    __builtin_memcpy(&fromBits, &from, sizeof(fromBits));
    __builtin_memcpy(&toBits, &to, sizeof(toBits));
    static_cast<message::EventSequencerSystem*>(self)->FireTimedEncoded(fromBits, toBits);
}
}
NFS_BIND_CODE(0x00644350, nfs::init::FireTimed_644350);
NFS_DIAGNOSTIC_CODE(0x00644350, nfs::init::FireTimed_644350);
