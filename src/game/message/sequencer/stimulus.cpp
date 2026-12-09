#include "game/message/sequencer/event_sequencer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/message/original_data/objects.h"

namespace nfs::init {
void* NFS_THISCALL FindSlot_6439a0(void* self, unsigned key);
}
namespace nfs::expr {
void* NFS_THISCALL FillSlots_6341f0(void* self, void* holder, void* fallback, void* context);
}
namespace nfs::message {
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned& PendingSlot(EventSequencerSystem* system, unsigned index) {
    // Preserve the original uncapped DWORD walk rather than adding a new bound.
    return *reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(system) + 0x30u + index * 4u);
}
constexpr auto kNoStep = NFS_DATA_LOCATION(sequencerNoStepDuration);
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
}
unsigned char EventSequencerSystem::ProcessStimulus(void* first, void* second, void* third, int kind) {
    if (definition == nullptr) {
        return 0;
    }

    bool plain;
    if (kind == 4 && activeSpan == nullptr) {
        plain = true;
    } else {
        if (kind == 4) {
            Stop(reinterpret_cast<unsigned>(second), 1, 0);
        } else if (kind == 3 && pending0 != 0) {
            RearmPending();
        }
        plain = activeSpan == nullptr;
    }

    if (plain) {
        if (Start(reinterpret_cast<unsigned>(first),
                reinterpret_cast<unsigned>(second), reinterpret_cast<unsigned>(third)) ==
            0) {
            return 0;
        }
        return 1;
    }

    if (kind == 1) {
        if (pending0 != 0) {
            return 0;
        }
    } else if (kind == 2) {
        if (pending3 != 0) {
            return 0;
        }
    } else {
        return 0;
    }

    // The first empty of the four slots. The walk starts at slot one and only
    // runs at all when slot zero is taken, so an empty slot zero answers zero
    // without a turn.
    unsigned slot = 0u;
    if (pending0 != 0) {
        do {
            ++slot;
        } while (PendingSlot(this, slot) != 0);
    }

    const unsigned key = pending0 != 0
                             ? queuedStateName
                             : nextStateName;

    SequencerDefinition* const table = definition;
    void* holder = reinterpret_cast<void*>(table->FindState(key));
    if (holder == nullptr) {
        holder = reinterpret_cast<void*>(table->FindState(table->defaultState));
    }

    void* const built = expr::FillSlots_6341f0(this, holder, first, third);
    unsigned* const pair = static_cast<unsigned*>(init::FindSlot_6439a0(holder, reinterpret_cast<unsigned>(built)));
    if (pair == nullptr) {
        return 0;
    }

    PendingSlot(this, slot) = reinterpret_cast<unsigned>(built);
    queuedStateName = pair[0];

    void* const record = reinterpret_cast<void*>(pair[1]);
    if (At<float>(record, 0xc) >= Global<float>(NFS_LOCATION_ADDRESS(kZero))) {
        float duration;
        __builtin_memcpy(&duration, &durationBits, sizeof(duration));
        const float sum = At<float>(record, 0xc) + duration;
        StoreWord(this, offsetof(EventSequencerSystem, durationBits), sum);
    } else {
        ::nfs::StoreWord(this, offsetof(EventSequencerSystem, durationBits), Global<unsigned>(NFS_LOCATION_ADDRESS(kNoStep)));
    }
    return 1;
}
}  // namespace nfs::message
namespace nfs::init {
unsigned char NFS_THISCALL EventSequencer_System_ProcessStimulus(void* self, void* first,
        void* second, void* third, int kind) {
    return static_cast<message::EventSequencerSystem*>(self)->ProcessStimulus(first, second, third, kind);
}
}
NFS_BIND_CODE(0x00645a40, nfs::init::EventSequencer_System_ProcessStimulus);
NFS_DIAGNOSTIC_CODE(0x00645a40, nfs::init::EventSequencer_System_ProcessStimulus);
