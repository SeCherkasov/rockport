#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/sound_profile_tables.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/mixer/mixer_thread_service.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/device/sound_settings_page.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int LibraryUp_81b92f();
int DropRecords_81febc();
int Stop_8205a2(int mode);
int ArenaPercent_81e9e2();
void ZeroFill_822050(void* block, int bytes);
void ShiftSix_81eb3d(int delta);
void SetUpSpeakerLayout_81fed2();
void BuildPanTables_81fb87();
namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char;
int Signed(unsigned value) { return __builtin_bit_cast(int, value); }
volatile Word& WordAt(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
volatile Byte& ByteAt(unsigned address) {
    return *reinterpret_cast<volatile Byte*>(address);
}
volatile AudioLibraryState& State() {
    return AudioCallbackState().library;
}
volatile Word& VoiceTable() { return WordAt(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())); }
volatile Word& EntryTable() { return WordAt(NFS_AT(bss_009C21F8)); }
volatile Word& ChannelsPerVoice() { return WordAt(NFS_ADDR(AudioVoiceLaneState().channelCount)); }
volatile AudioLibraryVoiceRecord& VoiceRecord(unsigned offset) {
    const unsigned table = VoiceTable();
    return *reinterpret_cast<volatile AudioLibraryVoiceRecord*>(table + offset);
}
void CallOptional(unsigned cell) {
    const unsigned hook = WordAt(cell);
    if (hook != 0) reinterpret_cast<void(*)()>(hook)();
}
}  // namespace

int AudioLibraryLifecycle::Shutdown() {
    if (static_cast<unsigned char>(LibraryUp_81b92f()) == 0) return -14;
    CallOptional(NFS_AT(bss_009C21D4));
    CallOptional(NFS_AT(bss_009C21DC));
    CallOptional(NFS_AT(bss_009C21E0));
    CallOptional(NFS_AT(bss_009C21EC));
    CallOptional(NFS_AT(bss_009C21E8));
    DropRecords_81febc();
    const unsigned finalHook = WordAt(NFS_AT(bss_009C21E4));
    if (finalHook != 0) reinterpret_cast<void(*)(int)>(finalHook)(-1);
    Stop_8205a2(0);
    ::nfs::audio::AudioLibraryMutex::Enter();
    AudioRecordArena::Release(VoiceTable());
    AudioRecordArena::Release(EntryTable());
    ::nfs::audio::AudioLibraryMutex::Leave();
    const int answer = ArenaPercent_81e9e2();
    State().ready = 0;
    AudioLibraryMutex::Close();
    return answer;
}

int AudioLibraryLifecycle::BuildVoiceTables() {
    const int initialCount = State().voiceCount;
    const unsigned channels = ChannelsPerVoice();
    const unsigned bytes = (channels + 0x24u) * static_cast<unsigned>(initialCount) * 4u;
    void* const block = AudioRecordArena::Allocate(bytes);
    VoiceTable() = reinterpret_cast<unsigned>(block);
    ZeroFill_822050(block, Signed(bytes));

    int count = State().voiceCount;
    const unsigned table = VoiceTable();
    unsigned cursor = table + static_cast<unsigned>(count) * 0x90u;
    unsigned index = 0;
    unsigned recordOffset = 0;
    while (Signed(index) < count) {
        VoiceRecord(recordOffset).gainArray = cursor;
        unsigned length = ChannelsPerVoice();
        unsigned slot = 0;
        while (Signed(slot) < Signed(length)) {
            const unsigned gains = VoiceRecord(recordOffset).gainArray;
            WordAt(gains + slot * 4u) = 0x3f800000u;
            length = ChannelsPerVoice();
            ++slot;
        }
        cursor += length * 4u;
        count = State().voiceCount;
        ++index;
        recordOffset += 0x90u;
    }
    return 0;
}

__attribute__((noipa)) int AudioLibraryLifecycle::StartIncoming(volatile unsigned* input) {
    const unsigned char wasReady = State().ready;
    static_cast<volatile char&>(SoundProfileState().authorPrefix[0]) = 'S';
    if (wasReady != 0) return 0;
    const unsigned zeroBytes = input[1];
    void* const zeroBlock = reinterpret_cast<void*>(input[0]);
    ZeroFill_822050(zeroBlock, Signed(zeroBytes));
    const unsigned arenaBytes = input[1];
    void* const arena = reinterpret_cast<void*>(input[0]);
    AudioRecordArena::Initialize(arena, Signed(arenaBytes));
    if (State().voiceCount == 0) {
        void* const page = reinterpret_cast<void*>(NFS_ADDR(AudioSettingsState().page));
        const int reply = SoundSettingsPage::Snapshot(page);
        if (reply < 0) return reply;
        SoundSettingsPage::Adopt(page);
    }
    ShiftSix_81eb3d(Signed(WordAt(NFS_ADDR(AudioSettingsState().page.format.channelShift))));
    AudioLibraryMutex::Create();
    State().ready = 1;
    ::nfs::audio::AudioLibraryMutex::Enter();
    BuildVoiceTables();
    const unsigned entries = *reinterpret_cast<volatile Half*>(NFS_ADDR(AudioSettingsState().page.format.entryCount));
    void* const entryTable = AudioRecordArena::Allocate(entries << 3);
    EntryTable() = reinterpret_cast<unsigned>(entryTable);
    ::nfs::audio::AudioLibraryMutex::Leave();
    WordAt(NFS_ADDR(AudioVoiceLaneState().levelScale)) = 0x3f800000u;
    State().serviceTicks = 0;
    State().listenerCount = 0;
    State().voiceServiceHookCount = 0;
    State().deviceCallbackCount = 0;
    const int opened = MixerThreadService::ResetDevice(0);
    if (opened < 0) {
        Stop_8205a2(0);
        AudioLibraryMutex::Close();
        State().ready = 0;
        return opened;
    }
    const unsigned firstChannels = ByteAt(NFS_ADDR(AudioSettingsState().page.format.secondChannels));
    const unsigned secondChannels = ByteAt(NFS_ADDR(AudioSettingsState().page.format.firstChannels));
    ByteAt(NFS_AT(bss_009C1FD8)) = static_cast<unsigned char>(firstChannels + secondChannels);
    SetUpSpeakerLayout_81fed2();
    BuildPanTables_81fb87();
    return 0;
}
}  // namespace nfs::audio
