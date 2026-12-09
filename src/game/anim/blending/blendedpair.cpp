#if defined(__x86_64__)
#include "game/anim/blending/blend_orchestration.h"
#include "game/anim/blending/span_cursor.h"
#include "game/math/calculation.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/native_transcendentals.h"
#include <bit>
namespace nfs::anim {
unsigned char NoBlendedCurveSample(void*, float, float*) { return 0; }
namespace {
struct Phases {
    int spans;
    float first;
    float second;
};
Phases FoldPhases(BlendClipState& self, unsigned time) {
    return math::WithPrecision([&]<class Real>() {
        volatile float local = Real(std::bit_cast<float>(time)) + self.localTimeOffset;
        const BlendClipEntry* entry = self.entries + self.index;
        volatile float first = Real(self.firstScale) * self.rate * local + self.firstOffset;
        unsigned short count;
        __builtin_memcpy(&count, entry[0].scalarRecord + 4, 2);
        volatile float firstHigh = int(count) - 1;
        Phases output;
        output.spans = WrapCountBetween(first, 0, firstHigh);
        output.first = WrapBetween(first, 0, firstHigh);
        __builtin_memcpy(&count, entry[1].scalarRecord + 4, 2);
        volatile float secondHigh = int(count) - 1;
        volatile float second = Real(self.secondScale) * self.rate * local + self.secondOffset;
        output.second = WrapBetween(second, 0, secondHigh);
        return output;
    });
}
} // namespace
bool SampleBlendedPair(BlendClipState& self, unsigned time, void* pose) {
    self.time = time;
    if (!self.first)
        self.seek(self.seekOwner, self, 0);
    const Phases phases = FoldPhases(self, time);
    SkeletonPose::GetStillPoseView(*self.skeleton, pose, nullptr);
    auto* track = self.first;
    if (!track->pose(track->owner, std::bit_cast<unsigned>(phases.first), pose, nullptr))
        return false;
    if (self.weight != 0) {
        void* scratch = self.scratch;
        SkeletonPose::GetStillPoseView(*self.skeleton, scratch, nullptr);
        auto* other = self.second;
        if (!other->pose(other->owner, std::bit_cast<unsigned>(phases.second), scratch, nullptr))
            return false;
        BlendTrackQuaternionAndTail(self.skeleton->count, self.weight, pose, scratch, pose, nullptr);
    }
    StepBlendedSpans(self, phases.spans);
    auto* root = reinterpret_cast<float*>(static_cast<unsigned char*>(pose) + 16);
    float product[4];
    math::MultiplyQuaternions(root, self.rootTurn, product);
    __builtin_memcpy(root, product, 16);
    return true;
}
bool BlendScalarSamples(BlendClipState& self, unsigned phase, void* pose) {
    float a[2];
    auto* first = self.firstScalar;
    if (!first->scalar(first->owner, phase, a))
        return false;
    auto* out = static_cast<float*>(pose);
    if (self.weight == 0) {
        out[0] = a[0];
        out[1] = a[1];
    } else {
        float b[2];
        auto* second = self.secondScalar;
        // The original499AC00 forwards the first phase to both scalar sources.
        if (!second->scalar(second->owner, phase, b))
            return false;
        math::WithPrecision([&]<class Real>() {
            using Accumulator = math::Calculation;
            auto round = [](Accumulator value) { return math::RoundCalculation<Real>(value); };
            const float rest = round(Accumulator(1) - self.weight);
            out[0] = round(round(Accumulator(b[0]) * self.weight) + round(Accumulator(a[0]) * rest));
            out[1] = round(round(Accumulator(b[1]) * self.weight) + round(Accumulator(a[1]) * rest));
            const float lengthSquared =
                round(round(Accumulator(out[0]) * out[0]) + round(Accumulator(out[1]) * out[1]));
            const Accumulator length = round(SquareRoot(lengthSquared));
            if (length == 0)
                return;
            const float firstSquared =
                round(round(Accumulator(a[0]) * a[0]) + round(Accumulator(a[1]) * a[1]));
            const float secondSquared =
                round(round(Accumulator(b[0]) * b[0]) + round(Accumulator(b[1]) * b[1]));
            const Accumulator la = round(SquareRoot(firstSquared));
            const Accumulator lb = round(SquareRoot(secondSquared));
            const float scale = round(round(round(la * rest) + round(lb * self.weight)) / length);
            out[0] = round(Accumulator(scale) * out[0]);
            out[1] = round(Accumulator(scale) * out[1]);
        });
    }
    return true;
}
bool SampleBlendedSamples(BlendClipState& self, unsigned time, void* pose) {
    self.time = time;
    if (!self.optionalScalarTable)
        return false;
    if (!self.firstScalar)
        self.seek(self.seekOwner, self, 0);
    const Phases phases = FoldPhases(self, time);
    if (!BlendScalarSamples(self, std::bit_cast<unsigned>(phases.first), pose))
        return false;
    auto* out = static_cast<float*>(pose);
    StepBlendedSpans(self, phases.spans);
    float vector[4] = {out[0], 0, out[1], 1}, answer[4];
    math::TurnPointByQuaternion(self.rootTurn, vector, answer);
    out[0] = answer[0];
    out[1] = answer[2];
    return true;
}
} // namespace nfs::anim

