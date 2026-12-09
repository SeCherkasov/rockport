#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/banks/voice_bank_slots.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/banks/audio_module_installer.h"
#include "game/audio/banks/audio_module_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
void* CopyBlock_819670(void* destination, const void* source, unsigned bytes);
int BumpCounter_81ab00();
int UnloadSlot_81f86b(int slot);
}  // namespace nfs::audio
namespace nfs::sweep16 {
int SwapVoiceBuffer_8221d3(void* destination, int slot);
}

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
volatile Word& WordAt(unsigned address, unsigned offset = 0) {
    return *reinterpret_cast<volatile Word*>(address + offset);
}
volatile Byte& ByteAt(unsigned address) {
    return *reinterpret_cast<volatile Byte*>(address);
}
// Each named global keeps its own relocated address; no contiguous-copy assumption.
volatile Word& Flags() { return WordAt(NFS_AT(bss_009C1C18)); }
volatile Word& Allocator() { return WordAt(NFS_AT(bss_009C1C1C)); }
volatile Word& Source() { return WordAt(NFS_AT(bss_009C1C20)); }
volatile Byte& FirstReady() { return ByteAt(NFS_AT(bss_009C1C24)); }
volatile Word& SecondSlot() { return WordAt(NFS_AT(bss_009C1C28)); }
volatile Byte& SecondReady() { return ByteAt(NFS_AT(bss_009C1C2C)); }
volatile Word& Image() { return WordAt(NFS_AT(bss_009C1C30)); }
volatile Word& Name() { return WordAt(NFS_AT(bss_009C1C34)); }
volatile Word& FirstSlot() { return WordAt(NFS_AT(bss_009C1C38)); }
volatile Byte& Busy() { return ByteAt(NFS_AT(bss_009C1BF3)); }

int OpenSlot(unsigned destination, unsigned record) {
    return RegisterVoiceBankSlot(reinterpret_cast<unsigned*>(destination),
                                 reinterpret_cast<void*>(record));
}
void CopyImage(unsigned destination, unsigned source, unsigned bytes) {
    CopyBlock_819670(reinterpret_cast<void*>(destination),
                     reinterpret_cast<const void*>(source), bytes);
}
void MoveEntry(unsigned destination, unsigned slot) {
    ::nfs::sweep16::SwapVoiceBuffer_8221d3(
        reinterpret_cast<void*>(destination), Signed(slot));
}
void ReleasePrepared(unsigned source, int first, int second) {
    if (first > 0) UnloadSlot_81f86b(Signed(WordAt(source, 0x40)));
    if (second > 0) UnloadSlot_81f86b(Signed(WordAt(source, 0x44)));
}
unsigned EntryBytes(unsigned source, int status, unsigned slotOffset, unsigned sizeOffset) {
    if (status == 7) return Bits(VoiceDescriptionTable::DataBytes(Signed(WordAt(source, slotOffset))));
    return WordAt(source, sizeOffset);
}
void CopyName(unsigned source) {
    if (source == 0 || ByteAt(source) == 0) {
        Name() = 0;
        return;
    }
    unsigned end = source;
    unsigned char value;
    do { value = ByteAt(end++); } while (value != 0);
    unsigned destination = reinterpret_cast<unsigned>(
        AudioRecordArena::Allocate(end - source));
    Name() = destination;
    do {
        value = ByteAt(source++);
        ByteAt(destination++) = value;
    } while (value != 0);
}
bool PublishEntry(volatile Word& slot, volatile Byte& ready) {
    if (CodeAt<int()>(0x00822352u)() <= 0) return false;
    const unsigned index = slot;
    const int bytes = VoiceDescriptionTable::DataBytes(Signed(index));
    auto* const allocate = reinterpret_cast<AudioModuleInstaller::Allocate*>(Allocator());
    void* const room = allocate(bytes);
    const unsigned freshIndex = slot;
    MoveEntry(reinterpret_cast<unsigned>(room), freshIndex);
    ready = 1;
    return true;
}
void FinishInstall() {
    SoundCallbackRegistry::Remove(&AudioModuleInstaller::Poll);
    ::nfs::audio::AudioLibraryMutex::Enter();
    const unsigned flags = Flags();
    const unsigned image = Image();
    const unsigned fixupsOffset = WordAt(image, 0x30);
    const unsigned name = Name();
    const unsigned fixups = Source() + fixupsOffset;
    AudioModuleRegistry::Bind(reinterpret_cast<void*>(image),
        reinterpret_cast<void*>(fixups), reinterpret_cast<const char*>(name), Signed(flags));
    const unsigned firstImage = Image();
    const unsigned first = FirstSlot();
    WordAt(firstImage, 0x40) = first;
    const unsigned secondImage = Image();
    const unsigned second = SecondSlot();
    WordAt(secondImage, 0x44) = second;
    const unsigned copiedName = Name();
    if (copiedName != 0) AudioRecordArena::Release(copiedName);
    Busy() = 0;
    ::nfs::audio::AudioLibraryMutex::Leave();
}
}  // namespace

