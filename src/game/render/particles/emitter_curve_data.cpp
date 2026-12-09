#include "game/render/particles/xbox360_particles.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/particles/emitter_curve_data.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void UnpackColour(unsigned packed, float* result);
}  // namespace nfs::math



// EmitterDataAttribWrapper, zEcstasy.obj.

namespace nfs::render {
// 0x00503AF0, 102 bytes. EmitterDataAttribWrapper constructor: the
// emitterdata base 0x004FD750 (thiscall, `ret 0xC`) with the key and two
// nulls, the sixteen words at +0x20 and the sixteen at +0x60 cleared
// (`rep stosd` each), then the bases computed (0x004FE5E0, thiscall).
// FuncInfo 0x008D019C, no try blocks. Thiscall, `ret 0x4`, eax = this.
using Ctor503af0BaseFn = void* NFS_THISCALL(void* self, unsigned key,
                                            void* first, void* second);

EmitterCurveData* EmitterCurveData::Initialize(unsigned key) {
    void* const self = this;
    CodeAt<Ctor503af0BaseFn>(0x004fd750u)(self, key, nullptr, nullptr);
    ::nfs::FillWords(static_cast<unsigned char*>(self) + 0x20, 0u, 0x10u);
    ::nfs::FillWords(static_cast<unsigned char*>(self) + 0x60, 0u, 0x10u);
    CalculateCurveBases();
    return this;
}

void* NFS_THISCALL Construct_503af0(void* self, unsigned key) {
    return static_cast<EmitterCurveData*>(self)->Initialize(key);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00503af0, nfs::render::Construct_503af0);
NFS_DIAGNOSTIC_CODE(0x00503af0, nfs::render::Construct_503af0);

namespace nfs::render {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline long double Wide(float value) {
    return value;
}

}  // namespace


// 0x004FE5E0 -- thiscall, bare `ret`: no stack arguments.
// Builds the two sixty-four byte blocks a track pair is fed from and hands
// each to 0x0045EA70 together with the same four scalars.
//
// self+0x04 gates the whole body; self+0x08 is the source description;
// self+0x20 and self+0x60 are the two destinations.
//
// Source fields, all of them read here:
//
//   +0x20..+0x2C  four floats scaled by 182.04445 (0x00899DD4) -- that is
//                 65536/360, so these are degrees turned into the sixteen-bit
//                 turn the rest of the pipeline speaks
//   +0x40..+0x4C  four floats halved (0x008933D4 is 0.5)
//   +0x50..+0x5C  four floats scaled by a third (0x00894C30), handed on as
//                 the last four arguments of both calls
//   +0xAC, +0xE4, +0xB0, +0xB4  four packed words, each unpacked by
//                 0x004FE540 into four floats
//
// The first block is those four unpacked quadruples laid end to end. The
// second is cleared to zero and then filled in a stride of four: the halved
// value goes to the first lane of each row, the scaled angle to the second,
// and the remaining two lanes of every row keep the zero. The clear is
// written as the same `rep stosd` the original emits, preserving the exact
// sixteen-word clear before the scalar calculations.
//
// The order the original works in is kept even where it does not matter: the
// four unpacks happen before the clear, and the clear touches only the second
// block, which starts sixty-four bytes below the first.
//
// Nothing is returned; the caller overwrites eax with its own `this`.
void EmitterCurveData::CalculateCurveBases() {
    void* const self = this;
    auto* const data = this;
    using UnpackFn = void(unsigned, float*);
    using EmitFn = void(void*, void*, float, float, float, float);

    if (data->field_4 == 0) {
        return;
    }

    void* const source = xbox360_particles::EmitterAttributeBase(data);

    const unsigned fourth = At<unsigned>(source, 0xb4);
    const unsigned second = At<unsigned>(source, 0xe4);
    const unsigned third = At<unsigned>(source, 0xb0);
    const unsigned first = At<unsigned>(source, 0xac);

    float packed[16];
    ::nfs::Named<UnpackFn>(&::nfs::math::UnpackColour)(first, packed);
    ::nfs::Named<UnpackFn>(&::nfs::math::UnpackColour)(second, packed + 4);
    ::nfs::Named<UnpackFn>(&::nfs::math::UnpackColour)(third, packed + 8);
    ::nfs::Named<UnpackFn>(&::nfs::math::UnpackColour)(fourth, packed + 12);

    float lanes[16];
    {
        void* cursor = lanes;
        unsigned words = 16;
        asm volatile("rep stosl"
                     : "+D"(cursor), "+c"(words)
                     : "a"(0u)
                     : "memory");
    }

    const long double third_of = Wide(NFS_OBJ(sharedFloatOneThird));
    const float scalar_a =
        static_cast<float>(Wide(At<float>(source, 0x50)) * third_of);
    const float scalar_b =
        static_cast<float>(Wide(At<float>(source, 0x54)) * third_of);
    const float scalar_c =
        static_cast<float>(Wide(At<float>(source, 0x58)) * third_of);
    const float scalar_d =
        static_cast<float>(Wide(At<float>(source, 0x5c)) * third_of);

    const long double half = Wide(NFS_OBJ(sharedGeneralHalf));
    lanes[0] = static_cast<float>(Wide(At<float>(source, 0x40)) * half);
    lanes[4] = static_cast<float>(Wide(At<float>(source, 0x44)) * half);
    lanes[8] = static_cast<float>(Wide(At<float>(source, 0x48)) * half);
    lanes[12] = static_cast<float>(Wide(At<float>(source, 0x4c)) * half);

    const long double turn = Wide(NFS_OBJ(sharedAngleUnitsPerDegree));
    lanes[1] = static_cast<float>(Wide(At<float>(source, 0x20)) * turn);
    lanes[5] = static_cast<float>(Wide(At<float>(source, 0x24)) * turn);
    lanes[9] = static_cast<float>(Wide(At<float>(source, 0x28)) * turn);
    lanes[13] = static_cast<float>(Wide(At<float>(source, 0x2c)) * turn);

    ::nfs::CodeAt<EmitFn>(0x0045ea70u)(static_cast<unsigned char*>(self) + 0x20,
                                       packed, scalar_a, scalar_b, scalar_c,
                                       scalar_d);
    ::nfs::CodeAt<EmitFn>(0x0045ea70u)(static_cast<unsigned char*>(self) + 0x60,
                                       lanes, scalar_a, scalar_b, scalar_c,
                                       scalar_d);
}

void NFS_THISCALL EmitterDataAttribWrapper_CalculateBases(void* self) {
    static_cast<EmitterCurveData*>(self)->CalculateCurveBases();
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fe5e0, nfs::render::EmitterDataAttribWrapper_CalculateBases);
NFS_DIAGNOSTIC_CODE(0x004fe5e0, nfs::render::EmitterDataAttribWrapper_CalculateBases);
