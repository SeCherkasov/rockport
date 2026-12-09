#include "core/original_data/shared/camera_support_tables.h"
#include "game/render/particles/particle.h"
#include "game/render/particles/particle_renderer.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformPoint(const float* point, const void* matrix, float* result);
}  // namespace nfs::math



// 0x004FEF50 -- PlatRotateScaleParticle, of zEcstasy.obj.
//
// cdecl, six stack arguments, bare `ret`. A particle carries its spin as a
// binary angle at +0x6A and its size at +0x0C. The two corner offsets handed
// in are turned about the axis at the fourth argument by that spin, each
// written to its own sink, and each sink is then scaled by the size.
//
// 0x00894958 is 360/65536: the field at +0x6A is a whole turn in sixteen bits
// and BuildRotate is given degrees. The original reads it with `movzx`, so
// the angle is unsigned and the half turn is 0x8000, not -0x8000.
//
// The matrix is sixteen words and no more: the original builds it at
// [esp+0x18] of a frame whose first argument sits at [esp+0x60], and
// BuildRotate fills all sixteen.
//
// The sinks are written in the order the original writes them -- the sixth
// argument first at 0x004FF00D, the fifth after it at 0x004FF05E -- and the
// size is fetched afresh for the second (`mov ecx,[ebx+0xc]` at 0x004FF01F).
// Neither is scheduling: the two sinks may be one pointer, and so may the
// particle and a sink, and the original's answer in both cases is whatever
// falls out of doing it in this order.
//
// Every product leaves the register stack straight into a four-byte store, so
// nothing here is held wide across a read.

namespace nfs::render {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned short Word(void* base, unsigned offset) {
    return *reinterpret_cast<unsigned short*>(
        static_cast<unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// The bits of one cell, copied rather than read as a number. The original
// hands the axis over as three words (`push ecx`, `push edx`, `push eax` at
// 0x004FEF66) and never puts them on the register stack; a copy through the
// coprocessor would quiet a signalling NaN that the original passes on as it
// found it.
inline unsigned WordOf(const float* cell) {
    unsigned bits = 0;
    __builtin_memcpy(&bits, cell, sizeof bits);
    return bits;
}

// 0x005CFA60 -- BuildRotate, cdecl, five stack arguments: the sixteen-word
// matrix, the angle in degrees and the axis a component at a time. The three
// components are named as words for the reason above; on the stack a word and
// a float are the same four bytes.
using BuildRotateFn = void(float* matrix, float degrees, unsigned x,
                           unsigned y, unsigned z);

// 0x00486610 -- UMath::RotateTranslate, cdecl, three stack arguments.
using RotateTranslateFn = void(const float* point, const void* matrix,
                               float* out);

// 360/65536.
constexpr auto kDegreesPerUnit = NFS_DATA_LOCATION(packedAngleDegreesPerUnit);

// The three products of one sink, read before the first of them is written,
// the way the original carries them in registers.
inline void Scale(float* sink, float size) {
    const float x = sink[0] * size;
    const float y = sink[1] * size;
    const float z = sink[2] * size;
    sink[0] = x;
    sink[1] = y;
    sink[2] = z;
}

}  // namespace

void ParticleRenderer::TransformQuad(ParticlePrefix* particle, const float* first,
                             const float* second, const float* axis,
                             float* secondSink, float* firstSink) {
    auto* const source = static_cast<ParticlePrefix*>(particle);
    const int spin = source->spin;

    float matrix[16];
    ::nfs::CodeAt<BuildRotateFn>(0x005cfa60u)(
        matrix, static_cast<float>(spin) * Constant(NFS_LOCATION_ADDRESS(kDegreesPerUnit)),
        WordOf(axis + 0), WordOf(axis + 1), WordOf(axis + 2));

    ::nfs::Named<RotateTranslateFn>(&::nfs::math::TransformPoint)(second, matrix, secondSink);
    ::nfs::Named<RotateTranslateFn>(&::nfs::math::TransformPoint)(first, matrix, firstSink);

    Scale(firstSink, source->size);
    Scale(secondSink, source->size);
}

void PlatRotateScaleParticle(void* particle, const float* first,
                             const float* second, const float* axis,
                             float* secondSink, float* firstSink) {
    ParticleRenderer::TransformQuad(static_cast<ParticlePrefix*>(particle),
        first, second, axis, secondSink, firstSink);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fef50, nfs::render::PlatRotateScaleParticle);
NFS_DIAGNOSTIC_CODE(0x004fef50, nfs::render::PlatRotateScaleParticle);