__attribute__((noipa)) int AudioModuleInstaller::PrepareIncoming(volatile unsigned* input) {
    if (ByteAt(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) return -10;
    const unsigned notify = WordAt(NFS_AT(bss_009C1C10));
    const unsigned source = input[0];
    unsigned current = source;
    if (notify != 0) reinterpret_cast<void*(*)()>(notify)();
    WordAt(source, 0x3c) = Bits(BumpCounter_81ab00());
    int first = 0;
    int second = 0;
    int answer = 0;
    bool failed = false;
    const unsigned firstOffset = WordAt(source, 0x20);
    if (firstOffset != 0) {
        first = OpenSlot(source + 0x40u, source + firstOffset);
        if (first < 0) { answer = first; failed = true; }
    }
    if (!failed) {
        const unsigned secondOffset = WordAt(source, 0x28);
        if (secondOffset != 0) {
            second = OpenSlot(source + 0x44u, source + secondOffset);
            if (second < 0) { answer = second; failed = true; }
        }
    }
    unsigned firstEnd = 0;
    if (!failed) {
        firstEnd = WordAt(source, 0x18);
        firstEnd += EntryBytes(source, first, 0x40, 0x24);
        const unsigned secondBytes = EntryBytes(source, second, 0x44, 0x2c);
        const unsigned alignment = WordAt(source, 0x14);
        auto* const relocate = reinterpret_cast<Relocate*>(input[3]);
        answer = relocate(reinterpret_cast<void*>(source), Signed(firstEnd + secondBytes),
                          Signed(alignment));
        if (answer == 0) { answer = -6; failed = true; }
    }
    if (failed) {
        ReleasePrepared(source, first, second);
        return answer;
    }
    const unsigned moved = Bits(answer);
    if (moved != source) {
        CopyImage(moved, source, WordAt(source, 0x18));
        current = moved;
        if (Bits(first) > 0) {
            const unsigned bytes = WordAt(moved, 0x18);
            const unsigned slot = WordAt(moved, 0x40);
            MoveEntry(moved + bytes, slot);
        }
    }
    if (second > 0 && (moved != source || first == 7)) {
        const unsigned slot = WordAt(current, 0x44);
        MoveEntry(moved + firstEnd, slot);
    }
    const unsigned flags = input[2];
    const unsigned fixupsOffset = WordAt(current, 0x30);
    const unsigned name = input[1];
    AudioModuleRegistry::Bind(reinterpret_cast<void*>(current),
        reinterpret_cast<void*>(source + fixupsOffset),
        reinterpret_cast<const char*>(name), Signed(flags));
    return Signed(WordAt(current, 0x3c));
}

__attribute__((noipa)) int AudioModuleInstaller::BeginIncoming(volatile unsigned* input) {
    if (ByteAt(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) return -10;
    const unsigned allocate = input[3];
    const unsigned source = input[0];
    Busy() = 1;
    Source() = source;
    Allocator() = allocate;
    ::nfs::audio::AudioLibraryMutex::Enter();
    CopyName(input[1]);
    Flags() = input[2];
    ::nfs::audio::AudioLibraryMutex::Leave();
    FirstSlot() = ~0u;
    SecondSlot() = ~0u;
    FirstReady() = 0;
    SecondReady() = 0;
    Image() = source;
    const unsigned bytes = WordAt(source, 0x18);
    auto* const allocator = reinterpret_cast<Allocate*>(Allocator());
    const unsigned room = reinterpret_cast<unsigned>(allocator(Signed(bytes)));
    Image() = room;
    CopyImage(room, source, bytes);
    const unsigned handle = Bits(BumpCounter_81ab00());
    const unsigned image = Image();
    WordAt(image, 0x3c) = handle;
    SoundCallbackRegistry::Append(&Poll);
    Poll();
    const unsigned installed = Image();
    return Signed(WordAt(installed, 0x3c));
}

void AudioModuleInstaller::Poll() {
    bool publishFirst = false;
    if (FirstReady() == 0) {
        if (Signed(FirstSlot()) >= 0) publishFirst = true;
        else {
            const unsigned image = Image();
            const unsigned offset = WordAt(image, 0x20);
            if (offset != 0) {
                const unsigned source = Source();
                OpenSlot(NFS_AT(bss_009C1C38), source + offset);
            } else FirstReady() = 1;
        }
    }
    // The request publishes through its slot output; read it again afterwards.
    if (!publishFirst && Signed(FirstSlot()) >= 0 && FirstReady() == 0) publishFirst = true;
    if (publishFirst && !PublishEntry(FirstSlot(), FirstReady())) return;

    bool publishSecond = false;
    if (SecondReady() == 0) {
        if (Signed(SecondSlot()) >= 0) publishSecond = true;
        else {
            const unsigned image = Image();
            const unsigned offset = WordAt(image, 0x28);
            if (offset != 0) {
                const unsigned source = Source();
                OpenSlot(NFS_AT(bss_009C1C28), source + offset);
            } else SecondReady() = 1;
        }
    }
    if (!publishSecond) {
        if (Signed(SecondSlot()) >= 0) {
            if (SecondReady() == 0) publishSecond = true;
        } else if (SecondReady() == 0) return;
    }
    if (publishSecond && !PublishEntry(SecondSlot(), SecondReady())) return;
    FinishInstall();
}
}  // namespace nfs::audio
