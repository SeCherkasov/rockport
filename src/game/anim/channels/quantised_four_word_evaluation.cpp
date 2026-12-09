#include "game/anim/channels/delta_accumulators.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/channels/track_blend_call.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

// EvaluateDeltaAll, zEAXSound.obj.

// 0x004A1740, 233 bytes, vtable_00896098[3]: the delta-compressed evaluator
// that decodes every channel, with no bit set of wanted ones. thiscall, three
// stack words and `ret 0xC`; the first word is never read (the time is the
// second, the output block the third).
//
// Unlike its siblings at 0x004A15C0 and 0x004A1830 it sets no answer of its
// own: eax leaves as whatever was last in it -- the indexed decompressor's
// answer on the blending path, the loop counter on the copying one (nought
// with no channels, the channel count rounded up to four otherwise). Both
// are handed back as they are.
//
// The frame is the time truncated by _ftol and kept within [0, count - 1],
// the upper bound first. Both decompressors are thiscall on the descriptor
// word +0x04 of the data (0x0048FF00, `ret 0x18`; 0x00490370, `ret 0x24`),
// and the descriptor, its channel count and the index table at +0x0A are all
// read again after the first of them. Blending happens when the time is not
// exactly the frame (`test ah,0x44; jnp` jumps on equality only, so an
// unordered time blends) and the next frame is inside the count; the blend
// is the time less the frame rounded to float. Otherwise the decoded block
// at +0x14 is copied four words per group of four channels, to word
// `indices[group]` of the output.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}


}  // namespace

unsigned NFS_THISCALL QuantisedTrackChannel::EvaluateFourWords(void* self, unsigned unused,
                                              float time, void* output) {
    auto* const obj = static_cast<QuantisedTrackChannel*>(self);
    static_cast<void>(unused);

    const int frame = ::nfs::math::IntegerConversion::ToInt32(time);
    void* data = obj->descriptor;
    void* descriptor = At<void*>(data, 0x4);
    const int frames = At<unsigned short>(data, 0x8);
    int clamped = frame;
    if (frame >= frames) {
        clamped = frames - 1;
    } else if (frame < 0) {
        clamped = 0;
    }

    ::nfs::anim::QuantisedRangeAccumulator::Accumulate(
        descriptor, 0, *static_cast<const unsigned short*>(descriptor),
        obj->cachedFrame, clamped, obj->values,
        obj->values);

    data = obj->descriptor;
    obj->cachedFrame = clamped;
    descriptor = At<void*>(data, 0x4);
    const unsigned short channels =
        *static_cast<const unsigned short*>(descriptor);
    const unsigned short* const indices =
        reinterpret_cast<const unsigned short*>(
            static_cast<unsigned char*>(data) + 0xa);

    volatile float frameSlot = static_cast<float>(frame);
    if (!(time == static_cast<long double>(frame)) &&
        frame + 1 < static_cast<int>(At<unsigned short>(data, 0x8))) {
        const float blend = time - frameSlot;
        return BlendQuantisedTrack(
            descriptor, 0, channels, frame, frame + 1,
            obj->values, output, 4, indices, blend, channels);
    }

    const int count = channels;
    int channel = 0;
    const unsigned short* index = indices;
    for (; channel < count; channel += 4, ++index) {
        const unsigned* const source =
            static_cast<const unsigned*>(obj->values) + channel;
        unsigned* const target = static_cast<unsigned*>(output) + *index;
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        target[3] = source[3];
    }
    return static_cast<unsigned>(channel);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a1740, nfs::anim::QuantisedTrackChannel::EvaluateFourWords);
NFS_DIAGNOSTIC_CODE(0x004a1740, nfs::anim::QuantisedTrackChannel::EvaluateFourWords);
