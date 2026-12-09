#include "game/anim/channels/delta_accumulators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/channels/quantised_track_channel.h"
#include "game/anim/channels/track_blend_call.h"
#include "game/anim/channels/quantised_channel_accumulator.h"
#include "game/anim/channels/weighted_morph_accumulator.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// EvaluateDeltaChannels, EvaluateDeltaWords, zEAXSound.obj.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


using AllocateFn = void* NFS_THISCALL(void* self, unsigned bytes);
}  // namespace

// The two evaluators differ in two places only. The grouped one
// (0x004A1830, kind 4) walks a quarter of the channels when it builds the
// list and copies four words per listed record; the plain one (0x004A15C0,
// kind 1) walks every channel and copies one word, from word `record` of
// +0x14 to word `indices[record]` of the output.
template <bool Grouped>
unsigned QuantisedTrackChannel::EvaluateSelected(void* self, float time, void* output,
                   const unsigned* wanted) {
    constexpr int kKind = Grouped ? 4 : 1;
    auto* const track = static_cast<QuantisedTrackChannel*>(self);

    if (wanted != track->selectionIdentity) {
        track->cachedFrame = -1;
        track->selectionIdentity = wanted;
    }

    void* data = track->descriptor;
    const int count = At<unsigned short>(data, 0x8);
    void* const descriptor = At<void*>(data, 0x4);
    const unsigned short* const indices =
        reinterpret_cast<const unsigned short*>(
            static_cast<unsigned char*>(data) + 0xa);
    const unsigned short channels =
        *static_cast<const unsigned short*>(descriptor);

    if (track->selectedIndices == nullptr && channels != 0) {
        const unsigned n = channels;
        void* const allocator = ::nfs::anim::CurrentAnimationChannelManager();
        void** const table = *static_cast<void***>(allocator);
        track->selectedIndices = static_cast<unsigned short*>(
            reinterpret_cast<AllocateFn*>(table[5])(allocator, n * 2u));
        const unsigned turns = Grouped ? ((n - 1u) >> 2) + 1u : n;
        for (unsigned i = 0; i < turns; ++i) {
            const unsigned group =
                static_cast<unsigned char>(indices[i] / 12u);
            if ((wanted[group >> 5] & (1u << (group & 0x1fu))) != 0u) {
                unsigned short* const list = track->selectedIndices;
                list[track->selectedCount] = static_cast<unsigned short>(i);
                ++track->selectedCount;
            }
        }
    }

    const int frame = ::nfs::math::IntegerConversion::ToInt32(time);
    data = track->descriptor;
    const int frames = At<unsigned short>(data, 0x8);
    int clamped = frame;
    if (frame >= frames) {
        clamped = frames - 1;
    } else if (frame < 0) {
        clamped = 0;
    }

    ::nfs::anim::MorphTargetAccumulator::Accumulate(
        descriptor, kKind, track->cachedFrame, clamped, track->values,
        track->values, track->selectedCount, track->selectedIndices);
    track->cachedFrame = clamped;

    volatile float frameSlot = static_cast<float>(frame);
    if (!(time == static_cast<long double>(frame)) && frame + 1 < count) {
        const float blend = time - frameSlot;
        const unsigned reply = BlendSelectedTrack(
            descriptor, frame, frame + 1, track->values, output, kKind,
            indices, blend, track->selectedCount,
            static_cast<const unsigned short*>(track->selectedIndices), static_cast<unsigned>(frame + 1));
        return (reply & 0xffffff00u) | 1u;
    }

    int i = 0;
    for (; i < track->selectedCount; ++i) {
        const unsigned short record = track->selectedIndices[i];
        unsigned* const target =
            static_cast<unsigned*>(output) + indices[record];
        if (Grouped) {
            const unsigned* const source = reinterpret_cast<const unsigned*>(
                static_cast<unsigned char*>(track->values) + record * 16u);
            target[0] = source[0];
            target[1] = source[1];
            target[2] = source[2];
            target[3] = source[3];
        } else {
            *target = static_cast<const unsigned*>(track->values)[record];
        }
    }
    return (static_cast<unsigned>(i) & 0xffffff00u) | 1u;
}

// 0x004A15C0, 377 bytes, caller 0x004A88E0: kind 1, one word per channel.
unsigned NFS_THISCALL QuantisedTrackChannel::EvaluateSelectedWords(void* self, float time,
                                            void* output,
                                            const unsigned* wanted) {
    return EvaluateSelected<false>(self, time, output, wanted);
}

}  // namespace nfs::anim

namespace nfs::anim {
// 0x004A1830, 392 bytes: kind 4, sixteen-byte records.
unsigned NFS_THISCALL QuantisedTrackChannel::EvaluateSelectedFourWords(void* self, float time,
                                               void* output,
                                               const unsigned* wanted) {
    return EvaluateSelected<true>(self, time, output, wanted);
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a15c0, nfs::anim::QuantisedTrackChannel::EvaluateSelectedWords);
NFS_DIAGNOSTIC_CODE(0x004a15c0, nfs::anim::QuantisedTrackChannel::EvaluateSelectedWords);
NFS_BIND_CODE(0x004a1830, nfs::anim::QuantisedTrackChannel::EvaluateSelectedFourWords);
NFS_DIAGNOSTIC_CODE(0x004a1830, nfs::anim::QuantisedTrackChannel::EvaluateSelectedFourWords);
