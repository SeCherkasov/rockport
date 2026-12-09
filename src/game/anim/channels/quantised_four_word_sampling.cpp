#include "game/anim/channels/delta_accumulators.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/channels/track_blend_call.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"

// PlaceTrackQuads, zEAXSound.obj.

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

// 0x004A8A50. thiscall with three stack arguments and `ret 0xC`; slot six of
// the table at 0x00896098 -- the same slot number QuantisedTrackChannel::SampleWords occupies in
// 0x00896048, and the same function for the neighbouring class.
//
// Everything down to the last branch is PlaceTrack: the third argument is
// another track to place instead and its answer is the answer; the flag at
// +0x20 means the track was moved without playing and forgets the last frame;
// the place is truncated, held to the ends, and 0x0048FF00 is told which frame
// is wanted now and which was wanted last.
//
// What differs is the width of a value. PlaceTrack hands 0x00490370 a `1` in
// the eighth slot and copies one word per named slot; this hands it a `4`
// (`push 0x4` at 0x004A8B12) and copies four. The copy loop shows the same
// thing from the other side: the counter steps by four words while the slot
// list steps by one entry, so each entry names the first of a group of four.
//
// Both own paths replace AL only; the high bytes retain the blend reply or
// copy counter. The selected-track path forwards the full reply.
//
// The description, the key list, the count and the slot list are read once,
// before the truncation, and held in the frame across the call to 0x0048FF00
// (0x004A8A85 through 0x004A8A9B). PlaceTrack re-reads them afterwards instead.
// Neither can see a difference -- 0x0048FF00 does not touch +0xC -- but the
// order is written the way this body has it.
unsigned NFS_THISCALL QuantisedTrackChannel::SampleFourWords(void* self, float at, void* into,
                                         void* other) {
    auto* const track = static_cast<QuantisedTrackChannel*>(self);

    if (other != nullptr) {
        return QuantisedTrackChannel::EvaluateSelectedFourWords(self, at, into, static_cast<const unsigned*>(other));
    }

    if (track->resetPending != 0) {
        track->cachedFrame = -1;
        track->resetPending = 0;
    }

    const unsigned char* const description =
        static_cast<const unsigned char*>(track->descriptor);
    const int frames = Read<unsigned short>(description, 8);
    const unsigned short* const keys =
        Read<const unsigned short*>(description, 4);
    const unsigned short named = Read<unsigned short>(keys, 0);
    const unsigned short* const slots =
        reinterpret_cast<const unsigned short*>(description + 0x0a);

    const int frame = math::IntegerConversion::ToInt32FromFloat(at);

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

    volatile float frameSlot = static_cast<float>(frame);
    if (at != static_cast<long double>(frame)) {
        if (frame + 1 < frames) {
            const unsigned reply = BlendQuantisedTrack(
                const_cast<unsigned short*>(keys), 0, named, frame, frame + 1, track->values,
                into, 4, slots, at - frameSlot, static_cast<unsigned>(frame + 1));
            return (reply & 0xffffff00u) | 1u;
        }
    }

    // Four values per named slot, and the slot names the first of them. The
    // original re-reads +0x14 and the destination on every turn.
    const int held = named;
    for (int word = 0; word < held; word += 4) {
        const unsigned char* const values =
            static_cast<const unsigned char*>(track->values);
        unsigned char* const group =
            static_cast<unsigned char*>(into) + slots[word / 4] * 4;
        Write<unsigned>(group, 0x0, Read<unsigned>(values, word * 4 + 0x0));
        Write<unsigned>(group, 0x4, Read<unsigned>(values, word * 4 + 0x4));
        Write<unsigned>(group, 0x8, Read<unsigned>(values, word * 4 + 0x8));
        Write<unsigned>(group, 0xc, Read<unsigned>(values, word * 4 + 0xc));
    }

    return ((static_cast<unsigned>(held + 3) & ~3u) & 0xffffff00u) | 1u;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a8a50, nfs::anim::QuantisedTrackChannel::SampleFourWords);
NFS_DIAGNOSTIC_CODE(0x004a8a50, nfs::anim::QuantisedTrackChannel::SampleFourWords);
