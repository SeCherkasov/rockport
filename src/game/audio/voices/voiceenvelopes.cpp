#include "core/hook.h"
#include "core/original.h"
#include "game/audio/mixer/nfsmixmap.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// 0x004F17F0, 224 bytes, thiscall, bare `ret` and no stack words -- `this` in
// ecx (`mov ebx,ecx` at 0x004F17F2); the leading `push ecx` is the one local,
// the loop index. One caller, 0x004F4270.
//
// It walks the array of eight-byte pairs at +0x140, as many of them as the
// signed count at +0x18C says, and gives each one turn. A count of zero or
// less does nothing at all (`jle` at 0x004F180A).
//
// Each pair is {node, voice}. The voice keeps its own clock in the float at
// +0x00, a level at +0x18 and a chain of modifiers at +0x14; the node points
// at a record whose byte +0x03 carries the kind in its low nibble and whose
// byte +0x07 is how long that chain is.
//
// A clock that is exactly zero and a first word of zero behind +0x10 mean the
// voice has not started: the turn then only arms it -- +0x18 zero, +0x1C
// 0x7FFF, +0x08 zero, +0x0C -10000 -- and moves on. The comparison is
// `test ah,0x44` with `jp` at 0x004F1823, and on that mask only "equal" keeps
// the parity even, so everything else, a clock that is not a number included,
// takes the other path. Plain `==` says the same in C++.
//
// Otherwise the clock gains +0x4C of the object and the kind chooses one of
// three steppers. The table at 0x004F18D0 reads 0x004F1861, 0x004F186B,
// 0x004F1875, 0x004F187D out of the image, so kinds zero, one and two call
// 0x004EA230, 0x004EA0D0 and 0x004E9E70, kind three does nothing, and anything
// above three is caught by the `ja` before the table.
//
// The chain then folds into the level: each entry of +0x14 is a pointer to a
// pointer to a word, and the level is multiplied by that word and shifted down
// fifteen, once per link. A null chain leaves the level untouched -- the store
// at 0x004F18AB is skipped along with the loop -- and a chain length of zero
// stores the level back unchanged.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x004EA230, ours since audio/setneedle.cpp; 0x004E9E70, ours since
// audio/envelope.cpp; 0x004EA0D0 is still the game's. All three are thiscall
// with `ret 0x4`.
using StepFn = void NFS_THISCALL(void* self, void* pair);

}  // namespace

void NFS_THISCALL StepVoiceEnvelopes_4f17f0(void* self) {
    auto* const obj = static_cast<::nfs::audio::NFSMixMap*>(self);
    const int count = obj->field_18c;
    if (count <= 0) {
        return;
    }

    unsigned char* pair = obj->field_140;
    for (int index = 0; index < obj->field_18c; ++index, pair += 8) {
        void* voice = At<void*>(pair, 0x4);

        if (At<float>(voice, 0) == Constant(NFS_AT(sharedFloatZero)) &&
            At<int>(At<void*>(voice, 0x10), 0) == 0) {
            At<int>(voice, 0x18) = 0;
            At<int>(voice, 0x1c) = 0x7fff;
            At<int>(voice, 0x8) = 0;
            At<int>(voice, 0xc) = -10000;
            continue;
        }

        At<float>(voice, 0) = obj->field_4c + At<float>(voice, 0);

        void* const record = At<void*>(At<void*>(pair, 0x0), 0);
        switch (At<unsigned char>(record, 0x3) & 0xfu) {
            case 0:
                ::nfs::CodeAt<StepFn>(0x004ea230u)(self, pair);
                break;
            case 1:
                ::nfs::CodeAt<StepFn>(0x004ea0d0u)(self, pair);
                break;
            case 2:
                ::nfs::CodeAt<StepFn>(0x004e9e70u)(self, pair);
                break;
            default:
                break;
        }

        voice = At<void*>(pair, 0x4);
        int** chain = At<int**>(voice, 0x14);
        if (chain == nullptr) {
            continue;
        }

        int level = At<int>(voice, 0x18);
        unsigned links = At<unsigned char>(At<void*>(At<void*>(pair, 0x0), 0),
                                           0x7);
        while (links != 0u) {
            level = **chain * level >> 15;
            ++chain;
            --links;
        }
        At<int>(voice, 0x18) = level;
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004f17f0, nfs::audio::StepVoiceEnvelopes_4f17f0);
NFS_DIAGNOSTIC_CODE(0x004f17f0, nfs::audio::StepVoiceEnvelopes_4f17f0);
