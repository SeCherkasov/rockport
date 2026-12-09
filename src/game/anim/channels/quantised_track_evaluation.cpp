#include "game/anim/channels/delta_accumulators.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/channels/track_blend_call.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"

// PlaceTrackWords, zEAXSound.obj.

namespace nfs::anim {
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

}  // namespace

// 0x004A1490. thiscall with three stack arguments and `ret 0xC`; slot three of
// the table at 0x00896048 -- the same table QuantisedTrackChannel::SampleWords above is slot six
// of, so this is that class's other way of placing a track.
//
// It is PlaceTrack without the two things that make PlaceTrack conditional.
// There is no third track to place instead -- no branch reads a fourth value --
// and the "moved without playing" flag at +0x20 is neither read nor cleared, so
// the two frames handed to 0x0048FF00 here are always allowed to be neighbours.
// What is left is the same walk: truncate the place to a whole frame, hold it
// to the ends of the track, tell 0x0048FF00 which frame is wanted now and which
// was wanted last, then either blend the two frames or copy one of them.
//
// The first stack argument is never read. `ret 0xC` fixes the count at three,
// so it has to be declared or every call site is left four bytes short; what it
// carries is not visible from this body and is not guessed at here. The place
// is the SECOND argument (`fld DWORD PTR [esp+0x10]` at 0x004A1493, which is
// esp+8 of the frame) and the destination the THIRD (`mov edx,DWORD PTR
// [esp+0x24]` at 0x004A150F and 0x004A153A) -- one slot further along than in
// PlaceTrack, and that is the whole of the difference in the signature.
//
// The full physical return is retained. The blend path leaves 0x00490370 in EAX
// and the copy path leaves the loop counter; neither is written on purpose.
//
// 0x007C4B80 is `_ftol`, and it takes its argument on the x87 stack rather than
// on the C stack -- `fld` at 0x004A1493, `call` at 0x004A149D. The shared
// conversion owner preserves its rounding-mode and remainder correction.
//
// The comparison at 0x004A14F7 is `fucompp` under mask 0x44 with `jnp`: bits C3
// and C2, and on the jumping side there is only "equal" -- less, greater and
// unordered all come out even. So the jump to the copy is `at == frame`, the
// fall-through to the blend is `at != frame`, and a place that is not a number
// falls through, which is what `!=` does in C++ as well.
unsigned NFS_THISCALL QuantisedTrackChannel::EvaluateWords(void* self, void*, float at,
                                         void* into) {
    auto* const track = static_cast<QuantisedTrackChannel*>(self);

    const int frame = math::IntegerConversion::ToInt32FromFloat(at);

    const unsigned char* description = static_cast<const unsigned char*>(track->descriptor);
    const unsigned short* keys = Read<const unsigned short*>(description, 4);
    const int frames = Read<unsigned short>(description, 8);

    int placed;
    if (frame >= frames) {
        placed = frames - 1;
    } else if (frame < 0) {
        placed = 0;
    } else {
        placed = frame;
    }

    ::nfs::anim::QuantisedRangeAccumulator::Accumulate(
        keys, 0, Read<unsigned short>(keys, 0), track->cachedFrame, placed,
        track->values, track->values);

    track->cachedFrame = placed;

    // Read again, and from the object rather than from the copies above: the
    // original reloads +0xC at 0x004A14D8 and the key list at 0x004A14E2, after
    // the call and not before it.
    description = static_cast<const unsigned char*>(track->descriptor);
    keys = Read<const unsigned short*>(description, 4);
    const unsigned short named = Read<unsigned short>(keys, 0);
    const unsigned short* const slots =
        reinterpret_cast<const unsigned short*>(description + 0x0a);

    volatile float frameSlot = static_cast<float>(frame);
    if (at != static_cast<long double>(frame)) {
        if (frame + 1 < static_cast<int>(Read<unsigned short>(description, 8))) {
            return BlendQuantisedTrack(
                const_cast<unsigned short*>(keys), 0, named, frame, frame + 1, track->values,
                into, 1, slots, at - frameSlot, named);
        }
    }

    // One value per named slot. The original unrolls this four at a time and
    // finishes the remainder singly, and re-reads +0x14 for every one of them.
    const int held = named;
    for (int step = 0; step < held; ++step) {
        const unsigned char* const values =
            static_cast<const unsigned char*>(track->values);
        Write<unsigned>(into, slots[step] * 4, Read<unsigned>(values, step * 4));
    }
    return static_cast<unsigned>(held);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a1490, nfs::anim::QuantisedTrackChannel::EvaluateWords);
NFS_DIAGNOSTIC_CODE(0x004a1490, nfs::anim::QuantisedTrackChannel::EvaluateWords);
