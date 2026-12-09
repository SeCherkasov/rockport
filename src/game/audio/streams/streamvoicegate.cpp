#include "game/audio/device/audio_library_mutex.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/effects/playback_gain.h"
#include "game/audio/registry/audio_group_registry.h"
#include "game/audio/commands/sound_track_commands.h"
#include "game/audio/controllers/pathfinder_sound_controller.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/music/sfxobj_pfeatrax.h"
#include "game/audio/music/music_request_storage.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
unsigned NFS_THISCALL ModeGate_4e7470(void* self);;
using ModeGate_4e7470Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x004E7BC0 and 0x004F0660: the two ends of one gate.
//
// Both are members of the same class -- the offsets say so and nothing else
// does. 0x004E7BC0 reads the mode word at `+0x114` with `test ah,0x8`, which
// is bit 11; 0x004F0660 reads the same word with `test cl,0x4` and `test
// ch,0x8`, which are bits 2 and 11. Both index a table of 0x74-byte records
// that begins at `+0x4C` with the index in `+0x13C`, both carry the state in
// `+0x148`, both keep the pair `+0x128` (requested) and `+0x12C` (published),
// and both hold the kind in `+0x150`. They are written into one file for that
// reason and no other: the address range puts them 0x8AA0 apart.
//
// What the pair does: 0x004E7BC0 takes a command record and decides whether
// the voice starts, is left alone, or has its priority recomputed;
// 0x004F0660 is the step that actually hands the requested sample to the
// device and, when the device refuses it, puts the request back.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// `mov eax,[esi]; call [eax+0x34]` is two dereferences of the object, which
// is a real vtable, so the object goes in ecx. See the rule in docs/RULES.md
// about the single-dereference case, which is a flat table and does not.
template <class Fn>
inline Fn* VirtualSlot(void* self, unsigned offset) {
    void* table = *static_cast<void**>(self);
    return *reinterpret_cast<Fn**>(static_cast<char*>(table) + offset);
}

// 0x004F06B6 and 0x004F06E5: `add esp,0x8` after two pushes, so cdecl.
using DeviceStopFn = int (void* stream, int flag);

// 0x004B6590 opens `mov eax,[esp+0x4]` and ends `ret 0x4`: thiscall, one
// stack argument.

// 0x0081D135 reads both `[esp+0x4]` and `[esp+0x8]` (0x0081D142 and
// 0x0081D154) and ends on a bare `ret`: cdecl, two arguments. The pair of
// pushes around the thiscall in the original is MSVC deferring the cleanup --
// `push eax` at 0x004F0718 is this function's second argument, pushed before
// the thiscall that produces its first.
using PublishSlotFn = int(unsigned slot, unsigned value);

// 0x004E7470 ends on a bare `ret` and takes nothing but ecx.
using PriorityFn = unsigned NFS_THISCALL (void* self);

// 0x0082C730 and 0x00829310: one push each, `add esp,0x8` covering both.
using FlushFn = int (unsigned mask);

}  // namespace

// 0x004E7BC0, body 317 bytes, thiscall (`ret 0x4`), one stack argument.
//
// The command record is read once, at `+0x14`, and the three values it can
// hold are the three arms of the body: -1 asks for the voice to be taken
// down, 0 asks only that the priority be recomputed, anything else is a
// start. The guard at 0x004E7BE2 is the one piece that is not a plain arm --
// when the state is already 3 a request of -1 is dropped on the floor.
void NFS_THISCALL SFXObj_PFEATrax_MessageStartPathfinder(void* self, const void* command) {
    auto* const eaTrax = static_cast<::nfs::audio::SFXObj_PFEATrax*>(self);
    // 0x004E7BC3: kind -1 is not ours to drive; the object's own slot 0x34
    // takes it, and the command record is not forwarded (nothing is pushed).
    if (eaTrax->field_150 == -1) {
        VirtualSlot<void NFS_THISCALL(void*)>(self, 0x34)(self);
        return;
    }

    // 0x004E7BD5: the whole of the rest is under the module being up.
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().streamedAudioMask)) == 0) {
        return;
    }

    const int request = At<int>(const_cast<void*>(command), 0x14);

    // 0x004E7BE2: state 3 is the one that refuses a take-down.
    if (eaTrax->field_148 == 3 && request == -1) {
        return;
    }

    if (request == 0) {
        eaTrax->field_148 =
            ::nfs::Named<::nfs::audio::ModeGate_4e7470Fn>(&::nfs::audio::ModeGate_4e7470)(self);
        return;
    }

    if (request == -1) {
        // 0x004E7C26: `fcomp ds:0x890968` -- that cell is the constant zero --
        // then `test ah,0x41; jnp <out>`. Mask 0x41 takes C3 and C0 and the
        // branch goes by parity: "greater" and "unordered" both come out even,
        // so the fall-through is `!(level <= 0)` and the exit is `level <= 0`.
        // Written as `<=` in C++ that is exact, including the not-a-number
        // case: `<=` is false there and the original does not exit either.
        const long double level = PlaybackGain(
            static_cast<const EAXSound*>(NFS_OBJ(bss_00911FA8, .field_00)));
        if (level <= Global<const float>(NFS_AT(sharedFloatZero))) {
            return;
        }

        // 0x004E7C3D: `test ah,0x8` on the word loaded from `+0x114`, which
        // is bit 11 of the word, not of the byte.
        if ((eaTrax->field_114 & 0x800u) != 0u) {
            return;
        }

        void* world = NFS_OBJ(bss_00911FA8, .field_00);
        if (At<void*>(At<void*>(world, 0x24), 0x2c) == nullptr) {
            return;
        }

        // 0x004E7C60: `lea ecx,[eax+eax*2]` then `[ecx*8+0x8f2080]` -- a
        // stride of 24 bytes, indexed by the kind.
        const int kind = eaTrax->field_150;
        if (Global<unsigned>(MusicRequestAddress(static_cast<unsigned>(kind))) == 0u) {
            return;
        }

        if (eaTrax->field_148 != 0) {
            return;
        }
        if (eaTrax->field_118 != 0) {
            return;
        }

        SoundTrackCommands::ClearEvents(0x0f000000u);
        void* stream = At<void*>(self, 0x4cu + At<unsigned>(self, 0x13c) * 0x74u);
        AudioGroupRegistry::StopTracks(reinterpret_cast<unsigned>(stream));
        return;
    }

    // 0x004E7CAB: a start. The slot is seeded once, with the sign bit and
    // nothing else, so that the test above it stops firing.
    auto& requestWord = MusicRequests().slots[0].requestWord;
    if (requestWord == 0u) {
        requestWord = 0x80000000u;
    }
    SoundTrackCommands::ClearEvents(0x0f000000u);

    // 0x004E7CD2 reads the vtable before the call and 0x004E7CE7 makes the
    // call without reloading ecx: MSVC knew 0x004E7470 leaves ecx alone and
    // carried the object through it. Written as the virtual call on self that
    // it is; `make regs` is the check that this stays true.
    eaTrax->field_148 = ::nfs::Named<::nfs::audio::ModeGate_4e7470Fn>(&::nfs::audio::ModeGate_4e7470)(self);
    At<int>(self, 0x128) = request;
    At<int>(self, 0x12c) = request;
    VirtualSlot<void NFS_THISCALL(void*, int)>(self, 0x40)(self, request);
    eaTrax->field_118 = 1;
    eaTrax->field_119 = 0;
}

