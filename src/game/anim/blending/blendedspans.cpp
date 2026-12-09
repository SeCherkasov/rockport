#if defined(__x86_64__)
#include "game/anim/blending/blend_orchestration.h"
#include "game/math/calculation.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include "game/math/vectors/vector_planar_turn.h"
#include <bit>
namespace nfs::anim {
// 4A6A70 is a pose consumer, despite its historical audio TU ownership.
unsigned char BlendedHeading(BlendClipState& self, unsigned first, unsigned second, float* out) {
    auto* pose = static_cast<unsigned char*>(self.scratch);
    auto* channel = self.first;
    if (!channel->pose(channel->owner, first, pose, nullptr))
        return 0;
    float kept[4], rotation[4];
    __builtin_memcpy(kept, pose + 16, 16);
    if (self.weight == 0)
        __builtin_memcpy(rotation, pose + 16, 16);
    else {
        SkeletonPose::GetStillPoseView(*self.skeleton, pose, nullptr);
        auto* other = self.second;
        if (!other->pose(other->owner, second, pose, nullptr))
            return 0;
        math::BlendFourAndNormalize(self.weight, kept, reinterpret_cast<float*>(pose + 16), rotation);
    }
    float vector[4] = {0, 1, 0, 1}, turned[4];
    math::TurnPointByQuaternion(rotation, vector, turned);
    volatile math::Calculation x = turned[0];
    out[0] = x;
    __builtin_memcpy(out + 1, turned + 2, 4);
    return 1;
}
void StepBlendedSpans(BlendClipState& self, int spans) {
    if (!self.turnInitialized) {
        self.span = -1;
        self.rootTurn[0] = 0;
        self.rootTurn[1] = 0;
        self.rootTurn[2] = 0;
        self.rootTurn[3] = 1;
        self.turnInitialized = 1;
        return;
    }
    if (self.span == spans)
        return;
    float start[2], end[2];
    BlendedHeading(self, 0, 0, start);
    const auto* entries = self.entries + self.index;
    unsigned short firstCount, secondCount;
    __builtin_memcpy(&secondCount, entries[1].scalarRecord + 4, 2);
    __builtin_memcpy(&firstCount, entries[0].scalarRecord + 4, 2);
    volatile float first = int(firstCount) - 1, second = int(secondCount) - 1;
    BlendedHeading(self, std::bit_cast<unsigned>(float(first)), std::bit_cast<unsigned>(float(second)), end);
    float turn[4], product[4];
    math::PublishPlanarTurnOwned(start, end, turn);
    if (unsigned(self.span) - 1u == unsigned(spans))
        math::WithPrecision([&]<class Real>() { turn[1] = Real(turn[1]) * -1.f; });
    math::MultiplyQuaternions(self.rootTurn, turn, product);
    __builtin_memcpy(self.rootTurn, product, 16);
    self.span = spans;
}
} // namespace nfs::anim

#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/blending/blended_clip_sampler.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void MultiplyQuaternions(const float* left, const float* right, float* result);
void NFS_STDCALL PublishPlanarTurnOwned(const float* from, const float* to, float* result);
}  // namespace nfs::math



// StepBlendedSpans, zEAXSound.obj.

// 0x004A99C0, 247 bytes, the span step of the blended-pair controller
// (called from 0x004AA190 and 0x004AA310 with the whole spans the phase
// fold took away). thiscall, one stack word, `ret 0x4`.
//
// The first call only primes the accumulated turn: +0x54 = -1, the
// quaternion +0x58 = (0, 0, 0, 1.0), the flag +0x68 set. Afterwards a span
// count equal to +0x54 changes nothing. Otherwise the heading at the start
// of the channels (0x004A6A70 with both phases nought) and the heading at
// their ends (both phases the last key, the key count less one of the first
// and second entry at the current index +0x30 of the table +0x10, as
// floats) give a planar turn (0x0049AAB0, stdcall, from, to, result); when
// the new count is one past the old (+0x54 - 1 == count) the turn is
// reversed by the word at 0x00890DA8 (-1.0) on its second component. The
// accumulated turn is multiplied by it (0x0048DDF0 into a local, copied
// back word by word) and the count is kept at +0x54.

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

// 0x004A6A70, thiscall, `ret 0xC`: two phases and the (x, z) heading out.
using HeadingFn = unsigned char NFS_THISCALL(void* self, float first,
                                             float second, float* out);
using PlanarTurnFn = void NFS_STDCALL(const float* from, const float* to,
                                      float* result);
using MultiplyQuaternionsFn = void(const float* left, const float* right,
                                   float* result);

}  // namespace

void NFS_THISCALL StepBlendedSpans_4a99c0(void* self, int spans) {
    auto* const obj = static_cast<nfs::anim::BlendedClipSampler*>(self);
    if (obj->field_68 == 0) {
        At<int>(self, 0x54) = -1;
        obj->field_58 = 0u;
        obj->field_5c = 0u;
        obj->field_60 = 0u;
        obj->field_64 = 0x3f800000u;
        obj->field_68 = 1;
        return;
    }
    if (At<int>(self, 0x54) == spans) {
        return;
    }

    float start[2];
    ::nfs::CodeAt<HeadingFn>(0x004a6a70u)(self, 0.0f, 0.0f, start);

    void** const entry = obj->field_10 + obj->field_30;
    const int secondLast =
        static_cast<int>(At<unsigned short>(entry[1], 0x4)) - 1;
    const int firstLast =
        static_cast<int>(At<unsigned short>(entry[0], 0x4)) - 1;
    float end[2];
    ::nfs::CodeAt<HeadingFn>(0x004a6a70u)(self, static_cast<float>(firstLast),
                                          static_cast<float>(secondLast),
                                          end);

    float turn[4];
    ::nfs::Named<PlanarTurnFn>(&::nfs::math::PublishPlanarTurnOwned)(start, end, turn);
    if (At<int>(self, 0x54) - 1 == spans) {
        turn[1] = turn[1] * NFS_OBJ(earlySharedFloatNegativeOne);
    }

    float* const accumulated =
        reinterpret_cast<float*>(static_cast<unsigned char*>(self) + 0x58);
    unsigned product[4];
    ::nfs::Named<MultiplyQuaternionsFn>(&::nfs::math::MultiplyQuaternions)(
        accumulated, turn, reinterpret_cast<float*>(product));
    unsigned* const words = reinterpret_cast<unsigned*>(accumulated);
    words[0] = product[0];
    words[1] = product[1];
    words[2] = product[2];
    words[3] = product[3];
    At<int>(self, 0x54) = spans;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004a99c0, nfs::anim::StepBlendedSpans_4a99c0);
NFS_DIAGNOSTIC_CODE(0x004a99c0, nfs::anim::StepBlendedSpans_4a99c0);

#endif
