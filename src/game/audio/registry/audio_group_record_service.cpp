#include "game/audio/state/audio_clock_state.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <atomic>

namespace nfs::audio {
int Run_82efb0(void* context, void* rule);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

int SignedPriority(unsigned word) {
    return static_cast<int>(word << 16) >> 28;
}
} // namespace

// A consumed part increments the stored byte cursor before publishing its clock.
int AudioGroupRegistry::AdvanceRecordAt(int index) {
    void* const head = Global<void*>(::nfs::audio::ActiveBankAddress());
    void* const record =
        At<void*>(head, 0xc0u + static_cast<unsigned>(index) * 4u);
    if (At<unsigned>(record, 0x8) > ::nfs::audio::AudioGroupTimestamp()) {
        return 0;
    }
    int taken = 0;
    unsigned cursor = At<unsigned>(record, 0x10) & 0xffu;
    if (cursor >= static_cast<unsigned>(At<unsigned char>(record, 0xf))) {
        return taken;
    }
    unsigned char* part =
        static_cast<unsigned char*>(record) + cursor * 12u + 0x14u;
    for (;;) {
        if ((At<unsigned>(part, 0x4) & 0x8000u) == 0) {
            if (Run_82efb0(record, part) == 0) {
                break;
            }
        }
        ++taken;
        At<unsigned char>(record, 0x10) += 1;
        std::atomic_signal_fence(std::memory_order_seq_cst);
        unsigned clock;
        __builtin_memcpy(
            &clock, reinterpret_cast<const unsigned char*>(NFS_ADDR(::nfs::audio::AudioGroupTimestamp())),
            sizeof clock);
        At<unsigned>(record, 0x8) = clock;
        ++cursor;
        part += 0xc;
        if (cursor >= static_cast<unsigned>(At<unsigned char>(record, 0xf))) {
            break;
        }
    }
    return taken;
}

int AudioGroupRegistry::CanRetainRecordAt(int index) {
    void* const head = Global<void*>(::nfs::audio::ActiveBankAddress());
    void* const record =
        At<void*>(head, 0xc0u + static_cast<unsigned>(index) * 4u);
    const int priority = SignedPriority(At<unsigned>(record, 0x10));
    const int remainder = priority % 2;
    const int magnitude = priority > 0 ? priority : -priority;
    int slot = index + 1;
    while (slot < 0x10) {
        void* const other = At<void*>(
            Global<void*>(::nfs::audio::ActiveBankAddress()), 0xc0u + static_cast<unsigned>(slot) * 4u);
        if (other != nullptr) {
            const int rank = SignedPriority(At<unsigned>(other, 0x10));
            if (rank != 0) {
                const int weight = rank < 0 ? -rank : rank;
                const int held = static_cast<int>(
                    (At<unsigned>(record, 0x10) & 0xfffff000u) << 16);
                bool dropped = false;
                if (held > 0 && weight < remainder + magnitude) {
                    AudioGroupRegistry::RemoveRecordAt(slot, 2);
                    --slot;
                    dropped = true;
                }
                if (!dropped && !(rank >= 0 && weight <= magnitude)) {
                    if (magnitude < weight % 2 + weight) {
                        return 0;
                    }
                }
            }
        }
        ++slot;
    }
    return 1;
}

// Later tests override earlier reasons: completion, expiration, then retention.
int AudioGroupRegistry::EvaluateRecordRetirement(void* record, unsigned word, int slot) {
    int reason = 0;
    if ((word & 0xffu) >=
        static_cast<unsigned>(At<unsigned char>(record, 0xf))) {
        reason = 3;
    }
    const unsigned span = At<unsigned>(record, 0x4);
    if (span != 0 &&
        At<unsigned>(record, 0x0) + span <
            ::nfs::audio::AudioGroupTimestamp()) {
        reason = 1;
    }
    if ((word & 0xf000u) != 0 && AudioGroupRegistry::CanRetainRecordAt(slot) == 0) {
        reason = 2;
    }
    return reason;
}

int AudioGroupRegistry::ServiceCurrentRecords() {
    int total = 0;
    int slot = 0;
    do {
        unsigned char* head =
            static_cast<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()));
        if (slot >= At<int>(head, 0x1100)) {
            ::nfs::StoreWord(
                head, 0xc0u + static_cast<unsigned>(slot) * 4u, 0u);
        }
        head = static_cast<unsigned char*>(Global<void*>(::nfs::audio::ActiveBankAddress()));
        void* const record =
            At<void*>(head, 0xc0u + static_cast<unsigned>(slot) * 4u);
        if (record != nullptr) {
            const unsigned word = At<unsigned>(record, 0x10);
            const int reason = EvaluateRecordRetirement(record, word, slot);
            if (reason != 0) {
                AudioGroupRegistry::RemoveRecordAt(slot, reason);
                --slot;
            } else {
                total += AudioGroupRegistry::AdvanceRecordAt(slot);
            }
        }
        ++slot;
    } while (slot < 0x10);
    return total;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082c400, nfs::audio::AudioGroupRegistry::AdvanceRecordAt);
NFS_DIAGNOSTIC_CODE(0x0082c400, nfs::audio::AudioGroupRegistry::AdvanceRecordAt);
NFS_BIND_CODE(0x0082c650, nfs::audio::AudioGroupRegistry::CanRetainRecordAt);
NFS_DIAGNOSTIC_CODE(0x0082c650, nfs::audio::AudioGroupRegistry::CanRetainRecordAt);
NFS_BIND_CODE(0x0082c7b0, nfs::audio::AudioGroupRegistry::ServiceCurrentRecords);
NFS_DIAGNOSTIC_CODE(0x0082c7b0, nfs::audio::AudioGroupRegistry::ServiceCurrentRecords);
