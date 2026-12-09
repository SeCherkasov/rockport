#include "game/audio/commands/sound_track_commands.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
namespace {
using CountEntries = int NFS_THISCALL(void*);
using FindEntry = void* NFS_THISCALL(void*, int);

template<class Function>
Function* DriverMethod(void* driver, unsigned offset) {
    auto* const table = *reinterpret_cast<const unsigned char* volatile*>(driver);
    return *reinterpret_cast<Function* const volatile*>(table + offset);
}

struct EarliestLoadedEntry {
    int stamp = 0x07ffffff;
    int index = -1;

    void Consider(const SoundTrackBankEntry* entry, int candidate) {
        if (entry == nullptr) return;
        const int candidateStamp = entry->lastUse;
        // Negative stamps and the upper sentinel never participate; ties keep
        // the first entry encountered in the current driver traversal.
        if (candidateStamp >= 0 && candidateStamp < stamp) {
            stamp = candidateStamp;
            index = candidate;
        }
    }
};

int FindEarliestLoadedEntry(SoundTrackRecord* command) {
    EarliestLoadedEntry earliest;
    void* driver = command->driver;
    int count = DriverMethod<CountEntries>(driver, 0x6c)(driver);
    unsigned slot = 0;
    while (__builtin_bit_cast(int, slot) < count) {
        driver = command->driver;
        auto* const entry = static_cast<SoundTrackBankEntry*>(
            DriverMethod<FindEntry>(driver, 0x74)(driver, __builtin_bit_cast(int, slot)));
        earliest.Consider(entry, __builtin_bit_cast(int, slot));

        // Both the driver and its count may change in the entry callback.
        driver = command->driver;
        ++slot;
        count = DriverMethod<CountEntries>(driver, 0x6c)(driver);
    }
    return earliest.index;
}
} // namespace

int SoundTrackCommands::RetireEarliestLoadedTrack(SoundTrackRecord* command) {
    const int index = FindEarliestLoadedEntry(command);
    if (index == -1) return 0;
    return RetireLoadedTrack(command, index);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00830970, nfs::audio::SoundTrackCommands::RetireEarliestLoadedTrack);
NFS_DIAGNOSTIC_CODE(0x00830970, nfs::audio::SoundTrackCommands::RetireEarliestLoadedTrack);