#else
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/blending/blended_clip_sampler.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
void NFS_THISCALL StepBlendedSpans_4a99c0(void* self, int spans);
}  // namespace nfs::anim
namespace nfs::audio {
void NFS_THISCALL Seek_49a540(void* self, float position);
}  // namespace nfs::audio
namespace nfs::math {
void MultiplyQuaternions(const float* left, const float* right, float* result);
}  // namespace nfs::math
namespace nfs::sweep39 {
float NFS_STDCALL WrapBetween_49a7f0(float value, float low, float high);
int NFS_STDCALL WrapCountBetween_49a870(float value, float low, float high);
}  // namespace nfs::sweep39



namespace nfs::anim {
// The blend curve base leaves the sample output untouched.
__attribute__((naked, noipa)) unsigned char NFS_THISCALL NoBlendedCurveSample(
    BlendedClipSampler*, float, float*) {
    asm volatile("xorb %%al, %%al\n\tret $8" ::: "eax", "cc");
}
}  // namespace nfs::anim

// SampleBlendedPair, SampleBlendedSamples, zEAXSound.obj.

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

float AsFloat4aa190(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

using SeekFn = void NFS_THISCALL(void* self, float position);
using WrapCountFn = int NFS_STDCALL(float value, float low, float high);
using WrapFn = float NFS_STDCALL(float value, float low, float high);
using StepFn = void NFS_THISCALL(void* self, int spans);
// Slot +0x18 of a track: sample it at a phase into a pose.
using SampleFn = bool NFS_THISCALL(void* track, float phase, void* pose,
                                   const void* mask);
// 0x00499C20, cdecl: the blend amount goes on as the word it is.
using BlendFn = void(int count, unsigned amount, void* first, void* second,
                     void* result, const void* mask);
using MultiplyQuaternionsFn = void(const float* left, const float* right,
                                   float* result);

struct Phases {
    int spans;
    float first;
    float second;
};

Phases FoldPhases(void* self, unsigned time) {
    auto* const sampler = static_cast<::nfs::anim::BlendedClipSampler*>(self);
    volatile float local = AsFloat4aa190(time) + sampler->field_50;
    void** const entry =
        sampler->field_10 + sampler->field_30;

    volatile float firstPhase =
        static_cast<long double>(sampler->field_40) *
            sampler->field_48 * local +
        sampler->field_38;
    const int firstLast =
        static_cast<int>(At<unsigned short>(entry[0], 0x4)) - 1;
    volatile float firstHigh = static_cast<float>(firstLast);
    const float phase = firstPhase;
    const float high = firstHigh;

    Phases result;
    result.spans = ::nfs::Named<WrapCountFn>(&::nfs::sweep39::WrapCountBetween_49a870)(phase, 0.0f, high);
    result.first = ::nfs::Named<WrapFn>(&::nfs::sweep39::WrapBetween_49a7f0)(phase, 0.0f, high);

    const int secondLast =
        static_cast<int>(At<unsigned short>(entry[1], 0x4)) - 1;
    volatile float secondHigh = static_cast<float>(secondLast);
    volatile float secondPhase =
        static_cast<long double>(sampler->field_44) *
            sampler->field_48 * local +
        sampler->field_3c;
    result.second = ::nfs::Named<WrapFn>(&::nfs::sweep39::WrapBetween_49a7f0)(secondPhase, 0.0f,
                                                        secondHigh);
    return result;
}

}  // namespace

