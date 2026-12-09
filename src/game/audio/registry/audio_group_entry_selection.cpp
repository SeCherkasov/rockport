#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <atomic>

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

// Reset this selection, then consider each of the current group's 24 entries.
void AudioGroupRegistry::SelectMostUrgentEntry() {
    void* const head = Global<void*>(::nfs::audio::ActiveBankAddress());
    ::nfs::StoreWord(head, 0x4, 0u);
    ::nfs::StoreWord(head, 0x0, -1);
    ::nfs::StoreWord(head, 0x8, 0u);
    for (int index = 0; index < 24; ++index) {
        void* const record =
            At<void*>(Global<void*>(::nfs::audio::ActiveBankAddress()),
                      0x40u + static_cast<unsigned>(index) * 4u);
        ConsiderUrgentEntry(index, record);
    }
}

// Only a strictly greater urgency replaces the earlier eligible choice.
void AudioGroupRegistry::ConsiderUrgentEntry(int index, void* record) {
    if (record == nullptr) {
        return;
    }
    const unsigned word = At<unsigned>(record, 0x8);
    if ((word & 0x2000000u) != 0) {
        return;
    }
    if (At<short>(record, 0x4) < 0) {
        return;
    }
    void* const block = At<void*>(record, 0x60);
    if (block == nullptr) {
        return;
    }
    const unsigned urgency = word & 0x7fffu;
    if (At<unsigned>(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x4) >= urgency) {
        return;
    }
    // A publication can alias the current-group pointer used by the next one.
    ::nfs::StoreWord(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x4, urgency);
    std::atomic_signal_fence(std::memory_order_seq_cst);
    ::nfs::StoreWord(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x0, index);
    ::nfs::StoreWord(Global<void*>(::nfs::audio::ActiveBankAddress()), 0x8,
                     (At<unsigned>(block, 0) >> 21) & 0x3fu);
    std::atomic_signal_fence(std::memory_order_seq_cst);
}

void AudioGroupRegistry::AssignChannelOwnership(void* record, int flag) {
    const unsigned channel = At<unsigned>(record, 0) & 0xffu;
    int taken = flag > 0 ? 1 : 0;
    ::nfs::StoreWord(record, 0x8,
                     (At<unsigned>(record, 0x8) & 0x7fffffffu) |
                         (flag != 0 ? 0x80000000u : 0u));
    taken = AssignOtherChannelOwners(record, channel, taken);
    if (taken == 0) {
        At<unsigned>(record, 0x8) |= 0x80000000u;
    }
}

// A nonpositive initial flag leaves the first other matching entry eligible.
int AudioGroupRegistry::AssignOtherChannelOwners(void* record, unsigned channel,
                                                int taken) {
    void** const heads = ::nfs::Opaque(static_cast<void**>(ResidentBankSlots()));
    for (unsigned which = 0; which < ResidentBankCount; ++which) {
        void* const head = heads[which];
        if (head == nullptr) {
            continue;
        }
        void* const other = At<void*>(head, 0x40u + channel * 4u);
        if (other == nullptr || other == record) {
            continue;
        }
        ::nfs::StoreWord(other, 0x8,
                         (At<unsigned>(other, 0x8) & 0x7fffffffu) |
                             (taken == 0 ? 0x80000000u : 0u));
        taken = 1;
    }
    return taken;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082cb10, nfs::audio::AudioGroupRegistry::SelectMostUrgentEntry);
NFS_DIAGNOSTIC_CODE(0x0082cb10, nfs::audio::AudioGroupRegistry::SelectMostUrgentEntry);
NFS_BIND_CODE(0x0082cdc0, nfs::audio::AudioGroupRegistry::AssignChannelOwnership);
NFS_DIAGNOSTIC_CODE(0x0082cdc0, nfs::audio::AudioGroupRegistry::AssignChannelOwnership);
