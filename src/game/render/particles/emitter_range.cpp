#include "game/render/scene/scene_view_layout.h"
#include "game/render/particles/emittersystem.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Whether a point stands close enough to one of the object's two slots -- and,
// when asked, whether it stands in front of it as well.
//
// 0x00504000 is reached from five places: the two forwarders at 0x00504120 and
// 0x00504160 (file/chunkbindings.cpp), 0x0050AF90
// (render/emittergroupupdate.cpp), 0x0050CFF0 (attrib/emittergroups.cpp) and
// 0x00508C30. thiscall, four stack arguments, `ret 0x10`, and the answer is a
// byte in al.
//
// The object carries two parallel arrays of four words each: the places at
// +0x320 and the directions at +0x340. How many of them count is not a field
// but a global -- 0x00982B3C, read through 0x006BF530 -- and the rule is the
// one written here: two when that word is exactly 3, one otherwise. Nothing
// else in the body depends on it.
//
// The third argument decides which of the two questions is asked, and the two
// are separate skeletons in the original rather than one with a flag:
//
//   zero      is the point within `reach` of any place;
//   anything  is the point within `reach` of a place AND does the unit vector
//   else      from that place to the point read more than `fraction` against
//             that place's direction.
//
// Both comparisons are strict and both send an incomparable pair to "no",
// which is what C++ does with `<` and `>` unaided:
//
//   `test ah,0x5` with `jnp` at 0x00504048 -- the parity of C0 and C2 puts
//   "greater", "equal" and "unordered" on one branch and the jump is the other
//   one, so the jump is taken exactly on "less". Plain `distance < reach`.
//
//   `test ah,0x41` with `jne` at 0x005040DF -- C3 and C0 are both clear only
//   on "greater", and every other outcome, incomparable included, has one of
//   them set. Plain `total > fraction`.
//
// The rounding is the original's, read one `fstp` at a time rather than
// assigned to the body:
//
//   0x00504098  the third difference goes down as four bytes and is read back;
//   0x005040A4  so does the reciprocal;
//   0x005040AE  so does the first component of the unit vector.
//
// The other two components are never stored: `fld [esp+0x14]; fmul st,st(1)`
// at 0x005040B2 and `fld [esp+0x28]; fmul [esp+0x14]` at 0x005040BC leave them
// on the register stack at full width, and the dot product is taken there.

namespace nfs::render {
namespace {

inline long double Wide(float value) { return value; }

float Constant(unsigned address) { return *reinterpret_cast<float*>(address); }

// 0x0045F340 -- math::Distance3, cdecl, two words, bare `ret`. It ends on
// `fsqrt` and hands the answer over at the register stack's own width; ours,
// so CodeAt rather than OriginalAt.
using DistanceFn = long double(const float* a, const float* b);

constexpr unsigned kDistance = 0x0045f340u;
constexpr auto kOne = NFS_DATA_LOCATION(sharedUnitAndBaseInterface);  // 1.0f in .rdata


}  // namespace

// 0x00504000.
unsigned char EmitterSystem::IsWithinRange(const float* point, float reach,
                                          unsigned mode, float fraction) const {
    const auto* const storage = reinterpret_cast<const unsigned char*>(this);
    const int slots =
        ::nfs::render::SceneViewLayout::RequestedCameraMode() == 3u ? 2 : 1;

    if (mode == 0) {
        for (int index = 0; index < slots; ++index) {
            const float* const place =
                reinterpret_cast<const float*>(storage + offsetof(EmitterSystem, field_320) + index * 0x10u);
            if (::nfs::CodeAt<DistanceFn>(kDistance)(point, place) < reach) {
                return 1;
            }
        }
        return 0;
    }

    for (int index = 0; index < slots; ++index) {
        const float* const place = reinterpret_cast<const float*>(storage + offsetof(EmitterSystem, field_320) + index * 0x10u);
        const float* const direction = reinterpret_cast<const float*>(storage + offsetof(EmitterSystem, field_340) + index * 0x10u);

        const long double distance =
            ::nfs::CodeAt<DistanceFn>(kDistance)(point, place);
        if (!(distance < reach)) {
            continue;
        }

        const long double across = Wide(point[0]) - place[0];
        const long double along = Wide(point[1]) - place[1];

        volatile float heightSlot =
            static_cast<float>(Wide(point[2]) - place[2]);
        const float height = heightSlot;

        volatile float inverseSlot =
            static_cast<float>(Wide(Constant(NFS_LOCATION_ADDRESS(kOne))) / distance);
        const float inverse = inverseSlot;

        volatile float unitAcrossSlot = static_cast<float>(across * inverse);
        const float unitAcross = unitAcrossSlot;

        const long double unitAlong = Wide(inverse) * along;
        const long double unitHeight = Wide(height) * inverse;

        const long double total =
            (Wide(unitAcross) * direction[0] + unitAlong * direction[1]) +
            unitHeight * direction[2];
        if (total > fraction) {
            return 1;
        }
    }
    return 0;
}

// 0x00504000: thiscall, four stack words, AL result, RET16.
unsigned char NFS_THISCALL EmitterSystem_IsCloseEnough(void* self,
        const float* point, float reach, unsigned mode, float fraction) {
    return static_cast<EmitterSystem*>(self)->IsWithinRange(
        point, reach, mode, fraction);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00504000, nfs::render::EmitterSystem_IsCloseEnough);
NFS_DIAGNOSTIC_CODE(0x00504000, nfs::render::EmitterSystem_IsCloseEnough);
