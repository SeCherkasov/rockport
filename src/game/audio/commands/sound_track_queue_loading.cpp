#include "game/audio/commands/sound_track_commands.h"
#include "game/string/formatting/formatter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {

namespace {
using CountEntries = int NFS_THISCALL(void*);
using FindEntry = void* NFS_THISCALL(void*, int);
using MakeEntry = void* NFS_THISCALL(void*);
using LoadFile = void* NFS_THISCALL(void*, const char*, unsigned*, int);

template<class Function>
Function* DriverMethod(void* driver, unsigned offset) {
    auto* const table = *reinterpret_cast<const unsigned char* volatile*>(driver);
    return *reinterpret_cast<Function* const volatile*>(table + offset);
}
SoundTrackRecord* IncomingCommand(const volatile unsigned* words) {
    return reinterpret_cast<SoundTrackRecord*>(words[0]);
}

void FormatTrackPath(char* output, SoundTrackRecord* command, int index) {
    const char* const base = &command->pathStart;
    const unsigned keepWord = TextLength(base) - 4u;
    const int keep = __builtin_bit_cast(int, keepWord);
    ::nfs::str::format::PrintfFormatter::PrintBuffer(output, reinterpret_cast<const char*>(NFS_AT(rdata_008C6174)),
                     keep, base, index);
}

void* BeginTrackRead(volatile unsigned* words, const char* path) {
    // Size precedes the loader snapshot; the actual index word becomes ticket.
    const unsigned bytesWord = words[2];
    void* const loader = *reinterpret_cast<void* volatile*>(NFS_AT(bss_009C29A8));
    words[1] = 0xbedfacedu;
    unsigned* const ticket = const_cast<unsigned*>(words + 1);
    return DriverMethod<LoadFile>(loader, 0x18)(
        loader, path, ticket, __builtin_bit_cast(int, bytesWord));
}

void PublishPendingLoad(SoundTrackRecord* command, int index, unsigned ticket) {
    command->pendingLoad.index = index;
    command->pendingLoad.active = 1;
    command->pendingLoad.ticket = ticket;
}
} // namespace

int SoundTrackCommands::QueueTrackIncoming(volatile unsigned* words) {
    // The index is held once, before the first command-pointer read.
    const unsigned indexWord = words[1];
    const int index = __builtin_bit_cast(int, indexWord);
    if (index < 0) return -8;
    SoundTrackRecord* const initial = IncomingCommand(words);
    void* driver = initial->driver;
    if (index >= DriverMethod<CountEntries>(driver, 0x6c)(driver)) return -8;
    if (initial->pendingLoad.index >= 0) return -9999;
    driver = initial->driver;
    if (DriverMethod<FindEntry>(driver, 0x74)(driver, index) != nullptr) return -188;
    driver = initial->driver;
    auto* const entry = static_cast<SoundTrackBankEntry*>(
        DriverMethod<MakeEntry>(driver, 0x78)(driver));
    if (entry == nullptr) return -13;

    entry->state = 0;
    entry->index = index;
    char path[0x200];
    path[0] = 0;
    FillBlock(path + 1, 0, 0x1ff);
    FormatTrackPath(path, IncomingCommand(words), index);
    void* const block = BeginTrackRead(words, path);
    entry->block = block;
    // Native retains the created entry on read failure; no rollback is added.
    if (block == nullptr) return -39;

    SoundTrackRecord* const command = IncomingCommand(words);
    const unsigned ticket = words[1];
    PublishPendingLoad(command, index, ticket);
    CompleteTrackLoad(command, index);
    return 0;
}

// Only original public argument words are borrowed, not native private homes.
__attribute__((naked, noipa))
int SoundTrackCommands::QueueTrack(SoundTrackRecord*, int, int) {
    __asm__ volatile(
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[body]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [body] "i" (&SoundTrackCommands::QueueTrackIncoming) : "memory");
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00830750, nfs::audio::SoundTrackCommands::QueueTrack);
NFS_DIAGNOSTIC_CODE(0x00830750, nfs::audio::SoundTrackCommands::QueueTrack);
