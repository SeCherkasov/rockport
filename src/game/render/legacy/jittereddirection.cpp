#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/render/scene/frame_matrices.h"
// The jittered direction picked at 0x004FEA70.
//
// The same object and the same caller as 0x004FE930: [self+0x7C] leads through
// +0x8 to the block whose +0xF8 is the width of the spread, and the three
// float cells the caller hands over come back holding one direction.
//
// Where 0x004FE930 turns a fresh unit vector, this one turns the object's own
// vector at self+0x40, and it turns it three times -- once about each of the
// three axes the transforms at 0x006BDBB0, 0x006BDC60 and 0x006BDD20 stand
// for. Each of the three angles is drawn over the width of the spread and then
// moved down by half of it; the half is computed once and kept in the frame,
// and the original reuses that same slot for the third angle once the last
// subtraction is done.
//
// All four values are narrowed on the way: the original writes each of them
// with `fstp DWORD PTR` and reads the cell back, so they go through volatile
// float slots here rather than staying wide.
//
// The angles take the road of 0x0046B7E0: multiplied by 65536, truncated
// through the CRT's _ftol, divided by 360 -- written in the original as the
// multiply by 0xB60B60B7 a compiler emits for a signed divide by 360.
//
// The first transform reads the block at 0x00987AB0; the second and the third
// read the matrix they are about to overwrite, which the original spells out
// by pushing the same address twice. None of the callees clears the stack: the
// original pushes eighteen words across all eight calls and takes 0x48 off in
// one go at 0x004FEB8C.

#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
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

using RandomScaledFn = long double(float, unsigned*);
using TurnTransformFn = void* (float*, const float*, int);
using CarryThroughFn = void* (float*, const float*, const float*);


int AngleToUnits(float degrees) {
    return ::nfs::math::IntegerConversion::ToInt32(static_cast<long double>(degrees) *
                              ::nfs::math::FixedPoint16Scale()) /
           360;
}

}  // namespace

void NFS_THISCALL Emitter_GetConeVelocity(void* self, float* outX,
                                               float* outY, float* outZ,
                                               unsigned* generator) {
    auto* const emitter = static_cast<Emitter*>(self);
    const void* const carrier = At<const void*>(emitter->field_7c, 0x8);
    const float spread = At<float>(carrier, 0xf8);

    volatile float halfSlot = static_cast<float>(
        static_cast<long double>(spread) * NFS_OBJ(sharedGeneralHalf));
    const float half = halfSlot;

    volatile float firstSlot = static_cast<float>(
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaledFrom_45d9e0)(spread, generator) - half);
    const float first = firstSlot;

    volatile float secondSlot = static_cast<float>(
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaledFrom_45d9e0)(spread, generator) - half);
    const float second = secondSlot;

    volatile float thirdSlot = static_cast<float>(
        ::nfs::Named<RandomScaledFn>(&::nfs::math::RandomScaledFrom_45d9e0)(spread, generator) - half);
    const float third = thirdSlot;

    float turned[16];
    ::nfs::CodeAt<TurnTransformFn>(0x006bdbb0u)(
        turned, DefaultWorldTransform(), AngleToUnits(first));
    ::nfs::CodeAt<TurnTransformFn>(0x006bdc60u)(turned, turned,
                                             AngleToUnits(second));
    ::nfs::CodeAt<TurnTransformFn>(0x006bdd20u)(turned, turned,
                                             AngleToUnits(third));

    float carried[4];
    ::nfs::Named<::nfs::math::eMulVectorFn>(&::nfs::math::eMulVector)(
        carried, turned,
        reinterpret_cast<const float*>(static_cast<unsigned char*>(self) + 0x40));

    *outX = carried[0];
    *outY = carried[1];
    *outZ = carried[2];
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fea70, nfs::render::Emitter_GetConeVelocity);
NFS_DIAGNOSTIC_CODE(0x004fea70, nfs::render::Emitter_GetConeVelocity);
