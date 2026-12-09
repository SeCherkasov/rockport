#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/registry/audio_group_registry.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
using CountEntries = int NFS_THISCALL(void*);
using FindEntry = void* NFS_THISCALL(void*, int);
using CheckRead = int NFS_THISCALL(void*, unsigned, void*);
using PrepareEntry = unsigned NFS_THISCALL(void*, int, unsigned);
using EntryReady = int NFS_THISCALL(void*, int);
using InstallEntry = void NFS_THISCALL(void*, int, unsigned);
using RetireEntry = int NFS_THISCALL(void*, int);
using EntryWord = unsigned __attribute__((may_alias));

template<class Function>
Function* DriverMethod(void* driver, unsigned offset) {
    auto* const table = *reinterpret_cast<const unsigned char* volatile*>(driver);
    return *reinterpret_cast<Function* const volatile*>(table + offset);
}
int IncomingIndex(const volatile unsigned* words) {
    const unsigned word = words[1];
    return __builtin_bit_cast(int, word);
}
SoundTrackRecord* IncomingCommand(const volatile unsigned* words) {
    return reinterpret_cast<SoundTrackRecord*>(words[0]);
}
SoundTrackBankEntry* PublishedEntry(const volatile unsigned* words) {
    return reinterpret_cast<SoundTrackBankEntry*>(words[1]);
}

int PrepareLoadedBlock(SoundTrackRecord* command, SoundTrackBankEntry* entry,
                       int index, SoundTrackBankEntry*& published,
                       volatile unsigned* words) {
    if (command->pendingLoad.active == 0) return 0;
    void* const loader = *reinterpret_cast<void* volatile*>(NFS_AT(bss_009C29A8));
    const unsigned ticket = command->pendingLoad.ticket;
    // The loader receives the actual public block DWORD, not a private copy.
    void** const blockWord = const_cast<void**>(&entry->block);
    if (DriverMethod<CheckRead>(loader, 0x1c)(loader, ticket, blockWord) == 0) return -9999;

    void* const driver = command->driver;
    command->pendingLoad.ticket = 0xbedfacedu;
    void* const block = entry->block;
    const unsigned handle = DriverMethod<PrepareEntry>(driver, 0x7c)(
        driver, index, reinterpret_cast<unsigned>(block));
    command->pendingLoad.handle = handle;
    published = PublishedEntry(words);
    command->pendingLoad.active = 0;
    return 0;
}

int InstallPreparedBlock(SoundTrackRecord* command, int index,
                         SoundTrackBankEntry*& published, volatile unsigned* words) {
    if (command->pendingLoad.index < 0) return 0;
    void* driver = command->driver;
    if (DriverMethod<EntryReady>(driver, 0x80)(driver, index) == 0) return -9999;
    const unsigned handle = command->pendingLoad.handle;
    driver = command->driver;
    DriverMethod<InstallEntry>(driver, 0x84)(driver, index, handle);
    published = PublishedEntry(words);
    command->pendingLoad.handle = 0;
    command->pendingLoad.index = -1;
    return 0;
}

struct EntrySizes { unsigned first; unsigned second; };
EntrySizes SnapshotEntry(const SoundTrackBankEntry* entry) {
    auto* const source = reinterpret_cast<const volatile EntryWord*>(entry);
    EntrySizes result{};
    // Retain all ten original DWORD reads before retirement can destroy entry.
    // Only the two sizes are used afterwards; no native private frame is copied.
    for (unsigned word = 0; word < 10; ++word) {
        const unsigned value = source[word];
        if (word == 2) result.first = value;
        if (word == 3) result.second = value;
    }
    return result;
}
} // namespace

int SoundTrackCommands::CompleteTrackLoadIncoming(volatile unsigned* words) {
    const int index = IncomingIndex(words);
    if (index < 0) return -8;
    SoundTrackRecord* const command = IncomingCommand(words);
    void* driver = command->driver;
    if (index >= DriverMethod<CountEntries>(driver, 0x6c)(driver)) return -8;
    driver = command->driver;
    auto* const entry = static_cast<SoundTrackBankEntry*>(
        DriverMethod<FindEntry>(driver, 0x74)(driver, index));
    words[1] = reinterpret_cast<unsigned>(entry);
    if (entry == nullptr || entry->block == nullptr) return -8;

    SoundTrackBankEntry* published = entry;
    int result = PrepareLoadedBlock(command, entry, index, published, words);
    if (result != 0) return result;
    result = InstallPreparedBlock(command, index, published, words);
    if (result != 0) return result;
    published->index = index;
    published->state = 1;
    return 0;
}

int SoundTrackCommands::RetireLoadedTrackIncoming(const volatile unsigned* words) {
    const int initialIndex = IncomingIndex(words);
    if (initialIndex < 0) return -8;
    SoundTrackRecord* const command = IncomingCommand(words);
    void* driver = command->driver;
    if (initialIndex >= DriverMethod<CountEntries>(driver, 0x6c)(driver)) return -8;
    driver = command->driver;
    auto* const entry = static_cast<SoundTrackBankEntry*>(
        DriverMethod<FindEntry>(driver, 0x74)(driver, initialIndex));
    if (entry == nullptr) return -8;

    const short tag = command->recordTag.value;
    const EntrySizes sizes = SnapshotEntry(entry);
    int index;
    if (tag >= 0) {
        const unsigned selected = AudioGroupRegistry::LookupRecordValue(static_cast<int>(tag));
        index = IncomingIndex(words);
        if (static_cast<int>(selected >> 16) == index) {
            // Retain the existing exact stop boundary; its provider is out of scope.
            ::nfs::CodeAt<void(void*)>(0x00829260u)(command);
        }
    } else {
        index = IncomingIndex(words);
    }
    driver = command->driver;
    const int result = DriverMethod<RetireEntry>(driver, 0x88)(driver, index);
    const unsigned firstTotal = command->firstLoadedSize;
    const unsigned secondTotal = command->secondLoadedSize;
    const int pending = command->pendingLoad.index;
    command->firstLoadedSize = firstTotal - sizes.first;
    command->secondLoadedSize = secondTotal - sizes.second;
    if (pending == index) command->pendingLoad.index = -1;
    return result;
}

__attribute__((naked, noipa))
int SoundTrackCommands::CompleteTrackLoad(SoundTrackRecord*, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&SoundTrackCommands::CompleteTrackLoadIncoming) : "memory");
}
__attribute__((naked, noipa))
int SoundTrackCommands::RetireLoadedTrack(SoundTrackRecord*, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret\n\t"
        : : [body] "i" (&SoundTrackCommands::RetireLoadedTrackIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00830640, nfs::audio::SoundTrackCommands::CompleteTrackLoad);
NFS_DIAGNOSTIC_CODE(0x00830640, nfs::audio::SoundTrackCommands::CompleteTrackLoad);
NFS_BIND_CODE(0x00830890, nfs::audio::SoundTrackCommands::RetireLoadedTrack);
NFS_DIAGNOSTIC_CODE(0x00830890, nfs::audio::SoundTrackCommands::RetireLoadedTrack);
