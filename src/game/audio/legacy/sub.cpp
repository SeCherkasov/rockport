#include "game/video/playback/movie_playback_state.h"
#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/device/sound_callback_registry.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "game/audio/streams/sound_stream_channel.h"
#include "game/audio/streams/stream_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int PATH_volume(int mask, int value);;
using PATH_volumeFn = int(int mask, int value);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
int SetWord_100_81d135(int handle, int value);
void NFS_THISCALL SFXObj_PFEATrax_SendPathEvent(void* self);
void NFS_THISCALL ShowChyron_4f4fc0(void* self);
}  // namespace nfs::audio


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
// 0x004F6EA0 -- slot 10 of vtable_00899B80, the same class whose slot 16 is
// src/game/audio/legacy/selecttarget.cpp.
//
// thiscall, no stack arguments, bare `ret` (0x004F6F85): the object comes in
// ecx and nothing is pushed. The last path leaves through a tail jump to
// 0x0081BCD9, which is written here as a call: the target is cdecl and takes
// nothing, so the two forms differ only in who does the `ret`.
//
// The name is not proved by anything -- no string, no hash, no vtable name --
// so it stays `sub_004f6ea0`.
//
// Two halves, and which one runs is decided by the byte at +0x118.
//
// The first half is the gate. Nothing at all happens while 0x008F86FC is
// empty. The sticky byte at +0x119 clears both itself and +0x118. Then the
// flag word at +0x114 decides: bit 11 skips straight to the gate's tail, bit 2
// must be set and bit 10 must be clear or the body does nothing, and after
// that the record the index at +0x13C picks out -- 0x74 bytes a record, based
// at the object itself -- either says 1 at its +0x34, in which case 0x004F0660
// runs and the tail follows, or the body goes looking for a reason not to call
// 0x004F4FC0: something at +0x148, bit 6 of the flags, the byte at +0x118, one
// of the two keys 0x01C53FC7 and 0x01C3FA91 at +0x128, or 0x004DF9D0's word
// about whatever 0x0091CB10 points at.
//
// The tail of the gate asks the thing at +0x80 of the world (0x00911FA8) for
// its first entry and, if there is one, resets what stands four bytes into it.
//
// The second half runs only when +0x118 is clear, and only for a record whose
// +0x60 is 5 or 2. It publishes one number into +0x15C: a fifteen-bit fraction
// out of the triple at +0x10, taken times a hundred and shifted back down
// fifteen -- that is, a percentage. Which of the three words, and whether the
// fraction is the high half of the word or the low, is picked by +0x150 and
// +0x148 together; a null triple gives nothing, which the original writes as
// `xor eax,eax` followed by the same multiply and shift.
//
// The percentage goes to 0x0082D560 together with the record's +0x4C, and then
// the fraction in the fourth word of the triple goes to 0x0081D135 with
// whatever 0x004B6590 answers for this record index. 0x0081BAB9, 0x0081BCCB
// and 0x0081BCD9 are the scope markers around all of it and are kept as they
// stand.

// 0x004F0660 -- thiscall, no stack arguments, bare `ret`.
using StepFn = void NFS_THISCALL(void* self);
// 0x004DF9D0 -- thiscall, no stack arguments, bare `ret`; answers in al.
using AskFn = unsigned char NFS_THISCALL(void* self);
// 0x0082D560 -- cdecl, two arguments (`add esp,0x8`), bare `ret`.
using ReportFn = int (int channel, int percent);
// 0x004B6590 -- thiscall, one stack argument, `ret 0x4`.
// 0x0081D135 -- cdecl, two arguments (`add esp,0x8`), bare `ret`; it reads
// both [esp+4] and [esp+8].
using PostFn = int(int handle, int value);
// 0x0081BAB9, 0x0081BCCB, 0x0081BCD9 -- cdecl, no arguments.
// 0x0081BCCB and 0x0081BCD9 answer in eax; the named seat drops it.
using Mark81bccbFn = int();

constexpr auto kGate = [] { return NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask); };
constexpr auto kWorld = NFS_DATA_LOCATION(bss_00911FA8);
constexpr auto kOther = [] { return NFS_ADDR(::nfs::video::MoviePlayback().player); };

}  // namespace

