#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    T* place = reinterpret_cast<T*>(address);
    __asm__("" : "+r"(place));
    return *place;
}

using AddEntryFn = void(void* record, const void* entry);

unsigned char* CurrentGroup() {
    return Global<unsigned char*>(::nfs::audio::ActiveBankAddress());
}
} // namespace

void AudioGroupRegistry::PrepareValueEvent(unsigned key, unsigned value,
                                          unsigned* record, unsigned* entry) {
    // Keep the eight original DWORD initializations and the raw three-word entry.
    record[0] = 0u;
    record[1] = 0u;
    record[2] = 0u;
    record[3] = 0u;
    record[4] = 0u;
    record[5] = 0u;
    record[6] = 0u;
    record[7] = 0u;

    entry[1] = 0x4ffu;
    entry[2] = (value & 0xffffu) | 0xff0000u;
    entry[0] = key;
    ::nfs::CodeAt<AddEntryFn>(0x0082e820u)(record, entry);
}

int AudioGroupRegistry::DispatchValueEvent(unsigned key, void* record) {
    void* copy = nullptr;
    int result = -8;
    for (unsigned group = 0; group < ResidentBankCount; ++group) {
        if (AudioGroupRegistry::ActivateBank(static_cast<unsigned char>(group), key) == 0) {
            continue;
        }
        if (copy == nullptr) {
            copy = AudioGroupRegistry::CopyRecordToCurrentArena(record);
            if (copy == nullptr) {
                continue;
            }
        }
        result = AudioGroupRegistry::SubmitRecord(key, copy);
    }

    return result;
}

int AudioGroupRegistry::DispatchExistingEvent(unsigned mask, unsigned wanted,
                                             unsigned command) {
    void* copy = nullptr;
    int result = -8;
    for (unsigned group = 0; group < ResidentBankCount; ++group) {
        if (AudioGroupRegistry::ActivateBank(static_cast<unsigned char>(group), mask) == 0) {
            continue;
        }
        void* const device = At<void*>(CurrentGroup(), 0x18);
        const unsigned char number = At<unsigned char>(device, 0xc);
        if ((wanted & (0x1000000u << number)) == 0) {
            continue;
        }
        void* const found =
            AudioGroupRegistry::FindCommandInCurrentGroup(command, 0xffffffffu);
        if (found == nullptr) {
            continue;
        }
        if ((At<unsigned>(found, 0x10) & 0x20000u) != 0) {
            result = -8;
            continue;
        }
        if (copy == nullptr) {
            copy = AudioGroupRegistry::CopyRecordToCurrentArena(found);
            if (copy == nullptr) {
                continue;
            }
        }
        void* const owner = ResidentBankSlots()[group];
        result = AudioGroupRegistry::SubmitRecord(At<unsigned>(owner, 0x14), copy);
    }

    return result;
}

// 0x00829030: one arena copy is shared by every accepting group.
int AudioGroupRegistry::BroadcastValueEvent(unsigned key, unsigned value) {
    if (Acquire() == 0) {
        return -0x12;
    }
    unsigned record[8];
    unsigned entry[3];
    PrepareValueEvent(key, value, record, entry);
    const int result = DispatchValueEvent(key, record);
    Release();
    return result;
}

// 0x0082C490: the key selects a device and an existing command.
int AudioGroupRegistry::DispatchEvent(unsigned mask, unsigned key) {
    if (Acquire() == 0) {
        return -0x12;
    }
    const unsigned wanted = key & 0x0f000000u;
    const unsigned command = key & 0x00ffffffu;
    const int result = DispatchExistingEvent(mask, wanted, command);
    Release();
    return result;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00829030, nfs::audio::AudioGroupRegistry::BroadcastValueEvent);
NFS_DIAGNOSTIC_CODE(0x00829030, nfs::audio::AudioGroupRegistry::BroadcastValueEvent);
NFS_BIND_CODE(0x0082c490, nfs::audio::AudioGroupRegistry::DispatchEvent);
NFS_DIAGNOSTIC_CODE(0x0082c490, nfs::audio::AudioGroupRegistry::DispatchEvent);
