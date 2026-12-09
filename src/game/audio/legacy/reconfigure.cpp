#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/device/audio_settings_page_storage.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/mixer/mixer_thread_service.h"
#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/device/sound_settings_page.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int DropRecords_81febc();;
using DropRecords_81febcFn = int();;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int SetMode_81ef6f(void* target, int mode);
int Stop_8205a2(int mode);
unsigned Count_821867(void* record);
void SetUpSpeakerLayout_81fed2();
}  // namespace nfs::audio



// 0x0081B841: put the pending settings into effect and rebuild everything that
// hangs off them, but only while nothing is playing.
//
// Three refusals come first and all three answer -5: the library is not up, the
// count 0x00821867 works out is above nought, or any slot of the table behind
// 0x009C22FC is still taken. After them the body is a fixed sequence, and the
// two flips of the byte at 0x009C2188 in the middle of it are the point: the
// page is adopted with the library marked down, so that nothing else walks in
// between 0x0081E6AE reading it and the tables being rebuilt.
//
// The frame is written oddly and it is worth reading once. `lea ebp,[esp-0x78]`
// puts the frame pointer BELOW the stack pointer, so the locals are addressed
// from both sides of it -- the settings page at [ebp-0x60] and a twelve-byte
// block at [ebp+0x6c] -- and the epilogue puts it back with `add ebp,0x78`
// before `leave`. Both blocks are ordinary locals; the displacement is a
// code-size trick and nothing more.
//
// Both sizes are taken from the callee rather than from the name.
// 0x0081E639 copies 0x33 dwords out (`audio/devicetables.cpp` has it), which is
// the 0xCC that `audio/deviceprops.cpp` already names kSettingsBlockSize, and
// 0x0081E6AE reads back to +0xB8 plus five dwords -- the same 0xCC. 0x00821867
// opens by zeroing twelve bytes of what it is given.

namespace nfs::audio {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The settings page. The size is the callee's, not a round number.
constexpr unsigned kSettingsBlockSize = 0xccu;

// 0x00821867: zeroes twelve bytes of the caller's block, then answers a word
// widened without sign (`movzx eax,ax`). Not ours.
using CountFn = unsigned(void* block);

// Not ours either: 0x0081FEBC drops the record named by 0x009C2284 under the
// lock; 0x008205A2 does the same for 0x009C2014 after handing its argument to
// 0x00820416; 0x00820CCF and 0x0081FB87 are cdecl too -- the single `add
// esp,0x20` on 0x0081B911 takes back all eight outstanding words, so not one
// of these calls cleans up after itself.
using DropRecordsFn = int ();
using StopFn = int(int flag);
using RebuildFn = int();

// Ours: SoundSettingsPage and `audio/devicetables.cpp` (0x0081EF6F,
// 0x0081E6AE, 0x0081E784), `audio/validate.cpp` (0x0081EAE9) and
// `audio/setupspeakerlayout.cpp` (0x0081FED2).
using SetModeFn = int(void* target, int mode);
using SpeakerLayoutFn = void();

// 0x009C21D8 and 0x009C21F0: two hooks, each called if it is there at all.
// Plain data slots, so cdecl with no words -- `call eax` and nothing else.
using HookFn = void();

}  // namespace

// 0x0081B841, body 238 bytes, cdecl (bare `ret` on 0x0081B929), no arguments,
// answer in eax: nought for done and -5 for every refusal.
int Snd_System_ReInit() {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) != 1) {
        return -5;
    }

    if (Global<HookFn*>(NFS_AT(bss_009C21D8)) != nullptr) {
        Global<HookFn*>(NFS_AT(bss_009C21D8))();
    }
    if (Global<HookFn*>(NFS_AT(bss_009C21F0)) != nullptr) {
        Global<HookFn*>(NFS_AT(bss_009C21F0))();
    }

    // Twelve bytes because that is what 0x00821867 zeroes; nothing here reads
    // them back, only the answer.
    unsigned char taken[0xc];
    if (::nfs::Named<CountFn>(&::nfs::audio::Count_821867)(taken) > 0u) {
        return -5;
    }

    // The table pointer is re-read on every turn -- `mov edx,ds:0x9c22fc` sits
    // inside the loop at 0x0081B88C, not above it.
    const int slots = Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount));
    for (int slot = 0; slot < slots; ++slot) {
        if (Global<int*>(NFS_AT(bss_009C22FC))[slot] != 0) {
            return -5;
        }
    }

    ::nfs::Named<::nfs::audio::DropRecords_81febcFn>(&::nfs::audio::DropRecords_81febc)();
    ::nfs::Named<StopFn>(&::nfs::audio::Stop_8205a2)(1);

    unsigned char page[kSettingsBlockSize];
    ::nfs::audio::SoundSettingsPage::Snapshot(page);
    ::nfs::audio::SoundSettingsPage::ApplyPending(page);
    ::nfs::Named<SetModeFn>(&::nfs::audio::SetMode_81ef6f)(page, Global<int>(NFS_AT(data_0090BCE4)));

    // The flag goes down before the adopt and comes back up straight after it
    // (0x0081B8D2 and 0x0081B8DE), with the push of the page already made.
    Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) = 0;
    ::nfs::audio::SoundSettingsPage::Adopt(page);
    Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) = 1;

    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::AudioRecordArena::Release(reinterpret_cast<unsigned>(::nfs::audio::AudioLibraryVoiceTable()));
    AudioLibraryLifecycle::BuildVoiceTables();
    (void)::nfs::audio::AudioLibraryMutex::Leave();

    MixerThreadService::ResetDevice(1);

    // A byte sum, and it is taken as one: `mov al,...; add al,...` wraps at
    // eight bits rather than widening.
    NFS_OBJ(bss_009C1FD8, .field_00) = static_cast<unsigned char>(
        Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.secondChannels)) +
        Global<uint8_t>(NFS_ADDR(AudioSettingsState().page.format.firstChannels)));

    ::nfs::Named<SpeakerLayoutFn>(&::nfs::audio::SetUpSpeakerLayout_81fed2)();
    ::nfs::CodeAt<RebuildFn>(0x0081fb87u)();
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081b841, nfs::audio::Snd_System_ReInit);
NFS_DIAGNOSTIC_CODE(0x0081b841, nfs::audio::Snd_System_ReInit);
