#include "game/runtime/flow/manager.h"
#include "game/car/parts/car_part_cull_geometry.h"
#include "game/car/parts/car_part_cull_angles.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// CarPartCuller_CullParts, zWorld.obj.

namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math

namespace nfs::sweep41 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

template <class T>
T Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

// A .rdata word the original names as a float operand.
float Constant(unsigned address) { return *::nfs::OpaqueAt<float>(address); }

// The x87 width the original works at between a store and its next use.
long double Wide(float value) { return value; }

}  // namespace

using BuildTurnFn = void* (void* result, const void* source, int turn);
using PlacePointFn = void* (float* result, const void* matrix,
                          const float* point);

// 0x007422D0, thiscall, `ret 0x8`. Eleven regions are tested against one
// point. The regions live in a fixed table from 0x0090504C to 0x009053BC in
// steps of 0x50; the answers go into the object in steps of 0x20, one byte
// each at +0x18, and the object also keeps two counters, +0x10 for the
// regions the point is inside and +0x14 for the ones it is not.
//
// A region is a set of planes: the count at +0, the kind at -4, the normals
// from +0x0C in steps of 0x10, and the plane constants from +0x34 onwards --
// the same word the region's own turn is kept in, which is why the original
// saves that word at the top of every step and puts it back at the bottom.
//
// The two kinds run the same arithmetic with opposite polarity, and this was
// read from the flag bytes rather than from the shape of the code. Kind 0
// leaves the loop the moment a plane answers below the threshold and calls
// the point outside; only a walk that reaches the end calls it inside. Kind 1
// leaves the moment a plane answers at or above it and calls the point
// inside. `test ah,0x5` with `jnp` is "less"; `test ah,0x1` with `je` is
// "not less".
//
// When the turn is not zero the point is first turned by its negation and the
// turned copy is used for the regions between 0x0090518C and 0x009051DC. The
// regions up to 0x0090509C instead fold the turn into their own +0x34 word.
//
// The address compares are signed in the original; every address here is well
// under 0x80000000, so comparing the pointers says the same thing.
void NFS_THISCALL CarPartCuller_CullParts(void* self, const float* point,
                                          int turn) {
    // Four, not three: 0x006BD940 is `D3DXVec3Transform` behind an import
    // thunk, and it answers with a `D3DXVECTOR4` -- sixteen bytes, 1.0f in the
    // fourth. Three floats here would put that 1.0f over the next thing in the
    // frame.
    float turned[4];
    turned[0] = point[0];
    turned[1] = point[1];
    turned[2] = point[2];

    if (static_cast<short>(turn) != 0) {
        float basis[16];
        basis[0] = 1.0f;
        basis[1] = 0.0f;
        basis[2] = 0.0f;
        basis[3] = 0.0f;
        basis[4] = 0.0f;
        basis[5] = 1.0f;
        basis[6] = 0.0f;
        basis[7] = 0.0f;
        basis[8] = 0.0f;
        basis[9] = 0.0f;
        basis[10] = 1.0f;
        basis[11] = 0.0f;
        basis[12] = 0.0f;
        basis[13] = 0.0f;
        basis[14] = 0.0f;
        basis[15] = 1.0f;
        ::nfs::CodeAt<BuildTurnFn>(0x006bdd20u)(basis, basis, -turn);
        ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(turned, basis, point);
    }

    using Geometry = ::nfs::car::CarPartCullGeometry;
    const auto firstRegion = reinterpret_cast<unsigned>(Geometry::CountCell(0));
    const unsigned char* const turnedFrom = Geometry::CountCell(4);
    const unsigned char* const turnedTo = Geometry::CountCell(5);
    const unsigned char* const foldTurnUpTo = Geometry::CountCell(1);

    // Stock advances from 0x90504C by 0x50 to 0x9053BC: eleven regions.
    // Its limit happens to lie in another object; no region uses that limit as data.
    unsigned char* answer = static_cast<unsigned char*>(self);
    for (unsigned index = 0; index != Geometry::rowCount; ++index) {
        auto* const region =
            reinterpret_cast<unsigned char*>(firstRegion + index * Geometry::rowStride);
        const float saved = At<float>(region, 0x34);
        unsigned char outside = 1;

        if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 3) {
            const float* source = point;
            if (region >= turnedFrom && region <= turnedTo) {
                source = turned;
            }

            if (region <= foldTurnUpTo) {
                if (static_cast<unsigned short>(turn) > 0x8000u) {
                    turn = -turn;
                }
                // `fild` of the zero-extended low half, divided and added at
                // the x87 width with one rounding at the store.
                At<float>(region, 0x34) = static_cast<float>(
                    static_cast<long double>(
                        static_cast<int>(static_cast<unsigned short>(turn))) /
                        Constant(NFS_ADDR(::nfs::car::PartCullAngles().divisor)) +
                    At<float>(region, 0x34));
            }

            const int count = At<int>(region, 0x00);
            if (count > 0) {
                const float dx = source[0] - At<float>(answer, 0x00);
                const float dy = source[1] - At<float>(answer, 0x04);
                const float dz = source[2] - At<float>(answer, 0x08);
                const int kind = At<int>(region - 4, 0x00);

                if (kind == 0) {
                    const float* plane =
                        reinterpret_cast<const float*>(region + 0x0c);
                    const float* limit =
                        reinterpret_cast<const float*>(region + 0x34);
                    int index = 0;
                    while (index < count) {
                        float normal[3];
                        normal[0] = plane[-2];
                        normal[1] = plane[-1];
                        normal[2] = plane[0];
                        if (Global<int>(NFS_AT(bss_009B0910)) != 0) {
                            ::nfs::math::NormaliseThree(normal, normal);
                        }
                        const long double reach =
                            (Wide(normal[2]) * dz + Wide(normal[1]) * dy) +
                            Wide(dx) * normal[0];
                        if (reach - *limit < Constant(NFS_AT_INT(sharedFloatZero))) {
                            break;
                        }
                        ++limit;
                        ++index;
                        plane += 4;
                    }
                    if (index == count) {
                        outside = 0;
                    }
                } else if (kind == 1) {
                    const float* plane =
                        reinterpret_cast<const float*>(region + 0x0c);
                    const float* limit =
                        reinterpret_cast<const float*>(region + 0x34);
                    int index = 0;
                    while (index < count) {
                        float normal[3];
                        normal[0] = plane[-2];
                        normal[1] = plane[-1];
                        normal[2] = plane[0];
                        if (Global<int>(NFS_AT(bss_009B0910)) != 0) {
                            ::nfs::math::NormaliseThree(normal, normal);
                        }
                        const long double reach =
                            (Wide(normal[2]) * dz + Wide(normal[1]) * dy) +
                            Wide(normal[0]) * dx;
                        if (!(reach - *limit < Constant(NFS_AT_INT(sharedFloatZero)))) {
                            outside = 0;
                            break;
                        }
                        ++limit;
                        ++index;
                        plane += 4;
                    }
                }
            }
        }

        At<unsigned char>(answer, 0x18) = outside;
        At<float>(region, 0x34) = saved;
        if (outside == 0) {
            ++At<int>(answer, 0x10);
        } else {
            ++At<int>(answer, 0x14);
        }

        answer += 0x20;
    }
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x007422d0, nfs::sweep41::CarPartCuller_CullParts);
NFS_DIAGNOSTIC_CODE(0x007422d0, nfs::sweep41::CarPartCuller_CullParts);
