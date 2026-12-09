#include "game/audio/device/audio_library_lifecycle.h"
#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "game/audio/device/audio_callback_registry_storage.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/voices/voice_description_table.h"
#include "game/audio/memory/audio_record_arena.h"
#include "game/audio/mixer/resampler_stage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void Insert_824500(void** head, void* node);
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio
namespace nfs::sweep16 {
void BroadcastLevel_82235b(int index);
void ResetMixSlot_822dbd(int slot);
}  // namespace nfs::sweep16



// Seven bodies out of the SND layer -- the one that answers to the byte at
// 0x009C2188, which is up once the device has been opened and stays down
// otherwise. Four of the seven test it before they do anything, and the answer
// they give when it is down is the same negative number every time.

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

// 0x0081C131, ours since audio/tableword.cpp: a handle in, the record or
// nothing out.
using RecordOfFn = void*(int handle);


// 0x0082235B, ours since audio/movevoicetoidle.cpp.
using BroadcastFn = void(int index);

// 0x0081F264, ours since audio/devicetables.cpp.

// 0x0081E9E7, the SND allocator; ours since audio/streamrecord.cpp uses it.

// 0x00822050, ours since audio/zerofill.cpp: a block and a length in bytes.
using ZeroFillFn = void(void*, int);

// 0x00824500, ours since audio/readbigendian.cpp.
using InsertFn = void(void** head, void* node);

// 0x00822DBD, ours since audio/sincosofratio.cpp.
using ResetSlotFn = void(int slot);

using LockFn = int ();

}  // namespace

// 0x0081D0A3. cdecl, two stack arguments, bare `ret`.
//
// One handle's level, clamped to 0x4000 and kept twice: as a half-word in the
// record's own field at +0xF8, and through 0x0081E4BE against the sub-handle
// at +0x04. The clamp is on the way in, so the field and the call both get the
// clamped number.
//
// -10 when the device is down, -8 when the handle names nothing, zero
// otherwise; the return of 0x0081E4BE is not passed on.
int SetGroupLevel_81d0a3(int handle, int value) {
    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) {
        return -10;
    }

    void* const record = ::nfs::CodeAt<RecordOfFn>(0x0081c131u)(handle);
    if (record == nullptr) {
        return -8;
    }

    int level = value;
    if (level > 0x4000) {
        level = 0x4000;
    }

    At<unsigned short>(record, 0xf8) = static_cast<unsigned short>(level);
    VoiceDescriptionTable::SetGroupBalance(At<int>(record, 0x4), level);
    return 0;
}

// 0x0081D7A4. cdecl, one stack argument, bare `ret`.
//
// One index broadcast, and then stored. The record is the 0x90-byte entry of
// the table at 0x009C21F4 -- the index is multiplied by nine and shifted four,
// which is the same thing -- and bit 2 of its byte at +0x24 says whether the
// store goes to every slot the device has or to slot zero alone.
//
// The slot count at 0x0090BD18 is re-read on every turn, which is the
// original's order.
void VoiceDescriptionTable::PublishSlots(int index) {
    ::nfs::Named<BroadcastFn>(&::nfs::sweep16::BroadcastLevel_82235b)(index);

    unsigned char* const record =
        Global<unsigned char*>(NFS_ADDR(::nfs::audio::AudioLibraryVoiceTable())) +
        static_cast<unsigned>(index) * 0x90u;

    if ((At<unsigned char>(record, 0x24) & 4u) == 0) {
        VoiceDescriptionTable::PushScaledSlot(index, 0);
        return;
    }

    int slot = 0;
    if (Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)) <= 0) {
        return;
    }
    do {
        VoiceDescriptionTable::PushScaledSlot(index, slot);
        ++slot;
    } while (slot < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)));
}



// 0x00823505. cdecl, two stack arguments, bare `ret`.
//
// The voice of one 0x5C-byte entry of the table at 0x009C2520, opened if it is
// not open yet and then given a level. The level is clamped to 0x40000 before
// anything else happens, and the clamp is written back into the argument slot,
// so the opening and the level both see the clamped number.
//
// Opening is sixty bytes out of the SND allocator, a word cleared, 0xA0 in the
// half-word at +0x18 and zero in the byte at +0x1A, and then the two calls
// that make it known. The flag the first of them gets is one only when the
// byte at 0x009C231E has reached 0x32.
void OpenChannel_823505(int index, int value) {
    unsigned char* const entry = Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) +
                                 static_cast<unsigned>(index) * 0x5cu;

    int level = value;
    if (level > 0x40000) {
        level = 0x40000;
    }

    if (At<void*>(entry, 0x50) == nullptr) {
        void* const voice = ::nfs::audio::AudioRecordArena::Allocate(0x3cu);
        At<void*>(entry, 0x50) = voice;

        const int flag = NFS_OBJ(bss_009C231E, .field_00) >= 0x32u ? 1 : 0;

        At<unsigned>(voice, 0x4) = 0u;
        At<unsigned short>(At<void*>(entry, 0x50), 0x18) = 0xa0u;
        At<unsigned char>(At<void*>(entry, 0x50), 0x1a) = 0u;

        ResamplerStage::Initialize(static_cast<ResamplerState*>(At<void*>(entry, 0x50)),
                                   Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.deviceFeatureFlags)), static_cast<unsigned>(flag));
        ::nfs::Named<InsertFn>(&::nfs::audio::Insert_824500)(
            &At<void*>(entry, 0x40), At<void*>(entry, 0x50));
    }

    ResamplerStage::SetRate(static_cast<ResamplerState*>(At<void*>(entry, 0x50)),
                            static_cast<unsigned>(level));
}