// 0x004AA190, 373 bytes, thiscall, `ret 0xC` (the third word is not read).
// The still pose is laid into the output, the track +0x18 samples the first
// phase into it; when the blend weight +0x28 is not exactly nought
// (`test ah,0x44; jnp` jumps on equality only), the second track +0x1C
// samples the second phase into the scratch pose behind 0x00911800 and the
// two are blended by 0x00499C20 over the bone count +0x08 of the skeleton
// +0x34. Either sample failing answers false. Then the span step, and the
// root quaternion at +0x10 of the pose is turned by +0x58 (0x0048DDF0 into a
// local, copied back word by word).
bool NFS_THISCALL SampleBlendedPair_4aa190(void* self, unsigned time,
                                           void* pose, unsigned unused) {
    auto* const sampler = static_cast<::nfs::anim::BlendedClipSampler*>(self);
    static_cast<void>(unused);
    sampler->field_4c = time;
    if (sampler->field_18 == nullptr) {
        ::nfs::Named<SeekFn>(&::nfs::audio::Seek_49a540)(self, 0.0f);
    }

    const Phases phases = FoldPhases(self, time);

    ::nfs::anim::SkeletonPose::GetStillPose(sampler->field_34, pose,
                                            nullptr);
    void* const track = sampler->field_18;
    void** const table = *static_cast<void***>(track);
    if (!reinterpret_cast<SampleFn*>(table[6])(track, phases.first, pose,
                                               nullptr)) {
        return false;
    }

    if (!(At<float>(self, 0x28) == NFS_OBJ(sharedFloatZero))) {
        void* const scratch = anim::AnimationScratchBuffers()[0].memory;
        ::nfs::anim::SkeletonPose::GetStillPose(sampler->field_34,
                                                scratch, nullptr);
        void* const other = sampler->field_1c;
        void** const otherTable = *static_cast<void***>(other);
        if (!reinterpret_cast<SampleFn*>(otherTable[6])(
                other, phases.second, scratch, nullptr)) {
            return false;
        }
        ::nfs::CodeAt<BlendFn>(0x00499c20u)(
            At<int>(sampler->field_34, 0x8), At<unsigned>(self, 0x28),
            pose, scratch, pose, nullptr);
    }

    ::nfs::Named<StepFn>(&::nfs::anim::StepBlendedSpans_4a99c0)(self, phases.spans);

    float* const root =
        reinterpret_cast<float*>(static_cast<unsigned char*>(pose) + 0x10);
    unsigned turned[4];
    ::nfs::Named<MultiplyQuaternionsFn>(&::nfs::math::MultiplyQuaternions)(
        root,
        reinterpret_cast<const float*>(static_cast<unsigned char*>(self) +
                                       0x58),
        reinterpret_cast<float*>(turned));
    unsigned* const words = reinterpret_cast<unsigned*>(root);
    words[0] = turned[0];
    words[1] = turned[1];
    words[2] = turned[2];
    words[3] = turned[3];
    return true;
}

}  // namespace nfs::anim

namespace nfs::anim {
namespace {// 0x0049AC00, thiscall, `ret 0xC`.
using BlendSamplesFn = bool NFS_THISCALL(void* self, float first,
                                         float second, void* pose);
// 0x0049ABB0, thiscall, `ret 0x4`.
using TurnFn = void NFS_THISCALL(void* self, void* pose);

}  // namespace

// 0x004AA310, 263 bytes, thiscall, `ret 0x8`. Answers false at once when
// +0x14 is empty; otherwise both folded phases go to 0x0049AC00 with the
// pose, and only when that succeeds the span step and the planar turn
// 0x0049ABB0 follow.
bool NFS_THISCALL SampleBlendedSamples_4aa310(void* self, unsigned time,
                                              void* pose) {
    auto* const sampler = static_cast<::nfs::anim::BlendedClipSampler*>(self);
    sampler->field_4c = time;
    if (sampler->field_14 == nullptr) {
        return false;
    }
    if (sampler->field_20 == nullptr) {
        ::nfs::Named<SeekFn>(&::nfs::audio::Seek_49a540)(self, 0.0f);
    }

    const Phases phases = FoldPhases(self, time);

    if (!::nfs::CodeAt<BlendSamplesFn>(0x0049ac00u)(self, phases.first,
                                                     phases.second, pose)) {
        return false;
    }
    ::nfs::Named<StepFn>(&::nfs::anim::StepBlendedSpans_4a99c0)(self, phases.spans);
    ::nfs::CodeAt<TurnFn>(0x0049abb0u)(self, pose);
    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004aa190, nfs::anim::SampleBlendedPair_4aa190);
NFS_DIAGNOSTIC_CODE(0x004aa190, nfs::anim::SampleBlendedPair_4aa190);
NFS_BIND_CODE(0x004aa310, nfs::anim::SampleBlendedSamples_4aa310);
NFS_DIAGNOSTIC_CODE(0x004aa310, nfs::anim::SampleBlendedSamples_4aa310);

NFS_BIND_CODE(0x0049a8d0, nfs::anim::NoBlendedCurveSample);
NFS_DIAGNOSTIC_CODE(0x0049a8d0, nfs::anim::NoBlendedCurveSample);

#endif
