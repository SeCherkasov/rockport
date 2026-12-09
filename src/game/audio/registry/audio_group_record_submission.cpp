#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/registry/audio_group_registry_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

} // namespace

// The command record is borrowed: count byte+0F, stride12 entries+18.
// It is not the stream-track record whose +08 word is a flags field.
void AudioGroupRegistry::RenumberRecordEntries(void* record) {
    unsigned char* entries = static_cast<unsigned char*>(record) + 0x18;
    int first = 0;
    int second = -1;
    const unsigned total = At<unsigned char>(record, 0x0f);
    for (unsigned index = 0; index < total; ++index) {
        unsigned* slot = reinterpret_cast<unsigned*>(entries + index * 12u);
        const unsigned value = *slot;
        int chosen;
        if ((value & 0x7f00u) != 0x100u) {
            chosen = first;
        } else {
            // The original reads the three bits out and switches on the
            // number through a jump table. Left alone, GCC turns the two
            // range tests below back into one mask on the whole word --
            // `value & 0x600000` -- and 0x00600000 lands inside the image,
            // where `make consts` cannot tell a mask from an address. The
            // barrier keeps the number a number.
            unsigned kind = (value >> 20) & 7u;
            __asm__("" : "+r"(kind));
            if (kind > 4u) {
                continue;
            }
            if (kind <= 1u) {
                chosen = first;
                ++first;
                ++second;
            } else if (kind <= 3u) {
                chosen = second;
            } else {
                --first;
                --second;
                chosen = first;
            }
        }
        *slot = value ^ (((static_cast<unsigned>(chosen) << 26) ^ value) &
                         0x1c000000u);
    }
}

int AudioGroupRegistry::DispatchRecordToGroups(unsigned accepted, void* record) {
    int answer = -8;
    void** registries = ResidentBankSlots();
    __asm__("" : "+r"(registries));
    for (unsigned which = 0; which < ResidentBankCount; ++which) {
        void* registry = registries[which];
        if (registry == nullptr) {
            continue;
        }
        const unsigned mask = At<unsigned>(registry, 0x14);
        if ((mask & accepted) != mask) {
            continue;
        }
        const int used = At<int>(registry, 0x1100);
        if (used >= 0x10) {
            return -13;
        }

        void* singleton = NFS_OBJ(bss_009C29A8);
        void** table = *reinterpret_cast<void***>(singleton);
        using MakeFn = void* NFS_THISCALL(void*);
        answer = 0;
        void* made = reinterpret_cast<MakeFn*>(table[4])(singleton);

        At<void*>(record, 0x08) = made;
        At<void*>(record, 0x00) = made;

        // Both stores re-read the registry pointer out of the table rather
        // than reusing the one loaded at the top of the turn: the call above
        // is free to have moved it, and the original spells the re-read out
        // twice.
        At<void*>(registries[which], 0xc0u + static_cast<unsigned>(used) * 4u) =
            record;
        At<int>(registries[which], 0x1100) = used + 1;
    }
    return answer;
}

// 0x0082C020: number the complete record before any registry callback.
int AudioGroupRegistry::SubmitRecord(unsigned selector, void* record) {
    const unsigned accepted = selector & 0xff000000u;
    RenumberRecordEntries(record);
    return DispatchRecordToGroups(accepted, record);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0082c020, nfs::audio::AudioGroupRegistry::SubmitRecord);
NFS_DIAGNOSTIC_CODE(0x0082c020, nfs::audio::AudioGroupRegistry::SubmitRecord);