// 0x00823739. cdecl, one stack argument, bare `ret`; it always answers zero.
//
// A counted list of half-word slot numbers: the count is the byte at +0x00 and
// the numbers start at +0x04. Each is sign-extended and handed to the slot
// reset. The count is re-read on every turn -- a reset can change it.
//
// The fifty-one bytes at 0x00823763 are a function of their own, the same walk
// with two calls per number instead of one, and the analyser glues them onto
// the tail of this one. The size in the database is 92 where the body is 41.
int ResetSlots_823739(const void* list) {
    if (*static_cast<const unsigned char*>(list) == 0) {
        return 0;
    }

    const short* number =
        reinterpret_cast<const short*>(static_cast<const unsigned char*>(list) +
                                       4);
    int taken = 0;
    do {
        ::nfs::Named<ResetSlotFn>(&::nfs::sweep16::ResetMixSlot_822dbd)(static_cast<int>(*number));
        ++taken;
        ++number;
    } while (taken < static_cast<int>(*static_cast<const unsigned char*>(list)));

    return 0;
}

// 0x00862E47. cdecl, one stack argument, and a tail `jmp` into the mixer lock
// rather than a `ret` of its own.
//
// One pointer taken out of the array at 0x009C2194, whose length is the signed
// byte at 0x009C218A. The search stops at the first match; the length is
// dropped by one and everything past the hole moves down a slot. Nothing is
// written when there is no match, and nothing at all happens while the device
// is down -- and in that case the lock is not taken either.
//
// The length is re-read on every turn of the shift, after the decrement, which
// is the original's order: it is what stops the shift one slot early.
//
// The two six-byte float-to-int helpers at 0x00862E9E and 0x00862EAB are
// functions of their own and the analyser glues them onto the tail of this
// one. The size in the database is 113 where the body is 87.
void Forget_862e47(void* key) {
    if (Global<uint8_t>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.ready)) == 0) {
        return;
    }

    ::nfs::audio::AudioLibraryMutex::Enter();

    int index = 0;
    const int held = Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.voiceServiceHookCount));
    if (held > 0) {
        for (;;) {
            if (*reinterpret_cast<void**>(NFS_ADDR(::nfs::audio::AudioCallbackState().voiceServiceHooks) +
                                          static_cast<unsigned>(index) * 4u) ==
                key) {
                Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.voiceServiceHookCount)) =
                    static_cast<signed char>(Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.voiceServiceHookCount)) -
                                             1);
                while (index < Global<signed char>(NFS_ADDR(::nfs::audio::AudioCallbackState().library.voiceServiceHookCount))) {
                    *reinterpret_cast<void**>(
                        NFS_ADDR(::nfs::audio::AudioCallbackState().voiceServiceHooks) + static_cast<unsigned>(index) * 4u) =
                        *reinterpret_cast<void**>(
                            (NFS_ADDR(::nfs::audio::AudioCallbackState().voiceServiceHooks) + sizeof(NfsCodePtr)) + static_cast<unsigned>(index) * 4u);
                    ++index;
                }
                break;
            }
            ++index;
            if (index >= held) {
                break;
            }
        }
    }

    ::nfs::audio::AudioLibraryMutex::Leave();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081d0a3, nfs::audio::SetGroupLevel_81d0a3);
NFS_DIAGNOSTIC_CODE(0x0081d0a3, nfs::audio::SetGroupLevel_81d0a3);
NFS_BIND_CODE(0x0081d7a4, nfs::audio::VoiceDescriptionTable::PublishSlots);
NFS_DIAGNOSTIC_CODE(0x0081d7a4, nfs::audio::VoiceDescriptionTable::PublishSlots);
NFS_BIND_CODE(0x00823505, nfs::audio::OpenChannel_823505);
NFS_DIAGNOSTIC_CODE(0x00823505, nfs::audio::OpenChannel_823505);
NFS_BIND_CODE(0x00823739, nfs::audio::ResetSlots_823739);
NFS_DIAGNOSTIC_CODE(0x00823739, nfs::audio::ResetSlots_823739);
NFS_BIND_CODE(0x00862e47, nfs::audio::Forget_862e47);
NFS_DIAGNOSTIC_CODE(0x00862e47, nfs::audio::Forget_862e47);
