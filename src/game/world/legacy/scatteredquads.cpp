#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/render/scene/frame_matrices.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void CrossIntoFirst(float* result, const float* left, const float* right);
void NFS_THISCALL PlaceScatteredPoint_74a490(void* self, void* table);
void NormalisePlanar(float* result, const float* source);
void NormaliseThree(float* result, const float* source);
void* eMulVector3(void* result, const void* matrix, const void* vector);
}  // namespace nfs::math
namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void* self, const float* point, int kind, void* cursor);
}  // namespace nfs::world



// The per-frame pass over the scattered points that 0x00758100
// (world/framelevels.cpp) steps: each point either becomes a camera-facing
// quad handed to the renderer or, once it has left the height band, is put
// back somewhere new by 0x0074A490 (math/placescatteredpoint.cpp).

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// Every `fstp DWORD` of the original: the value leaves the register stack
// rounded to a float, and later reads see the rounded value.
inline float Round(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}


}  // namespace

// 0x0074A5D0, 1356 bytes. Thiscall with no stack arguments, bare `ret`;
// the only caller is 0x00758100. The frame is aligned to sixteen
// (`and esp,-16`), which only places the original's own locals.
//
// Blocks of the original:
//   0x0074A5D0-0x0074A5F0  nothing unless the zone at +0x244 has its
//                          short at +0x40 at most five.
//   0x0074A5F2-0x0074A67E  the count, +0x28C times 200.0 (0x008970CC)
//                          truncated by _ftol; the leader vector at
//                          [[+0x288]+0x40]+0x50; the matrix at +0x3610
//                          copied (0x00444FE0) with its last row made
//                          (0,0,0,1) and +0x270 put through it (0x006BD940,
//                          sixteen bytes out).
//   0x0074A67E-0x0074A70F  the zone's centre (+0x20..+0x2C halved with
//                          0x008933D4), the midpoint of +0x3830/+0x3840,
//                          the planar direction between them normalised in
//                          place (0x0045F3C0) and published at +0x250,
//                          +0x254 with +0x258 cleared.
//   0x0074A70F-0x0074A789  a point five (0x008B2F84) along that direction
//                          past the midpoint, looked up as a zone of kind
//                          3 (0x00727480 on 0x009AA540); a zone other than
//                          +0x244 ends the pass.
//   0x0074A7B0-0x0074A8AE  per point: entries (+0x29C + j) and (+0x298 +
//                          j) of the sixteen byte table, j = 0x388 + 2i;
//                          the new position is the old one plus the moved
//                          vector plus +0x33F8 times +0x3480.. plus the
//                          jitter row i % 10 at +0x36C8.
//   0x0074A8A3-0x0074A8C3  inside the band [+0x3868, +0x3838] (see the
//                          map: `0x5`+`jnp` is <, `0x41`+`je` is >; an
//                          unordered height stays inside).
//   0x0074A8C9-0x0074AADC  the quad at +0x34D0 around the new position:
//                          the trail normalised (0x0045F490), crossed with
//                          the leader (0x0045F7C0), both scaled, and the
//                          four corners handed to 0x006BE750 (stdcall,
//                          five words).
//   0x0074AADE-0x0074AAE5  outside the band: 0x0074A490 on the point's
//                          own 0x20 byte record at +0x3880 + 0x20i.
//
// Values the original keeps on the register stack stay long double here;
// every `fst`/`fstp DWORD` is a Round. The copies into +0x250/+0x254 and
// into the table are integer moves of such rounded values.
void NFS_THISCALL Render_74a5d0(void* self) {
    if (At<short>(At<void*>(self, 0x244), 0x40) > 5) {
        return;
    }

    const int count = ::nfs::math::IntegerConversion::ToInt32(Wide(At<float>(self, 0x28c)) *
                                          NFS_OBJ(sharedNumeric200));
    const float* const leader = reinterpret_cast<const float*>(
        At<unsigned char*>(At<void*>(self, 0x288), 0x40) + 0x50);

    using CopyMatrixFn = void(void*, const void*);
    using TransformFn = void*(void*, const void*, const void*);
    using NormaliseFn = void(float*, const float*);
    using FindZoneFn =
        void* NFS_THISCALL(void*, const float*, int, void*);
    using CrossFn = void(float*, const float*, const float*);
    using DrawFn = void* NFS_STDCALL(void*, unsigned, void*, unsigned,
                                     unsigned);
    using ReplaceFn = void NFS_THISCALL(void*, void*);

    // 0x0074A611-0x0074A679.
    float matrix[16];
    ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(matrix, &At<float>(self, 0x3610));
    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
    float moved[4];
    ::nfs::Named<TransformFn>(&::nfs::math::eMulVector3)(moved, matrix,
                                            &At<float>(self, 0x270));

    // 0x0074A67E-0x0074A6F2.
    const long double half = NFS_OBJ(sharedGeneralHalf);
    void* const zone = At<void*>(self, 0x244);
    float direction[2];
    direction[0] =
        Round((Wide(At<float>(zone, 0x20)) + At<float>(zone, 0x28)) * half);
    direction[1] =
        Round((Wide(At<float>(zone, 0x2c)) + At<float>(zone, 0x24)) * half);
    const float farX = Round(
        (Wide(At<float>(self, 0x3840)) + At<float>(self, 0x3830)) * half);
    const float farY = Round(
        (Wide(At<float>(self, 0x3844)) + At<float>(self, 0x3834)) * half);
    direction[0] = Round(Wide(farX) - direction[0]);
    direction[1] = Round(Wide(farY) - direction[1]);
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormalisePlanar)(direction, direction);

    // 0x0074A6F7-0x0074A76A.
    const long double reach = NFS_OBJ(rdata_008B2F84, .field_00);
    At<float>(self, 0x250) = direction[0];
    float point[2];
    point[0] = Round(Wide(direction[0]) * reach);
    point[1] = Round(Wide(direction[1]) * reach);
    At<float>(self, 0x254) = direction[1];
    ::nfs::StoreWord(self, 0x258, 0u);
    point[0] = Round(Wide(point[0]) + farX);
    point[1] = Round(Wide(point[1]) + farY);
    void* const found = ::nfs::Named<FindZoneFn>(&::nfs::world::TrackPathManager_FindZone)(
        &::nfs::world::TrackPathManager::Get(), point, 3, nullptr);
    if (found != nullptr && found != At<void*>(self, 0x244)) {
        return;
    }

    unsigned char* record = &At<unsigned char>(self, 0x3880);
    unsigned step = 0x388u;
    for (unsigned index = 0; static_cast<int>(index) < count;
         ++index, step += 2u, record += 0x20) {
        // 0x0074A7B0-0x0074A8A0.
        float* const last = &At<float>(
            self, (At<unsigned>(self, 0x29c) + step) << 4);
        float* const next = &At<float>(
            self, (At<unsigned>(self, 0x298) + step) << 4);
        const long double scale = At<float>(self, 0x33f8);
        const long double scaledX = scale * At<float>(self, 0x3480);
        const float scaledY = Round(scale * At<float>(self, 0x3484));
        const float scaledZ = Round(scale * At<float>(self, 0x3488));
        const float* const jitter =
            &At<float>(self, 0x36c8 + ((index % 10u) << 4));
        const long double jitterX = scaledX + jitter[0];
        const long double jitterY = Wide(scaledY) + jitter[1];
        const float jitterZ = Round(Wide(scaledZ) + jitter[2]);
        const long double carriedX = Wide(moved[0]) + last[0];
        const float carriedY = Round(Wide(moved[1]) + last[1]);
        const float carriedZ = Round(Wide(moved[2]) + last[2]);
        const float x = Round(carriedX + jitterX);
        next[0] = x;
        const float y = Round(Wide(carriedY) + jitterY);
        next[1] = y;
        const float z = Round(Wide(carriedZ) + jitterZ);
        next[2] = z;

        if (z < At<float>(self, 0x3868) || z > At<float>(self, 0x3838)) {
            // 0x0074AADE-0x0074AAE5.
            ::nfs::Named<ReplaceFn>(&::nfs::math::PlaceScatteredPoint_74a490)(self, record);
            continue;
        }

        // 0x0074A8C9-0x0074A91D: the trail from the new position back to
        // the old one, and the side across it.
        float trail[3];
        trail[0] = Round(Wide(last[0]) - x);
        trail[1] = Round(Wide(last[1]) - y);
        trail[2] = Round(Wide(last[2]) - z);
        ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(trail, trail);
        float side[3];
        ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(side, leader, trail);

        // 0x0074A91D-0x0074A972.
        const long double width =
            Wide(At<float>(self, 0x3420)) + At<float>(self, 0x3420);
        side[0] = Round(Wide(side[0]) * width);
        side[1] = Round(Wide(side[1]) * width);
        side[2] = Round(Wide(side[2]) * width);
        const long double length =
            Wide(At<float>(self, 0x3690)) + At<float>(self, 0x3424);
        trail[0] = Round(Wide(trail[0]) * length);
        trail[1] = Round(Wide(trail[1]) * length);
        trail[2] = Round(Wide(trail[2]) * length);

        // 0x0074A974-0x0074A9CE: corner 0, next minus (trail + side); the
        // third sum is taken at full width.
        float* const quad = &At<float>(self, 0x34d0);
        const long double sumX = Wide(trail[0]) + side[0];
        const float sumXr = Round(sumX);
        const long double sumY = Wide(side[1]) + trail[1];
        const float sumYr = Round(sumY);
        const long double sumZ = Wide(side[2]) + trail[2];
        const float sumZr = Round(sumZ);
        {
            const long double cornerX = Wide(next[0]) - sumXr;
            const long double cornerY = Wide(next[1]) - sumYr;
            quad[2] = Round(Wide(next[2]) - sumZ);
            quad[0] = Round(cornerX);
            quad[1] = Round(cornerY);
        }

        // 0x0074A9D0-0x0074AA2E: corner 1, next plus (side - trail).
        {
            const long double differenceX = Wide(side[0]) - trail[0];
            const float differenceY = Round(Wide(side[1]) - trail[1]);
            const float differenceZ = Round(Wide(side[2]) - trail[2]);
            const long double cornerX = differenceX + next[0];
            const long double cornerY = Wide(differenceY) + next[1];
            quad[6] = Round(Wide(differenceZ) + next[2]);
            quad[4] = Round(cornerX);
            quad[5] = Round(cornerY);
        }

        // 0x0074AA31-0x0074AA83: corner 3, next plus (trail - side).
        {
            const long double differenceX = Wide(trail[0]) - side[0];
            const float differenceY = Round(Wide(trail[1]) - side[1]);
            const float differenceZ = Round(Wide(trail[2]) - side[2]);
            const long double cornerX = differenceX + next[0];
            const long double cornerY = Wide(differenceY) + next[1];
            quad[14] = Round(Wide(differenceZ) + next[2]);
            quad[12] = Round(cornerX);
            quad[13] = Round(cornerY);
        }

        // 0x0074AA86-0x0074AAC6: corner 2, next plus the rounded sums.
        {
            const long double cornerX = Wide(sumXr) + next[0];
            const long double cornerY = Wide(sumYr) + next[1];
            quad[10] = Round(Wide(sumZr) + next[2]);
            quad[8] = Round(cornerX);
            quad[9] = Round(cornerY);
        }

        // 0x0074AAC9-0x0074AAD7. The original loads [+0x288] into ecx
        // first; 0x006BE750 is stdcall and overwrites ecx unread.
        ::nfs::CodeAt<DrawFn>(0x006be750u)(
            quad, At<unsigned>(self, 0x3404),
            ::nfs::render::DefaultWorldTransform(), 0u, 0x3f000000u);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0074a5d0, nfs::world::Render_74a5d0);
NFS_DIAGNOSTIC_CODE(0x0074a5d0, nfs::world::Render_74a5d0);
