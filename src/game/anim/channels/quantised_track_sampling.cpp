#include "game/anim/channels/delta_accumulators.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/channels/track_blend_call.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"

// PlaceTrack, zEAXSound.obj.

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

// 0x004A88E0. thiscall with three stack arguments and `ret 0xC`; slot six of
// the table at 0x00896048.
//
// The third argument is another track to place instead, and when it is there
// nothing here happens: 0x004A15C0 is handed all three arguments and its answer
// is the answer.
//
// Otherwise the first argument is a place in the track, in frames. It is
// truncated to a whole frame and held to the ends of the track -- the number of
// frames sits at +0x8 of the description at +0xC -- and 0x0048FF00 is told
// which frame is wanted now and which was wanted last, that last one being kept
// at +0x10.
//
// A place that is not a whole frame, and that has a frame after it, is blended:
// 0x00490370 gets both frames and the fraction between them. A place that sits
// exactly on a frame, or on the last one, is copied instead -- every value of
// the frame at +0x14 goes to the slot the word list at +0xA of the description
// names for it. The original unrolls that copy four at a time and finishes the
// remainder singly, which comes to the same walk.
//
// The flag at +0x20 means the track was moved without playing: the last frame
// is forgotten before anything else, so the two frames handed to 0x0048FF00 are
// never taken for neighbours.
unsigned NFS_THISCALL QuantisedTrackChannel::SampleWords(void* self, float at, void* into,
                                   void* other) {
    auto* const track = static_cast<QuantisedTrackChannel*>(self);

    if (other != nullptr) {
        return QuantisedTrackChannel::EvaluateSelectedWords(self, at, into, static_cast<const unsigned*>(other));
    }

    if (track->resetPending != 0) {
        track->cachedFrame = -1;
        track->resetPending = 0;
    }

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

    description = static_cast<const unsigned char*>(track->descriptor);
    keys = Read<const unsigned short*>(description, 4);
    const unsigned short named = Read<unsigned short>(keys, 0);
    const unsigned short* const slots =
        reinterpret_cast<const unsigned short*>(description + 0x0a);

    volatile float frameSlot = static_cast<float>(frame);
    if (at != static_cast<long double>(frame)) {
        if (frame + 1 < static_cast<int>(Read<unsigned short>(description, 8))) {
            const unsigned reply = BlendQuantisedTrack(
                const_cast<unsigned short*>(keys), 0, named, frame, frame + 1, track->values,
                into, 1, slots, at - frameSlot, named);
            return (reply & 0xffffff00u) | 1u;
        }
    }

    const int held = named;
    for (int step = 0; step < held; ++step) {
        const unsigned char* const values = static_cast<const unsigned char*>(track->values);
        Write<unsigned>(into, slots[step] * 4, Read<unsigned>(values, step * 4));
    }

    return (static_cast<unsigned>(held) & 0xffffff00u) | 1u;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a88e0, nfs::anim::QuantisedTrackChannel::SampleWords);
NFS_DIAGNOSTIC_CODE(0x004a88e0, nfs::anim::QuantisedTrackChannel::SampleWords);
