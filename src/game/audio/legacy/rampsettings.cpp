#include "game/audio/voices/audio_voice_lane_storage.h"
#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// 0x00822990, cdecl with one incoming word at [ebp+0x08] and a bare `ret`.
// The answer is an int: 0x10 when the pass ran, 0 when the driver refused.
// One caller, 0x00823104.
//
// The database keeps 432 bytes under this address; the body is 422 and ends
// at the `ret` on 0x00822B35. What follows are two five-byte relays -- `jmp
// 0x81E9E7` at 0x00822B36 and `jmp 0x81EAE9` at 0x00822B3B -- each an entry of
// its own. The boundary is noted in data/symbols.txt.
//
// MSVC reuses the dead parameter slot at [ebp+0x08] as the third loop's
// counter (0x00822AA9 zeroes it), which is why the record is kept in esi.
//
// The driver at +0x40 is asked first. Its first word IS the function -- `call
// DWORD PTR [eax]`, one dereference -- so the table is flat and the object
// goes on the stack as the first of five cdecl words. An answer of zero or
// less means no pass: both the per-channel floats and the per-slot floats are
// brought up to their wanted values silently and the body answers zero. The
// channel copy goes through the register stack in the original (`fld`/`fstp`
// at 0x008229C3), so it is written as a float assignment; the slot copy is a
// plain `mov` of the word (0x008229E5) into a field the code around reads as
// a float, so it goes through ::nfs::StoreWord.
//
// A pass proper does the same walk twice over, once per channel and once per
// slot, and each turn is the same three-way decision:
//
//   * the current value and the wanted value differ -- 0x00822A39 and
//     0x00822AC9 are mask 0x44 with `jnp`, which takes the jump exactly on
//     "equal", so the ramp is what happens on "not equal" and a
//     not-a-number counts as different, as `!=` does in C++ -- and then
//     0x0082279F ramps from the current value to the wanted one and the
//     current value is brought up afterwards. The two base pointers are
//     re-read out of the record after the call (0x00822A5E), which is the
//     original's order and is kept;
//   * they are equal but the wanted value is not zero: the hook in the slot
//     at 0x009C2524 is called instead, with 0x10 as its first word;
//   * they are equal and the wanted value is zero: nothing.
//
// The four words each of those two calls take are built with the value stored
// over a placeholder push -- `push ecx` then `fstp DWORD PTR [esp]` -- so the
// value goes in as a float by value, and the last two words are the block at
// 0x009C23F4 and one entry of a table.
//
// The per-channel table entry comes from the pointer at 0x009C22F4; the
// per-slot one from 0x009C23F4 + 0x1C + index*4, and that is address
// arithmetic on the global itself, not a read through it -- `mov ebx,0x9C23F4`
// at 0x00822AB6 is an immediate. The base goes through nfs::Opaque so the
// offsets are not folded into literals the image never mentions.
//
// The channel walk skips a channel whose word in the table at 0x009C2324 is
// zero.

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

float Constant(unsigned address) { return Global<const float>(address); }

// The driver's flat table: the object is the first stack word.
using OpenFn = int(void* self, int kind, void* first, void* second, int zero);

// 0x0082279F, ours since math/geom25.cpp: cdecl, four words.
using RampFn = void(float first, float last, const void* weights,
                    void* totals);

// The hook in the slot at 0x009C2524: cdecl, four words.
using HoldFn = void(int kind, float value, const void* weights, void* totals);

}  // namespace

int RampChannelSettings_822990(void* record) {
    void* const driver = At<void*>(record, 0x40);
    const int allowed = reinterpret_cast<OpenFn*>(At<void*>(driver, 0))(
        driver, 0x10, Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[0])), Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])),
        0);

    if (allowed <= 0) {
        for (int channel = 0; channel < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++channel) {
            At<float*>(record, 0x34)[channel] =
                At<float*>(record, 0x38)[channel];
        }
        for (int slot = 0; slot < NFS_OBJ(bss_009C2319); ++slot) {
            const unsigned step = static_cast<unsigned>(slot) * 4u;
            ::nfs::StoreWord(record, 0x4 + step,
                             At<unsigned>(record, 0x1c + step));
        }
        return 0;
    }

    At<unsigned>(record, 0x3c) =
        At<unsigned>(Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), 0x3c);

    for (int channel = 0; channel < Global<int>(NFS_ADDR(AudioVoiceLaneState().channelCount)); ++channel) {
        const unsigned step = static_cast<unsigned>(channel) * 4u;

        if (At<int>(Global<unsigned char*>(NFS_AT(bss_009C2324)), step) == 0) {
            continue;
        }

        float& current = At<float>(At<unsigned char*>(record, 0x34), step);
        float& wanted = At<float>(At<unsigned char*>(record, 0x38), step);
        void* const totals =
            At<void*>(Global<unsigned char*>(NFS_AT(bss_009C22F4)), step);

        if (current != wanted) {
            ::nfs::CodeAt<RampFn>(0x0082279fu)(
                current, wanted, Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), totals);
            At<float>(At<unsigned char*>(record, 0x34), step) =
                At<float>(At<unsigned char*>(record, 0x38), step);
        } else if (wanted != Constant(NFS_AT(sharedFloatZero))) {
            Global<HoldFn*>(NFS_AT(bss_009C2524))(0x10, wanted,
                                         Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), totals);
        }
    }

    unsigned char* const buffers = ::nfs::OpaqueAt<unsigned char>(NFS_ADDR(MixerWorkingSetState().voiceBuffers));

    for (int slot = 0; slot < NFS_OBJ(bss_009C2319); ++slot) {
        const unsigned step = static_cast<unsigned>(slot) * 4u;

        float& current = At<float>(record, 0x4 + step);
        float& wanted = At<float>(record, 0x1c + step);
        void* const totals = At<void*>(buffers, step);

        if (current != wanted) {
            ::nfs::CodeAt<RampFn>(0x0082279fu)(
                current, wanted, Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), totals);
            ::nfs::StoreWord(record, 0x4 + step,
                             At<unsigned>(record, 0x1c + step));
        } else if (wanted != Constant(NFS_AT(sharedFloatZero))) {
            Global<HoldFn*>(NFS_AT(bss_009C2524))(0x10, wanted,
                                         Global<void*>(NFS_ADDR(MixerWorkingSetState().scratch.aligned[1])), totals);
        }
    }

    return 0x10;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00822990, nfs::audio::RampChannelSettings_822990);
NFS_DIAGNOSTIC_CODE(0x00822990, nfs::audio::RampChannelSettings_822990);
