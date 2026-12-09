#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/render/scene/frame_matrices.h"
// The scattered direction picked at 0x004FE930.
//
// The only caller is 0x00509B30. The object hands over three float cells and
// the state of a generator; what comes back is one direction, turned away
// from the object's own orientation by two random angles.
//
// The spread itself lives two hops away from the object: [self+0x7C] holds a
// pointer whose +0x8 leads to the block whose +0xF8 is the width of the cone.
// The first sample is taken over that width and then moved down by half of
// it, so it lands symmetrically around zero; the second is taken over 360 and
// moved down by 180 the same way.
//
// Both angles take the road already seen at 0x0046B7E0: multiplied by 65536,
// truncated through the CRT's _ftol, divided by 360. The original writes that
// division as a multiply by 0xB60B60B7 with a shift and a sign fixup, which
// is what a compiler emits for a signed divide by 360.
//
// The first angle is only ever used narrow -- the original stores it with
// `fstp DWORD PTR [esp+0x24]` at 0x004FE99B and reads the cell back at
// 0x004FE9E6 -- so it goes through a volatile float slot here. The second one
// stays on the register stack from the subtraction to the truncation and is
// never rounded.
//
// The orientation is a copy of the object's own transform with its last row
// replaced by (0, 0, 0, 1): the original calls the copy at 0x00444FE0 and
// then writes those four words over the copy's tail at 0x004FE964..0x004FE97C.
//
// Neither transform call clears the stack, and neither does any other callee:
// the original pushes seventeen words across all eight calls and takes 0x44
// off in one go at 0x004FEA4D.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "game/render/particles/emitter.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eMulVector(void* result, const void* matrix, const void* vector);;
using eMulVectorFn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double RandomScaledFrom_45d9e0(float scale, unsigned* state);
long double SineOfPackedAngle(unsigned short angle);
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using CopyTransformFn = void(void*, const void*);
using RandomScaledFn = long double(float, unsigned*);
using CosineFn = decltype(::nfs::math::CosineOfPackedAngle);
using SineFn = long double(unsigned short);
using TurnTransformFn = void* (float*, const float*, int);
using CarryThroughFn = void* (float*, const float*, const float*);


int AngleToUnits(long double degrees) {
    return ::nfs::math::IntegerConversion::ToInt32(degrees * ::nfs::math::FixedPoint16Scale()) / 360;
}

}  // namespace

void NFS_THISCALL Emitter_GetDiscVelocity(void* self, float* outX,
                                             float* outY, float* outZ,
                                             unsigned* generator) {
    auto* const emitter = static_cast<Emitter*>(self);
    const void* const carrier = At<const void*>(emitter->field_7c, 0x8);
    const float spread = At<float>(carrier, 0xf8);

    float orientation[16];
    ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(
        orientation, static_cast<const unsigned char*>(self) + 0x20);
    orientation[12] = 0.0f;
    orientation[13] = 0.0f;
    orientation[14] = 0.0f;
    orientation[15] = 1.0f;

    const long double drawn =
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaledFrom_45d9e0)(spread, generator);
    volatile float rounded = static_cast<float>(
        drawn - static_cast<long double>(spread) * NFS_OBJ(sharedGeneralHalf));
    const float tilt = rounded;

    const long double heading =
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaledFrom_45d9e0)(360.0f, generator) -
        NFS_OBJ(sharedDegreesPerHalfTurn);
    const int headingUnits = AngleToUnits(heading);

    float direction[4];
    direction[0] = ::nfs::Named<CosineFn>(&::nfs::math::CosineOfPackedAngle)(
        __builtin_bit_cast(unsigned, headingUnits));
    direction[1] = static_cast<float>(
        ::nfs::Named<SineFn>(&::nfs::math::SineOfPackedAngle)(static_cast<unsigned short>(headingUnits)));
    direction[2] = 0.0f;

    const int tiltUnits = AngleToUnits(static_cast<long double>(tilt));

    float turned[16];
    ::nfs::CodeAt<TurnTransformFn>(0x006bdc60u)(
        turned, DefaultWorldTransform(), tiltUnits);

    ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(direction, turned, direction);
    ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(direction, orientation, direction);

    *outX = direction[0];
    *outY = direction[1];
    *outZ = direction[2];
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fe930, nfs::render::Emitter_GetDiscVelocity);
NFS_DIAGNOSTIC_CODE(0x004fe930, nfs::render::Emitter_GetDiscVelocity);
