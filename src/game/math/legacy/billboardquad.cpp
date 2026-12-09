#if defined(__x86_64__)
#include "game/math/vectors/face_intersection.h"
#include "game/math/calculation.h"

namespace nfs::math {
bool PointInsidePolygon_726af0(void* self, const float* point, float* distance) {
    return WithPrecision([&]<class Real>() {
        auto* bytes = static_cast<unsigned char*>(self);
        const auto* vertices = reinterpret_cast<const float*>(bytes + 0x30);
        const auto* normal = reinterpret_cast<const float*>(bytes + 0x70);
        const int count = *reinterpret_cast<const signed char*>(bytes + 9);
        float frame[8][4];
        for (int i = 0; i < count; ++i)
            for (unsigned j = 0; j < 3; ++j)
                frame[i][j] = float(Real(vertices[i * 4 + j]) - point[j]);
        auto cross = [&](unsigned out, unsigned left, unsigned right) {
            const auto* a = frame[left]; const auto* b = frame[right];
            frame[out][0] = float(Real(a[1]) * b[2] - Real(a[2]) * b[1]);
            frame[out][1] = float(Real(a[2]) * b[0] - Real(a[0]) * b[2]);
            frame[out][2] = float(Real(a[0]) * b[1] - Real(a[1]) * b[0]);
        };
        cross(4, 0, 1); cross(5, 1, 2);
        if (count == 4) { cross(6, 2, 3); cross(7, 3, 0); }
        else cross(6, 2, 0);
        for (int edge = 0; edge < count; ++edge) {
            // 0x00726CC7 compares the unspilled register-width sum.
            const Real dot = (Real(frame[4 + edge][0]) * normal[0] +
                Real(frame[4 + edge][2]) * normal[2]) + Real(frame[4 + edge][1]) * normal[1];
            if (dot < 0.0f) return false;
        }
        if (distance != nullptr)
            *distance = float(-((Real(frame[0][1]) * normal[1] +
                Real(frame[0][2]) * normal[2]) + Real(frame[0][0]) * normal[0]));
        return true;
    });
}
} // namespace nfs::math
#else
#include "game/render/geometry/quad_buffers.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/particles/particle.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void SpreadFourCorners(const void* centre, const void* first, const void* second, void* lessDifference, void* lessSum, void* plusSum, void* plusDifference);;
using SpreadFourCornersFn = void(const void* centre, const void* first, const void* second, void* lessDifference, void* lessSum, void* plusSum, void* plusDifference);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CrossIntoFirst(float* result, const float* left, const float* right);
}  // namespace nfs::math



// A sixth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band and the habits of the original that recur
// across it.
//
// Two bodies, both geometry. One pushes a camera-facing quad into the vertex
// buffer the sprite pass walks; the other tests the edges of a triangle or
// quad against a plane whose normal is stored in the polygon.

namespace nfs::math {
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

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One vertex of the sprite stream, twenty-four bytes, exactly as the original
// lays it out: position, a packed colour copied straight out of the source
// record, and a texture coordinate pair.
struct SpriteVertex {
    float x;
    float y;
    float z;
    unsigned colour;
    float u;
    float v;
};

}  // namespace

