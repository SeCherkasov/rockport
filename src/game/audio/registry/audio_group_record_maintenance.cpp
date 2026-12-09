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

// Keep the original forward DWORD stores during slot compaction.
void CopyWords(void* destination, const void* source, unsigned words) {
    volatile unsigned* out = static_cast<volatile unsigned*>(destination);
    const unsigned* in = static_cast<const unsigned*>(source);
    while (words != 0) {
        *out = *in;
        ++out;
        ++in;
        --words;
    }
}
} // namespace

// Clear the reference before decrementing the count and sliding the remainder.
void AudioGroupRegistry::EraseRecordReference(unsigned char* table, void* record) {
    int slot = 0;
    while (slot <= 0x10) {
        if (At<void*>(table, 0xc0u + static_cast<unsigned>(slot) * 4u) ==
            record) {
            At<void*>(table, 0xc0u + static_cast<unsigned>(slot) * 4u) =
                nullptr;
            At<int>(table, 0x1100) -= 1;
            ++slot;
            if (slot < 0x10) {
                const int rest = 0x10 - slot;
                CopyWords(table + 0xc0 + slot * 4 - 4,
                          table + 0xc0 + slot * 4,
                          static_cast<unsigned>(rest));
                slot += rest;
            }
        }
        ++slot;
    }
}

void AudioGroupRegistry::RemoveRecordReferences(void* record) {
    void** const slots = ::nfs::Opaque(static_cast<void**>(ResidentBankSlots()));
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        unsigned char* const table = static_cast<unsigned char*>(slots[index]);
        if (table == nullptr) {
            continue;
        }
        EraseRecordReference(table, record);
    }
}

void AudioGroupRegistry::ReplaceRecordReferences(void* from, void* to) {
    void** const slots = ::nfs::Opaque(static_cast<void**>(ResidentBankSlots()));
    for (unsigned index = 0; index < ResidentBankCount; ++index) {
        unsigned char* const table = static_cast<unsigned char*>(slots[index]);
        if (table == nullptr) {
            continue;
        }
        void** entry = reinterpret_cast<void**>(table + 0xc0);
        for (int left = 0x11; left != 0; --left, ++entry) {
            if (*entry == from) {
                *entry = to;
            }
        }
    }
}

// Only bit 17 takes the low bit of flag; the raw flag word remains unsigned.
void AudioGroupRegistry::SetRecordFlag(void* record, unsigned flag) {
    void* const found = AudioGroupRegistry::FindCommandInCurrentGroup(
        At<unsigned>(record, 0xc) & 0xffffffu, 0xffffffffu);
    if (found != nullptr) {
        const unsigned word = At<unsigned>(found, 0x10);
        const unsigned mixed = ((flag << 17) ^ word) & 0x20000u;
        At<unsigned>(found, 0x10) = word ^ mixed;
    }
}

void AudioGroupRegistry::ClearCurrentRecordFlags() {
    void* head = Global<void*>(::nfs::audio::ActiveBankAddress());
    unsigned char* records = static_cast<unsigned char*>(At<void*>(head, 0x18));
    if (At<unsigned char>(records, 0xf) == 0) {
        return;
    }
    int slot = 0;
    do {
        // A record flag store may alias the pointer cells used by the next step.
        const short* order;
        __builtin_memcpy(&order, static_cast<const unsigned char*>(head) + 0x24,
                         sizeof order);
        unsigned char* const record = records + order[slot] * 4;
        if (record != nullptr) {
            ::nfs::StoreWord(
                record, 0x10, At<unsigned>(record, 0x10) & 0xfffdffffu);
            std::atomic_signal_fence(std::memory_order_seq_cst);
            __builtin_memcpy(
                &head, reinterpret_cast<const unsigned char*>(::nfs::audio::ActiveBankAddress()),
                sizeof head);
        }
        __builtin_memcpy(&records, static_cast<const unsigned char*>(head) + 0x18,
                         sizeof records);
        ++slot;
    } while (slot < static_cast<int>(At<unsigned char>(records, 0xf)));
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082c2b0, nfs::audio::AudioGroupRegistry::RemoveRecordReferences);
NFS_DIAGNOSTIC_CODE(0x0082c2b0, nfs::audio::AudioGroupRegistry::RemoveRecordReferences);
NFS_BIND_CODE(0x0082c340, nfs::audio::AudioGroupRegistry::ReplaceRecordReferences);
NFS_DIAGNOSTIC_CODE(0x0082c340, nfs::audio::AudioGroupRegistry::ReplaceRecordReferences);
NFS_BIND_CODE(0x0082c380, nfs::audio::AudioGroupRegistry::SetRecordFlag);
NFS_DIAGNOSTIC_CODE(0x0082c380, nfs::audio::AudioGroupRegistry::SetRecordFlag);
NFS_BIND_CODE(0x0082c3c0, nfs::audio::AudioGroupRegistry::ClearCurrentRecordFlags);
NFS_DIAGNOSTIC_CODE(0x0082c3c0, nfs::audio::AudioGroupRegistry::ClearCurrentRecordFlags);
