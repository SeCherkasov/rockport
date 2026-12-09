#include "game/audio/registry/audio_group_registry_slots.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
} // namespace

// Only the first bank accepting the narrowed mask contributes to the count.
int AudioGroupRegistry::CountActiveSlots(unsigned mask) {
    if (AudioGroupRegistry::Acquire() == 0) {
        return -0x12;
    }
    int total = 0;
    const unsigned narrowed = mask & 0xf000000u;
    int bank = 0;
    while (bank < 4) {
        if (AudioGroupRegistry::ActivateBank(bank, narrowed) != 0) {
            total = CountOccupiedSlots(
                static_cast<const AudioGroup*>(Global<void*>(::nfs::audio::ActiveBankAddress())));
            break;
        }
        ++bank;
    }
    AudioGroupRegistry::Release();
    return total;
}

// Count nonzero raw words in the observed sixteen-slot C0..FC run.
int AudioGroupRegistry::CountOccupiedSlots(const AudioGroup* group) {
    int total = 0;
    for (unsigned slot = 0; slot < 16; ++slot) {
        if (group->activeSlots[slot] != 0) {
            ++total;
        }
    }
    return total;
}

unsigned AudioGroupRegistry::ResolveChannelKey(int device, int channel) {
    const unsigned device_bit = 0x1000000u << device;
    const unsigned channel_bit = 1u << channel;
    unsigned answer[15];
    int attempt = 1;
    do {
        const unsigned key =
            ((0x10000000u << attempt) | device_bit) + channel_bit;
        AudioGroupRegistry::SendCommand(key, reinterpret_cast<int>(answer));
        if (static_cast<int>(answer[0]) >= 0) {
            return key;
        }
        --attempt;
    } while (attempt >= 0);
    return 0;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0082c140, nfs::audio::AudioGroupRegistry::CountActiveSlots);
NFS_DIAGNOSTIC_CODE(0x0082c140, nfs::audio::AudioGroupRegistry::CountActiveSlots);
NFS_BIND_CODE(0x0082cd60, nfs::audio::AudioGroupRegistry::ResolveChannelKey);
NFS_DIAGNOSTIC_CODE(0x0082cd60, nfs::audio::AudioGroupRegistry::ResolveChannelKey);
