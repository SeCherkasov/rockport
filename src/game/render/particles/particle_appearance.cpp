#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/particles/emitter.h"
#include "game/render/particles/particle.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// Emitter_GetInitialParticleColorAndSize, zEcstasy.obj.

namespace nfs::render {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where), sizeof value);
    return value;
}

}  // namespace

// 0x004FE7A0. stdcall, three stack arguments, `ret 0xC`, no answer.
//
// Both arguments name a curve; 0x0045ECA0 samples one into four floats. The
// first sample gives two of them a use: its first float is kept as a float at
// +0xC of the target, and its second is truncated and folded into the sixteen
// bit counter at +0x6A -- added when that counter is even, subtracted when it
// is odd. The original loads the counter with `mov bx,...` and stores it back
// the same way, so the arithmetic above sixteen bits never reaches memory and
// is not reproduced here.
//
// The second sample is a colour: four floats taken as fractions, scaled by the
// constant at 0x00899DD8, clamped to it from above and to zero from below, and
// truncated into four bytes packed with the fourth on top. Both clamps put the
// unordered answer on the side that leaves the value alone, which is what the
// plain `<` and `>` do here.
// The original ends `ret 0xc`: it takes its own three arguments off the
// stack, so this is stdcall, not cdecl. Spelled cdecl it left twelve bytes on
// every caller's stack, and 0x00509B30 is the only caller -- the frame would
// have drifted and the crash arrived somewhere else entirely.
void Emitter::InitializeParticleAppearance(void* first, void* second, ParticlePrefix* target) {
    unsigned char* const object = reinterpret_cast<unsigned char*>(target);

    float sample[4];
    ::nfs::CodeAt<void*(void*, void*, int)>(0x0045eca0u)(sample, first, 0);

    const unsigned short counter = Read<unsigned short>(object, 0x6a);
    Write<float>(object, 0xc, sample[0]);
    const int step = static_cast<int>(sample[1]);
    const unsigned short moved =
        (counter & 1u) != 0
            ? static_cast<unsigned short>(counter - static_cast<unsigned>(step))
            : static_cast<unsigned short>(counter + static_cast<unsigned>(step));
    Write<unsigned short>(object, 0x6a, moved);

    float colour[4];
    ::nfs::CodeAt<void*(void*, void*, int)>(0x0045eca0u)(colour, second, 0);

    const float full = ReadAt<float>(NFS_AT(sharedUnsignedByteMaximum));
    const float zero = ReadAt<float>(NFS_AT(sharedFloatZero));

    float channel[4];
    channel[0] = colour[0] * full;
    channel[1] = colour[1] * full;
    channel[2] = colour[2] * full;
    channel[3] = colour[3] * full;

    for (int index = 0; index < 4; ++index) {
        if (channel[index] < zero) {
            channel[index] = zero;
        }
    }
    for (int index = 0; index < 4; ++index) {
        if (channel[index] > full) {
            channel[index] = full;
        }
    }

    int packed = static_cast<int>(channel[3]);
    packed <<= 8;
    packed |= static_cast<int>(channel[0]);
    packed <<= 8;
    packed |= static_cast<int>(channel[1]);
    packed <<= 8;
    packed |= static_cast<int>(channel[2]);
    Write<int>(object, 8, packed);
}

void NFS_STDCALL Emitter_GetInitialParticleColorAndSize(unsigned first, unsigned second, void* target) {
    Emitter::InitializeParticleAppearance(reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(second), static_cast<ParticlePrefix*>(target));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fe7a0, nfs::render::Emitter_GetInitialParticleColorAndSize);
NFS_DIAGNOSTIC_CODE(0x004fe7a0, nfs::render::Emitter_GetInitialParticleColorAndSize);