// ---------------------------------------------------------------------------
// 0x006C1160 -- append one camera-facing quad to the sprite vertex stream.
//
// The stream is three globals. 0x0093CB1C is the write cursor and is advanced
// by the ninety-six bytes of the four vertices; 0x0093CB20 is the address the
// stream ends at; 0x0093CB10 is a one-byte flag the pass reads afterwards and
// which every emitted quad overwrites with the low bit of the caller's flags.
//
// The guard is the original's and is reproduced as it stands: the cursor must
// be non-null and must be *below* the end, and nothing checks that the ninety-
// six bytes about to be written also fit. A quad that starts one byte short of
// the end is written in full.
//
// The record the quad is built from:
//
//     +0x08  the packed colour, read again for every vertex
//     +0x50  the centre, three floats
//     +0x60  four sixteen-bit texture coordinates, at +0x60, +0x62, +0x64 and
//            +0x66. 0x00899DDC is 1/65535, which is what says they are a
//            normalised pair of ranges rather than pixels.
//
// There are two ways to the four corners. When both of the last two arguments
// are given, 0x004FE220 is handed the centre as a four-component point along
// with them and answers the four corners itself. When either is null, the
// corners are built here out of the two half-extent vectors instead, as
// centre +/- right +/- up. The two paths meet at the same four sixteen-byte
// slots, and the tail that writes the vertices is shared.
//
// The original spells the sixteen-bit coordinates two different ways -- two of
// them with `movzx` and two by masking the low half of a dword, which is why
// MSVC's unsigned-to-float idiom (`fild` plus a conditional 2^32) appears
// twice in the middle of the body. Both spellings answer the same float for
// every value a sixteen-bit field can hold; they are written below the way the
// original writes them so the reading stays checkable.
void NFS_THISCALL EmitBillboardQuad_6c1160(void* /*self*/, void* record, const float* right,
                                          const float* up, int flags,
                                          const float* first,
                                          const float* second) {
    auto* const particle = static_cast<::nfs::render::ParticlePrefix*>(record);
    auto& buffer = ::nfs::render::QuadBuffers::Global();
    auto* cursor = static_cast<unsigned char*>(buffer.vertexData);
    if (cursor == nullptr) {
        return;
    }
    if (cursor >= static_cast<unsigned char*>(buffer.vertexEnd)) {
        return;
    }

    // Four sixteen-byte corner slots, in the order the original keeps them in
    // its frame. 0x004FE220 writes four floats into each, so they are four
    // wide here as well.
    float corners[4][4];

    if (first != nullptr && second != nullptr) {
        const float centre[4] = {particle->field_50,
                                 particle->field_54,
                                 particle->field_58, 1.0f};
        using SpreadFn = void(const float*, const float*, const float*, float*,
                              float*, float*, float*);
        ::nfs::Named<::nfs::math::SpreadFourCornersFn>(&::nfs::math::SpreadFourCorners)(centre, first, second, corners[0],
                                            corners[1], corners[3],
                                            corners[2]);
    } else {
        const float sumX = right[0] + particle->field_50;
        const float sumY = particle->field_54 + right[1];
        const float sumZ = right[2] + particle->field_58;
        const float differenceX = particle->field_50 - right[0];
        const float differenceY = particle->field_54 - right[1];
        const float differenceZ = particle->field_58 - right[2];

        corners[0][0] = sumX - up[0];
        corners[0][1] = sumY - up[1];
        corners[0][2] = sumZ - up[2];
        corners[1][0] = sumX + up[0];
        corners[1][1] = sumY + up[1];
        corners[1][2] = sumZ + up[2];
        corners[2][0] = differenceX + up[0];
        corners[2][1] = differenceY + up[1];
        corners[2][2] = differenceZ + up[2];
        corners[3][0] = differenceX - up[0];
        corners[3][1] = differenceY - up[1];
        corners[3][2] = differenceZ - up[2];
    }

    const float scale = Constant(NFS_AT_INT(rdata_00899DDC));
    const float low =
        static_cast<float>(static_cast<int>(At<unsigned short>(record, 0x62))) *
        scale;
    const float left =
        static_cast<float>(particle->uv_first & 0xffffu) * scale;
    const float high =
        static_cast<float>(static_cast<int>(At<unsigned short>(record, 0x66))) *
        scale;
    const float rightEdge =
        static_cast<float>(particle->uv_last & 0xffffu) * scale;

    SpriteVertex* vertex = reinterpret_cast<SpriteVertex*>(cursor);

    vertex[0].x = corners[0][0];
    vertex[0].y = corners[0][1];
    vertex[0].z = corners[0][2];
    vertex[0].colour = particle->colour;
    vertex[0].u = high;
    vertex[0].v = left;

    vertex[1].x = corners[1][0];
    vertex[1].y = corners[1][1];
    vertex[1].z = corners[1][2];
    vertex[1].colour = particle->colour;
    vertex[1].u = high;
    vertex[1].v = rightEdge;

    vertex[2].x = corners[2][0];
    vertex[2].y = corners[2][1];
    vertex[2].z = corners[2][2];
    vertex[2].colour = particle->colour;
    vertex[2].u = low;
    vertex[2].v = rightEdge;

    vertex[3].x = corners[3][0];
    vertex[3].y = corners[3][1];
    vertex[3].z = corners[3][2];
    vertex[3].colour = particle->colour;
    vertex[3].u = low;
    vertex[3].v = left;

    buffer.vertexData = cursor + 0x60;
    buffer.applyBlend = static_cast<unsigned char>(flags & 1);
}

