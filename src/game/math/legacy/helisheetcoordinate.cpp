#include "game/world/original_data/world_object_slots.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/helisheetcoordinate.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
bool PointInsideWideRing(const void* point, const void* ring, int count);;
using PointInsideWideRingFn = bool(const void* point, const void* ring, int count);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CrossIntoFirst(float* result, const float* left, const float* right);
void NormaliseThree(float* result, const float* source);
void* NFS_THISCALL HeliSheetManager_FindHeliPoly(void* self, const float* point);
}  // namespace nfs::math



// HeliSheetCoordinate, zWorld.obj.

// 0x00754290 -- the height of a plane over a two-dimensional point, with the
// plane taken from three positions the object carries.
//
// thiscall, `ret 0xC`: the object arrives in ecx (`mov edi,ecx`) and three
// stack words follow -- the point (`mov ebx,[ebp+0x8]`, and only its first two
// floats are ever read), an optional three-float sink for the normal
// (`[ebp+0xc]`) and an optional byte flag (`[ebp+0x10]`).
//
// The cache is the object's own: a byte at +0x4 says the three floats at +0x10
// still describe the point, and 0x00460460 -- cdecl, three stack words, a byte
// answer -- is asked whether they do. When they do not, 0x0074B180 is asked on
// the object that stands AT 0x009B0BC0 (`mov ecx,0x9B0BC0` is an immediate,
// not a slot) for whatever covers the point; nothing found means the flag at
// +0x4 goes down, the caller's byte goes to zero and the previous answer at
// +0x0 is handed back unchanged. Something found means 0x0073D1B0 fills the
// three floats at +0x10 from it.
//
// The plane: two edges are taken from +0x30 and +0x20 against the cached
// point, 0x0045F7C0 crosses them and 0x0045F490 normalises the result, and the
// answer is
//
//     (n1*p1 + n0*p0  -  ((n2*c2 + n1*c1) + n0*c0)) * (-1.0f / n2)
//
// written in exactly that association, which is the height of the plane over
// the point. The reciprocal is a division of its own in the original
// (`fld ds:0x890DA8; fdiv [n2]; fmulp`), not a division of the difference.
//
// The answer leaves in st(0): the store into +0x0 is `fst`, which does not
// pop, so the caller gets the wide value and the object keeps the narrowed
// one. Hence `long double` -- a `float` return would put an `fstp`/`fld` pair
// in front of the `ret`. Every other `fstp` of the original into four bytes is
// a volatile slot here.

namespace nfs::math {
namespace {

inline float* Floats(void* base, unsigned offset) {
    return reinterpret_cast<float*>(static_cast<unsigned char*>(base) + offset);
}

inline long double Wide(float value) { return value; }

// One `fstp` of the original into four bytes. Naming a local `float` is not a
// narrowing at -O3 when the expression is made of floats; the volatile slot is
// the only thing that always narrows.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x00460460 -- cdecl, three stack words, `add esp,0xC` at the site, answer in
// al.
using MatchesFn = bool (const float* point, const float* cached,
                                int count);

// 0x0074B180 -- thiscall, `ret 0x4`.
using LookUpFn = void* NFS_THISCALL(void* owner, const float* point);

// 0x0073D1B0 -- thiscall, `ret 0x4`; it writes three floats into the sink.
using UnpackFn = void NFS_THISCALL(void* source, float* sink);

// 0x0045F7C0 -- cdecl, three stack words; 0x0045F490 -- cdecl, two. Both end
// on a bare `ret` and the site cleans 0x14 for the pair.
using CrossFn = void(float* out, const float* first, const float* second);
using NormaliseFn = void(float* out, const float* source);

}  // namespace

// 0x00754290, 338 bytes. thiscall, `ret 0xC`.
long double NFS_THISCALL HeliSheetCoordinate_GetElevation(void* self,
                                                    const float* point,
                                                    float* normal_out,
                                                    unsigned char* covered_out) {
    auto* const heli_sheet_coordinate = static_cast<::nfs::math::HeliSheetCoordinate*>(self);
    float* const cached = Floats(self, 0x10u);

    bool standing = false;
    if (heli_sheet_coordinate->field_4 != 0u) {
        standing = ::nfs::Named<::nfs::math::PointInsideWideRingFn>(&::nfs::math::PointInsideWideRing)(point, cached, 3) != 0u;
    }
    if (!standing) {
        // 0x007542BB.
        void* const found = ::nfs::Named<LookUpFn>(&::nfs::math::HeliSheetManager_FindHeliPoly)(
            reinterpret_cast<void*>(NFS_AT(helicopterPolygonRing)), point);
        if (found == nullptr) {
            heli_sheet_coordinate->field_4 = 0u;
            if (covered_out != nullptr) {
                *covered_out = 0u;
            }
            return heli_sheet_coordinate->field_0;
        }
        heli_sheet_coordinate->field_4 = 1u;
        ::nfs::CodeAt<UnpackFn>(0x0073d1b0u)(found, cached);
    }

    // 0x007542F1.
    float first[3];
    first[0] = Narrow(Wide(heli_sheet_coordinate->field_30) - cached[0]);
    first[1] = Narrow(Wide(heli_sheet_coordinate->field_34) - cached[1]);
    first[2] = Narrow(Wide(heli_sheet_coordinate->field_38) - cached[2]);

    float second[3];
    second[0] = Narrow(Wide(heli_sheet_coordinate->field_20) - cached[0]);
    second[1] = Narrow(Wide(heli_sheet_coordinate->field_24) - cached[1]);
    second[2] = Narrow(Wide(heli_sheet_coordinate->field_28) - cached[2]);

    float crossed[3];
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(crossed, second, first);

    float carried[3];
    carried[0] = crossed[0];
    carried[1] = crossed[1];
    carried[2] = crossed[2];

    float normal[3];
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(normal, carried);

    // 0x0075437A.
    const long double over_point = Wide(normal[1]) * point[1] +
                                   Wide(normal[0]) * point[0];
    const long double over_cached =
        (Wide(normal[2]) * cached[2] + Wide(normal[1]) * cached[1]) +
        Wide(normal[0]) * cached[0];
    const long double height =
        (over_point - over_cached) * (Wide(-1.0f) / normal[2]);

    if (covered_out != nullptr) {
        *covered_out = 1u;
    }
    heli_sheet_coordinate->field_0 = Narrow(height);
    if (normal_out != nullptr) {
        normal_out[0] = normal[0];
        normal_out[1] = normal[1];
        normal_out[2] = normal[2];
    }
    return height;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00754290, nfs::math::HeliSheetCoordinate_GetElevation);
NFS_DIAGNOSTIC_CODE(0x00754290, nfs::math::HeliSheetCoordinate_GetElevation);