void NFS_THISCALL Sub_4f6ea0(void* self) {
    auto* const sfxobj_pfeatrax = static_cast<::nfs::audio::SFXObj_PFEATrax*>(self);
    if (Global<int>(NFS_LOCATION_ADDRESS(kGate)) == 0) {
        return;
    }

    if (sfxobj_pfeatrax->field_119 != 0) {
        sfxobj_pfeatrax->field_119 = 0;
        At<unsigned char>(self, 0x118) = 0;
    }

    const unsigned flags = sfxobj_pfeatrax->field_114;
    bool tail = false;

    if ((flags & 0x800u) == 0) {
        if ((flags & 0x4u) == 0) {
            return;
        }
        if ((flags & 0x400u) != 0) {
            return;
        }

        void* const record =
            static_cast<unsigned char*>(self) + At<int>(self, 0x13c) * 0x74;
        if (At<int>(record, 0x34) == 1) {
            ::nfs::Named<StepFn>(&::nfs::audio::SFXObj_PFEATrax_SendPathEvent)(self);
            ::nfs::audio::SoundCallbackRegistry::Dispatch();
            tail = true;
        } else if (At<int>(self, 0x148) == 0 && (flags & 0x40u) == 0) {
            if (At<unsigned char>(self, 0x118) != 0) {
                tail = true;
            } else {
                const unsigned key = At<unsigned>(self, 0x128);
                if (key != 0x01c53fc7u && key != 0x01c3fa91u) {
                    void* const other = Global<::nfs::video::MoviePlayer*>(NFS_LOCATION_ADDRESS(kOther));
                    if (other == nullptr ||
                        ::nfs::CodeAt<AskFn>(0x004df9d0u)(other) == 0) {
                        ::nfs::Named<StepFn>(&::nfs::audio::ShowChyron_4f4fc0)(self);
                    }
                }
            }
        }
    }

    if (!tail && At<unsigned char>(self, 0x118) != 0) {
        tail = true;
    }

    if (tail) {
        void* const holder = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kWorld)), 0x80);
        void* const entry = static_cast<SoundStreamManager*>(holder)->Channel(1);
        if (entry != nullptr) {
            reinterpret_cast<::nfs::audio::SoundStreamBuffer*>(static_cast<unsigned char*>(entry) + 4)->SetVolume(0, 0);
        }
        return;
    }

    // 0x004F6F86.
    if ((sfxobj_pfeatrax->field_114 & 0x800u) != 0) {
        return;
    }

    void* const record =
        static_cast<unsigned char*>(self) + At<int>(self, 0x13c) * 0x74;
    const int kind = At<int>(record, 0x60);
    if (kind != 5 && kind != 2) {
        return;
    }

    void* const triple = At<void*>(self, 0x10);
    int percent = 0;
    if (At<int>(self, 0x150) == 1) {
        const unsigned which = At<unsigned>(self, 0x148);
        if (which <= 3 && triple != nullptr) {
            const unsigned word = (which == 1) ? 0x4u : (which == 2) ? 0x8u : 0x0u;
            percent = (((At<int>(triple, word) >> 16) & 0x7fff) * 0x64) >> 15;
        }
    } else if (At<int>(self, 0x150) == 0) {
        const int which = At<int>(self, 0x148);
        if ((which == 0 || which == 3) && triple != nullptr) {
            percent = ((At<int>(triple, 0x0) & 0x7fff) * 0x64) >> 15;
        } else if (which == 2 && triple != nullptr) {
            percent = ((At<int>(triple, 0x8) & 0x7fff) * 0x64) >> 15;
        }
    }

    sfxobj_pfeatrax->field_15c = percent;
    ::nfs::Named<::nfs::audio::PATH_volumeFn>(&::nfs::audio::PATH_volume)(At<int>(record, 0x4c), percent);
    ::nfs::audio::AudioLibraryMutex::Enter();

    void* const again = At<void*>(self, 0x10);
    int fraction = 0;
    if (again != nullptr) {
        fraction = (At<int>(again, 0x10) >> 16) & 0x7fff;
    }
    const int handle = static_cast<PathfinderSoundController*>(sfxobj_pfeatrax->field_110)->GetHandle(
        static_cast<unsigned>(At<int>(self, 0x13c)));
    ::nfs::Named<PostFn>(&::nfs::audio::SetWord_100_81d135)(handle, fraction);
    ::nfs::audio::AudioLibraryMutex::Leave();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f6ea0, nfs::audio::Sub_4f6ea0);
NFS_DIAGNOSTIC_CODE(0x004f6ea0, nfs::audio::Sub_4f6ea0);