// ---------------------------------------------------------------------------
// 0x00726AF0 -- is a point on the inner side of every edge of a stored
// polygon, and if so how far is it from the plane.
//
// The polygon is the object's own: a vertex count in the
// signed byte at +0x09, the vertices from +0x30 sixteen bytes apart, and the
// plane normal already there at +0x70. And the polygon may have four corners
// as well as three -- the original decides between the two by comparing the
// count against 4 exactly, so the count is 3 or 4 and nothing else.
//
// That bound matters for the frame. The original keeps four sixteen-byte
// vertex slots followed immediately by four sixteen-byte area slots, and the
// copy at the top is written against the count rather than against 4: a count
// of five would write over the first area slot. The array below is laid out
// the same way -- eight contiguous slots, vertices in 0..3 and areas in 4..7 --
// so it goes wrong in the same place and no earlier.
//
// The original unrolls the copy four vertices at a time and reaches the fourth
// z through `[eax + ebx - 0x40]`, where ebx is the distance between its own
// frame and the object; that is register pressure, not meaning, and it is
// written here as the loop it is.
//
// The sign test is `fcomp` against zero with `test ah,0x5` and `jnp`, which
// fails only on "strictly less": a point exactly on an edge passes, and so
// does a NaN.
bool NFS_THISCALL PointInsidePolygon_726af0(void* self, const float* point,
                                            float* distance) {
    float frame[8][4];

    const int count = At<signed char>(self, 0x09);
    for (int corner = 0; corner < count; ++corner) {
        const float* vertex = &At<float>(self, 0x30 + 0x10u * corner);
        frame[corner][0] = vertex[0] - point[0];
        frame[corner][1] = vertex[1] - point[1];
        frame[corner][2] = vertex[2] - point[2];
    }

    using CrossFn = void(float*, const float*, const float*);
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(frame[4], frame[0], frame[1]);
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(frame[5], frame[1], frame[2]);
    if (At<signed char>(self, 0x09) == 4) {
        ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(frame[6], frame[2], frame[3]);
        ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(frame[7], frame[3], frame[0]);
    } else {
        ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(frame[6], frame[2], frame[0]);
    }

    const int edges = At<signed char>(self, 0x09);
    for (int edge = 0; edge < edges; ++edge) {
        const float dot = frame[4 + edge][0] * At<float>(self, 0x70) +
                          frame[4 + edge][2] * At<float>(self, 0x78) +
                          frame[4 + edge][1] * At<float>(self, 0x74);
        if (dot < Constant(NFS_AT_INT(sharedFloatZero))) {
            return false;
        }
    }

    if (distance != nullptr) {
        *distance = -(frame[0][1] * At<float>(self, 0x74) +
                      frame[0][2] * At<float>(self, 0x78) +
                      frame[0][0] * At<float>(self, 0x70));
    }
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c1160, nfs::math::EmitBillboardQuad_6c1160);
NFS_DIAGNOSTIC_CODE(0x006c1160, nfs::math::EmitBillboardQuad_6c1160);
NFS_BIND_CODE(0x00726af0, nfs::math::PointInsidePolygon_726af0);
NFS_DIAGNOSTIC_CODE(0x00726af0, nfs::math::PointInsidePolygon_726af0);
#endif
