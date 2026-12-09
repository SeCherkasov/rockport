#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/sound_profile_tables.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/device/sound_playback_device.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/memory/audio_record_arena.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {


}  // namespace nfs::audio



// Small entry points of the sound library (0x0081xxxx..0x0082xxxx): calls
// bracketed by the library lock (0x0081BCCB enter, 0x0081BCD9 leave, both
// cdecl without words, answering what the lock hooks at 0x0090BCE8 and
// 0x0090BCEC answer), queries over the device tables and the setters of
// small node records.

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

}  // namespace

using LockEnterFn = int();
using LockLeaveFn = int();

// 0x0081EF3E, 27 bytes. The record `index` of the 0x88-byte table whose
// base pointer sits at 0x009C2014 gets its handler at +0x6C called with the
// address of its +0x18 (cdecl, one word: `pop ecx`). Answers 0. Called from
// 0x0081F39D. cdecl, one word, `ret`.
using Handler81ef3eFn = void(void* part);

int Notify_81ef3e(int index) {
    unsigned char* const record =
        Global<unsigned char*>(NFS_AT(bss_009C2014)) + index * 0x88;
    At<Handler81ef3eFn*>(record, 0x6c)(record + 0x18);
    return 0;
}

// 0x0081FEBC, 22 bytes. Under the library lock, removes the record keyed by
// the word at 0x009C2284 (0x0081EAE9, cdecl, one word; its answer is
// dropped); the leave is a tail jump, so its answer is the answer. Called
// from Snd::System::ReInit (0x0081B841) and 0x0081E6EB. cdecl, no words.

int DropRecords_81febc() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::AudioRecordArena::Release(NFS_OBJ(bss_009C2284));
    return ::nfs::audio::AudioLibraryMutex::Leave();
}

// 0x008205A2, 35 bytes. Passes its word to 0x00820416 (cdecl, one word:
// 0x00820063 and then 0x008201AE with the word and 1), then under the
// library lock removes the record keyed by the word at 0x009C2014
// (0x0081EAE9). The answers are dropped; answers 0. cdecl, one word, `ret`.

int Stop_8205a2(int mode) {
    SoundPlaybackDevice::Shutdown(static_cast<unsigned>(mode));
    ::nfs::audio::AudioLibraryMutex::Enter();
    ::nfs::audio::AudioRecordArena::Release(NFS_OBJ(bss_009C2014));
    ::nfs::audio::AudioLibraryMutex::Leave();
    return 0;
}

// 0x008225E1, 22 bytes. The play cursor of 0x0082042B (cdecl, no words,
// answers an int) read under the library lock. cdecl, no words, `ret`.

int LockedCursor_8225e1() {
    ::nfs::audio::AudioLibraryMutex::Enter();
    const int cursor = SoundPlaybackDevice::PlayCursorMilliseconds();
    ::nfs::audio::AudioLibraryMutex::Leave();
    return cursor;
}

// 0x00823795, 36 bytes. The position of `value` among the six signed bytes
// of row (byte at 0x009C1FD8) of the table at 0x0090C6CA, 6 when it is not
// there; the first byte is compared before the bound is. Called from
// 0x0081F294. cdecl, one word, `ret`.
int FindChannel_823795(int value) {
    const unsigned mode = NFS_OBJ(bss_009C1FD8, .field_00);
    // The only publishers sum the settings pair (at most 5 + 1).
    const signed char* const row = SoundProfileState().channelRoutes[mode];
    int index = 0;
    do {
        if (value == row[index]) {
            break;
        }
        ++index;
    } while (index < 6);
    return index;
}

// 0x008259CC, 15 bytes. The same for another node kind: +0x04 cleared, the
// handler word at +0x00 set to 0x00825957. eax keeps the node. Called from
// 0x00822EF7. cdecl, one word, `ret`.
void* InitNode_8259cc(void* node) {
    At<unsigned>(node, 0x04) = 0;
    ::nfs::StoreWord<unsigned>(node, 0x00, CodeAddress(0x00825957u));
    return node;
}

// 0x00829210, 23 bytes. The command record for `key` (0x0082CAA0, cdecl,
// one word) handed to 0x0082E980 (cdecl, one word, answers an int), whose
// answer is the answer; both words go with `add esp,0x8`. Called from
// 0x004B62A0. cdecl, one word, `ret`.
using Classify829210Fn = int(void* command);

int Classify_829210(unsigned key) {
    void* const command = ::nfs::audio::AudioGroupRegistry::FindCommand(key);
    return ::nfs::CodeAt<Classify829210Fn>(0x0082e980u)(command);
}

// 0x0082F9D0, 26 bytes. Takes the registry (0x00829410, cdecl, answers
// nonzero when taken): not taken answers -18 (0xFFFFFFEE); taken, it is
// dropped again (0x00829450) and the answer is -8 (0xFFFFFFF8). cdecl, no
// words, `ret`.

int Refuse_82f9d0() {
    if (::nfs::audio::AudioGroupRegistry::Acquire() == 0) {
        return -18;
    }
    ::nfs::audio::AudioGroupRegistry::Release();
    return -8;
}

// 0x00862E25, 34 bytes. While the flag byte at 0x009C2188 is set, `value`
// is appended to the word table at 0x009C2194 at the signed byte count
// 0x009C218A, which then grows by one. eax is not an answer (the skip path
// leaves it untouched). Called from 0x0082A220 and 0x0082B5F0. cdecl, one
// word, `ret`.
void Record_862e25(unsigned value) {
    if (Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.ready)) == 0) {
        return;
    }
    const int count = Global<signed char>(NFS_ADDR(AudioCallbackState().library.voiceServiceHookCount));
    ::nfs::OpaqueAt<unsigned>(NFS_ADDR(AudioCallbackState().voiceServiceHooks))[count] = value;
    ++Global<uint8_t>(NFS_ADDR(AudioCallbackState().library.voiceServiceHookCount));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081ef3e, nfs::audio::Notify_81ef3e);
NFS_DIAGNOSTIC_CODE(0x0081ef3e, nfs::audio::Notify_81ef3e);
NFS_BIND_CODE(0x0081febc, nfs::audio::DropRecords_81febc);
NFS_DIAGNOSTIC_CODE(0x0081febc, nfs::audio::DropRecords_81febc);
NFS_BIND_CODE(0x008205a2, nfs::audio::Stop_8205a2);
NFS_DIAGNOSTIC_CODE(0x008205a2, nfs::audio::Stop_8205a2);
NFS_BIND_CODE(0x008225e1, nfs::audio::LockedCursor_8225e1);
NFS_DIAGNOSTIC_CODE(0x008225e1, nfs::audio::LockedCursor_8225e1);
NFS_BIND_CODE(0x00823795, nfs::audio::FindChannel_823795);
NFS_DIAGNOSTIC_CODE(0x00823795, nfs::audio::FindChannel_823795);
NFS_BIND_CODE(0x008259cc, nfs::audio::InitNode_8259cc);
NFS_DIAGNOSTIC_CODE(0x008259cc, nfs::audio::InitNode_8259cc);
NFS_BIND_CODE(0x00829210, nfs::audio::Classify_829210);
NFS_DIAGNOSTIC_CODE(0x00829210, nfs::audio::Classify_829210);
NFS_BIND_CODE(0x0082f9d0, nfs::audio::Refuse_82f9d0);
NFS_DIAGNOSTIC_CODE(0x0082f9d0, nfs::audio::Refuse_82f9d0);
NFS_BIND_CODE(0x00862e25, nfs::audio::Record_862e25);
NFS_DIAGNOSTIC_CODE(0x00862e25, nfs::audio::Record_862e25);