// 0x004F0660, body 264 bytes, thiscall, bare `ret` and nothing read off the
// frame -- no stack arguments at all.
//
// Four refusals stand in front of the work, and all four are part of the
// body: kind -2 is not driven from here, bit 2 of the mode word is the
// "may publish" permission, a request equal to what is already published is
// no request, and bit 11 is the same mute the neighbour above tests.
void NFS_THISCALL SFXObj_PFEATrax_SendPathEvent(void* self) {
    auto* const eaTrax = static_cast<::nfs::audio::SFXObj_PFEATrax*>(self);
    if (eaTrax->field_150 == -2) {
        return;
    }

    const unsigned mode = eaTrax->field_114;
    if ((mode & 0x4u) == 0u) {
        return;
    }

    const int requested = At<int>(self, 0x128);
    if (requested == At<int>(self, 0x12c)) {
        return;
    }
    if ((mode & 0x800u) != 0u) {
        return;
    }

    At<int>(self, 0x12c) = requested;
    eaTrax->field_11a = 0;

    void* stream = At<void*>(self, 0x4cu + At<unsigned>(self, 0x13c) * 0x74u);

    // 0x004F06BE: a non-zero answer is the device refusing. The request goes
    // back to nought -- not back to what it was -- and the byte at `+0x11A`
    // is raised to say so.
    if (AudioGroupRegistry::DispatchEvent(
            reinterpret_cast<unsigned>(stream), static_cast<unsigned>(requested)) != 0) {
        At<int>(self, 0x12c) = 0;
        eaTrax->field_11a = 1;
        return;
    }

    // 0x004F06E2: the literal is 0, pushed as the second argument.
    stream = At<void*>(self, 0x4cu + At<unsigned>(self, 0x13c) * 0x74u);
    ::nfs::CodeAt<DeviceStopFn>(0x0082d560u)(stream, 0);

    void* owner = eaTrax->field_110;
    if (owner != nullptr) {
        ::nfs::audio::AudioLibraryMutex::Enter();

        // 0x004F06FC: `sar eax,0x10` then `and eax,0x7fff` -- an arithmetic
        // shift of a signed word, masked back down to fifteen bits.
        unsigned tag = 0;
        void* record = At<void*>(self, 0x10);
        if (record != nullptr) {
            tag = static_cast<unsigned>(At<int>(record, 0x10) >> 16) & 0x7fffu;
        }

        const unsigned slot = static_cast<unsigned>(static_cast<PathfinderSoundController*>(owner)->GetHandle(
            At<unsigned>(self, 0x13c)));
        ::nfs::CodeAt<PublishSlotFn>(0x0081d135u)(slot, tag);

        ::nfs::audio::AudioLibraryMutex::Leave();
    }

    At<unsigned>(self, 0x34u + At<unsigned>(self, 0x13c) * 0x74u) = 0;

    // 0x004F0744: a bare magic number, compared as a whole word.
    if (At<int>(self, 0x128) == 0x01c53fc7) {
        eaTrax->field_14c = eaTrax->field_148;
        eaTrax->field_148 = 3;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e7bc0, nfs::audio::SFXObj_PFEATrax_MessageStartPathfinder);
NFS_DIAGNOSTIC_CODE(0x004e7bc0, nfs::audio::SFXObj_PFEATrax_MessageStartPathfinder);
NFS_BIND_CODE(0x004f0660, nfs::audio::SFXObj_PFEATrax_SendPathEvent);
NFS_DIAGNOSTIC_CODE(0x004f0660, nfs::audio::SFXObj_PFEATrax_SendPathEvent);
