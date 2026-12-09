#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/array/element_lifetime.h"
#include "game/world/triggers/tunnel_zone_cache.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/math/vectors/spanvector.h"
#include "game/world/scenery/screen_effect_views.h"
// 0x0072AAC0 -- the tunnel screen effect of one view: find the track zone the
// camera stands in, and when it is a tunnel zone ahead of the view, lay a quad
// of twelve floats along the nearest segment of the zone and post it to the
// screen-effect table at view+0x64 (and to the rain curtain at view+0x68);
// otherwise post the fading copy of last frame's quad. Called twice from
// 0x00504C50, once per view (0x00919650, 0x009196C0).
//
// The frame of the original is kept as one block, every slot at its offset
// from esp after the three register pushes (0x0072AAE1..0x0072AAF6): the slots
// handed to callees are reused for a second purpose there (+0x18 holds the
// view, then the probe point of the segment search, then the ground height;
// +0x10 the zone cache slot, then the normal; +0xA0 the region point, then a
// collision manager {0, 3}), and each callee writes exactly where it wrote
// there. The original aligns its frame to 16 (`and esp,0xFFFFFFF0` at
// 0x0072AAC3), and so does the block here.
//
// The SEH frame (handler 0x0088053E) only unwinds the function-local static
// built at 0x0072AB73; no path destroys anything.
//
// Per-view state lives in four tables indexed by (view+0x4 != 1): the cached
// zone at 0x009A3A24, the cached region at 0x009AE328, the last quad at
// 0x009AE2C8 (twelve floats a view), and the last camera position at
// 0x009AE330 (the local static, sixteen bytes a view).

#include "core/field.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL StoreFourPointsAndSpan(void* self, unsigned firstX, unsigned firstY, unsigned firstZ, unsigned secondX, unsigned secondY, unsigned secondZ, unsigned thirdX, unsigned thirdY, unsigned thirdZ, unsigned fourthX, unsigned fourthY, unsigned fourthZ);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



namespace nfs::world {

namespace detail {
constinit TunnelZoneCache tunnelZoneCache{};
}

namespace {

struct TunnelEffectViewCache {
    float quads[2][12];
    void* regions[2];
};
static_assert(offsetof(TunnelEffectViewCache, quads[1]) == 0x30);
static_assert(offsetof(TunnelEffectViewCache, regions[0]) == 0x60);
static_assert(offsetof(TunnelEffectViewCache, regions[1]) == 0x64);
static_assert(sizeof(TunnelEffectViewCache) == 0x68);

constinit TunnelEffectViewCache tunnelEffectViewCache{};

TunnelEffectViewCache& TunnelViewCache() {
    return tunnelEffectViewCache;
}

struct TunnelCameraPosition {
    unsigned rawX;
    float y;
    float z;
    unsigned unused;
};
static_assert(sizeof(TunnelCameraPosition) == 0x10);
static_assert(offsetof(TunnelCameraPosition, y) == 4);
static_assert(offsetof(TunnelCameraPosition, z) == 8);

constexpr unsigned kTunnelCameraPositionCount = 2;
using TunnelCameraPositions = TunnelCameraPosition[kTunnelCameraPositionCount];

struct TunnelCameraPositionCache {
    TunnelCameraPositions positions;
    unsigned initializationFlags;
};
static_assert(offsetof(TunnelCameraPositionCache, positions[1]) == 0x10);
static_assert(offsetof(TunnelCameraPositionCache, initializationFlags) == 0x20);
static_assert(sizeof(TunnelCameraPositionCache) == 0x24);

alignas(16) constinit TunnelCameraPositionCache tunnelCameraPositionCache{};

TunnelCameraPositions& CameraPositions() {
    return tunnelCameraPositionCache.positions;
}

unsigned& CameraPositionInitializationFlags() {
    return tunnelCameraPositionCache.initializationFlags;
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline unsigned LoadWord72aac0(const unsigned char* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, base + offset, sizeof value);
    return value;
}

inline float LoadFloat72aac0(const unsigned char* base, unsigned offset) {
    float value;
    __builtin_memcpy(&value, base + offset, sizeof value);
    return value;
}

inline void StoreFloat72aac0(unsigned char* base, unsigned offset,
                             float value) {
    __builtin_memcpy(base + offset, &value, sizeof value);
}

// Every `fst`/`fstp DWORD` of the original is a rounding to float.
inline float Narrow72aac0(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline long double Wide72aac0(float value) {
    return static_cast<long double>(value);
}

// The owner's slot 0x10 -- thiscall, no stack word (nothing is pushed before
// `call [edx+0x10]` at 0x0072AB24); answers the view record.
using View72aac0Fn = void* NFS_THISCALL(void* owner);

// 0x00404DB0 -- the array constructor iterator: stdcall, `ret 0x10`.

// 0x004601B0 -- is the point inside the polygon: cdecl, three words, bare
// `ret`; the answer is read as a byte (`test al,al` at 0x0072ABAA).
using InPolygon72aac0Fn = unsigned char(const void* point, const void* corners,
                                        int count);

// 0x00727480 -- the zone of a kind at a point, from the path manager at
// 0x009AA540: thiscall, `ret 0xC`.
using FindZone72aac0Fn = void* NFS_THISCALL(void* manager, const void* point,
                                            int kind, void* after);

// 0x0072A760 -- the region nearest the view: cdecl, three words, bare `ret`.
using Region72aac0Fn = void*(void* view, void* point, void* slot);

// 0x00723330 -- the segment of the zone next to a point: thiscall, `ret 0xC`;
// the answer is on the x87 stack and is compared twice at full width.
using Segment72aac0Fn = long double NFS_THISCALL(void* zone, const void* point,
                                                 void* first, void* second);

// 0x00789870 -- the ground height under a point: stdcall, `ret 0xC`; the ecx
// the original loads (+0xA0, a manager {0, 3}) is not read by it, and its byte
// answer is not read here.


// 0x0045F3C0 -- normalise a two-float vector: cdecl, two words.
using Normalise72aac0Fn = void(void* out, const void* in);

// 0x00749FB0 -- the rain curtain between four corners: thiscall, twelve words
// by value, `ret 0x30`.
using Curtain72aac0Fn = void NFS_THISCALL(void* rain, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned, unsigned, unsigned,
                                          unsigned);

// 0x004102F0 -- three-float difference `*this - *right` into `out`:
// thiscall, `ret 8`.
using Difference72aac0Fn = void* NFS_THISCALL(const void* left, void* out,
                                              const void* right);

// 0x00470080 -- three-float scale `*this * factor` into `out`: thiscall,
// `ret 8`; answers `out`, and the caller reads through the answer.
using Scale72aac0Fn = const float* NFS_THISCALL(const void* self, void* out,
                                                float factor);

}  // namespace

// 0x0072AAC0, 1644 bytes. cdecl, one stack word (the view), bare `ret`, no
// answer read by its caller.
void AddTunnelEffect_72aac0(void* view) {
    // 0x0072AAE6..0x0072AB2D
    // Keep the selected view opaque so the table accesses stay indexed.
    const unsigned index = ::nfs::Opaque(At<int>(view, 0x4) != 1 ? 1u : 0u);
    if (At<unsigned char>(view, 0x8) == 0) {
        return;
    }
    const unsigned node = At<unsigned>(view, 0x44);
    if (node == reinterpret_cast<unsigned>(view) + 0x44u || node == 0u ||
        node - 4u == 0u) {
        return;
    }
    void* const owner = reinterpret_cast<void*>(node - 4u);

    alignas(16) unsigned char f[0xc0];

    void* const record = Slot<View72aac0Fn>(owner, 0x10)(owner);
    ::nfs::StoreWord(f, 0x18, reinterpret_cast<unsigned>(record));
    if (record == nullptr) {
        return;
    }

    // 0x0072AB33..0x0072AB4C: the camera at view+0x40; its position at +0x40,
    // its offset at +0x50. The first word of the position is copied as a word
    // and the second through the coprocessor.
    unsigned char* const camera = At<unsigned char*>(view, 0x40);
    unsigned char* const position = camera + 0x40;
    unsigned char* const offset = camera + 0x50;
    const unsigned positionX = At<unsigned>(camera, 0x40);
    StoreFloat72aac0(f, 0x4c, Narrow72aac0(Wide72aac0(At<float>(camera, 0x44))));
    ::nfs::StoreWord(f, 0x48, positionX);

    // 0x0072AB47..0x0072AB78 -- the local static: two positions of 16 bytes.
    auto& positionFlags = CameraPositionInitializationFlags();
    if ((*reinterpret_cast<const unsigned char*>(&positionFlags) & 1u) == 0u) {
        positionFlags |= 1u;
        ::nfs::array::ForEachStridedElement(
            CameraPositions(), sizeof(TunnelCameraPosition), kTunnelCameraPositionCount,
            ::nfs::math::DefaultConstructVector3Element);
    }

    // 0x0072AB83..0x0072ABCD -- the cached zone, if the camera is still in it,
    // else a fresh search.
    void** const zoneSlot = ::nfs::Opaque(TunnelZoneCache::Get().zones) + index;
    void* zone;
    void* const cached = *zoneSlot;
    if (cached != nullptr &&
        ::nfs::CodeAt<InPolygon72aac0Fn>(0x004601b0u)(
            f + 0x48, static_cast<unsigned char*>(cached) + 0x44,
            static_cast<int>(At<short>(cached, 0x40))) != 0) {
        zone = *zoneSlot;
    } else {
        zone = ::nfs::CodeAt<FindZone72aac0Fn>(0x00727480u)(
            &::nfs::world::TrackPathManager::Get(), f + 0x48, 3, nullptr);
    }

    // 0x0072ABD1..0x0072ABE8 -- mask 0x41 and `jne`: on only when the zone's
    // +0x14 is ordered-greater than the view record's +0x28.
    if (zone != nullptr &&
        Wide72aac0(At<float>(zone, 0x14)) > Wide72aac0(At<float>(record, 0x28))) {
        // 0x0072ABEE..0x0072AC0E -- remember the camera position.
        volatile auto& last = CameraPositions()[index];
        const unsigned lastX = At<unsigned>(position, 0x0);
        last.y = Narrow72aac0(Wide72aac0(At<float>(position, 0x4)));
        last.rawX = lastX;
        last.z = Narrow72aac0(Wide72aac0(At<float>(position, 0x8)));

        void* const region = ::nfs::CodeAt<Region72aac0Fn>(0x0072a760u)(
            view, f + 0xa0, f + 0x18);
        if (region == nullptr) {
            return;
        }

        // 0x0072AC2D..0x0072AC56 -- the segment next to the region point.
        ::nfs::StoreWord(f, 0x18, LoadWord72aac0(f, 0xa0));
        ::nfs::StoreWord(f, 0x1c, LoadWord72aac0(f, 0xa4));
        const long double along = ::nfs::CodeAt<Segment72aac0Fn>(0x00723330u)(
            zone, f + 0x18, f + 0x30, f + 0x40);

        // 0x0072AC5B..0x0072AC7B -- mask 0x44 and `jnp` leaves on "equal" to
        // -1 only; mask 0x5 and `jp` leaves unless ordered-less than 40.
        if (along == Wide72aac0(NFS_OBJ(earlySharedFloatNegativeOne))) {
            return;
        }
        if (!(along < Wide72aac0(NFS_OBJ(rdata_00891184, .field_00)))) {
            return;
        }

        // 0x0072AC81..0x0072ACCD -- the ground under the region point, in the
        // collision frame (-y, z, x).
        StoreFloat72aac0(f, 0x20,
                         Narrow72aac0(-Wide72aac0(LoadFloat72aac0(f, 0xa4))));
        ::nfs::StoreWord(f, 0x24, LoadWord72aac0(f, 0xa8));
        ::nfs::StoreWord(f, 0x28, LoadWord72aac0(f, 0xa0));
        ::nfs::StoreWord(f, 0xa0, 0u);
        ::nfs::StoreWord(f, 0xa4, 3u);
        ::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(f + 0x20), reinterpret_cast<float*>(f + 0x18), nullptr);

        // 0x0072ACD2..0x0072ADEE -- the quad: the two segment ends at +0x30
        // and +0x40, at the ground height and ten above it, moved by the
        // camera offset. Each corner goes both into the effect record and
        // into this view's row of 0x009AE2C8.
        float* const quad = TunnelViewCache().quads[index];
        const long double raise = Wide72aac0(NFS_OBJ(data_009031F0));
        float corner;

        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x30)) +
                              Wide72aac0(At<float>(offset, 0x0)));
        StoreFloat72aac0(f, 0x6c, corner);
        quad[0] = corner;
        ::nfs::StoreWord(f, 0x50, 0x43000000u);
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x34)) +
                              Wide72aac0(At<float>(offset, 0x4)));
        ::nfs::StoreWord(f, 0x54, 0x43000000u);
        ::nfs::StoreWord(f, 0x58, 0x43000000u);
        ::nfs::StoreWord(f, 0x5c, 0x43000000u);
        ::nfs::StoreWord(f, 0x9c, 0u);
        StoreFloat72aac0(f, 0x70, corner);
        quad[1] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x18)) +
                              Wide72aac0(At<float>(offset, 0x8)));
        StoreFloat72aac0(f, 0x74, corner);
        quad[2] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x40)) +
                              Wide72aac0(At<float>(offset, 0x0)));
        StoreFloat72aac0(f, 0x78, corner);
        quad[3] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x44)) +
                              Wide72aac0(At<float>(offset, 0x4)));
        StoreFloat72aac0(f, 0x7c, corner);
        quad[4] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x18)) +
                              Wide72aac0(At<float>(offset, 0x8)));
        StoreFloat72aac0(f, 0x80, corner);
        quad[5] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x30)) +
                              Wide72aac0(At<float>(offset, 0x0)));
        StoreFloat72aac0(f, 0x84, corner);
        quad[6] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x34)) +
                              Wide72aac0(At<float>(offset, 0x4)));
        StoreFloat72aac0(f, 0x88, corner);
        quad[7] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x18)) + raise +
                              Wide72aac0(At<float>(offset, 0x8)));
        StoreFloat72aac0(f, 0x8c, corner);
        quad[8] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x40)) +
                              Wide72aac0(At<float>(offset, 0x0)));
        StoreFloat72aac0(f, 0x90, corner);
        quad[9] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x44)) +
                              Wide72aac0(At<float>(offset, 0x4)));
        StoreFloat72aac0(f, 0x94, corner);
        quad[10] = corner;
        corner = Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x18)) +
                              Wide72aac0(NFS_OBJ(data_009031F0)) +
                              Wide72aac0(At<float>(offset, 0x8)));
        StoreFloat72aac0(f, 0x98, corner);
        quad[11] = corner;

        // 0x0072ADF4..0x0072AE1E -- a new region or a new zone restarts the
        // fade at +0x148 of the effect table.
        void** const regionSlot = ::nfs::Opaque(&TunnelViewCache().regions[0]) + index;
        if (*regionSlot != region) {
            ::nfs::StoreWord(At<unsigned char*>(view, 0x64), 0x148, 0u);
        }
        *regionSlot = region;
        if (*zoneSlot != zone) {
            ::nfs::StoreWord(At<unsigned char*>(view, 0x64), 0x148, 0u);
        }
        *zoneSlot = zone;

        // 0x0072AE1A..0x0072AE56 -- camera to the first end at +0x38, and the
        // normal of the segment at +0x10, normalised in place.
        StoreFloat72aac0(f, 0x38,
                         Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x30)) -
                                      Wide72aac0(LoadFloat72aac0(f, 0x48))));
        StoreFloat72aac0(f, 0x3c,
                         Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x34)) -
                                      Wide72aac0(LoadFloat72aac0(f, 0x4c))));
        StoreFloat72aac0(f, 0x10,
                         Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x44)) -
                                      Wide72aac0(LoadFloat72aac0(f, 0x34))));
        StoreFloat72aac0(f, 0x14,
                         Narrow72aac0(-(Wide72aac0(LoadFloat72aac0(f, 0x40)) -
                                        Wide72aac0(LoadFloat72aac0(f, 0x30)))));
        ::nfs::CodeAt<Normalise72aac0Fn>(0x0045f3c0u)(f + 0x10, f + 0x10);

        // 0x0072AE5B..0x0072AEB3 -- the strength: |dot| of the two, at full
        // width. Mask 0x5 and `jp`: under 17 it scales the fade, else the fade
        // climbs by 0.04 while ordered-less than 1, and holds 1 after.
        unsigned char* const table = At<unsigned char*>(view, 0x64);
        long double dot = Wide72aac0(LoadFloat72aac0(f, 0x38)) *
                              Wide72aac0(LoadFloat72aac0(f, 0x10)) +
                          Wide72aac0(LoadFloat72aac0(f, 0x14)) *
                              Wide72aac0(LoadFloat72aac0(f, 0x3c));
        dot = __builtin_fabsl(dot);
        long double strength;
        if (dot < Wide72aac0(NFS_OBJ(rdata_008B2800, .field_00))) {
            strength = dot * Wide72aac0(NFS_OBJ(sharedFloat0p05882353)) *
                       Wide72aac0(At<float>(table, 0x148));
        } else if (Wide72aac0(At<float>(table, 0x148)) <
                   Wide72aac0(NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
            strength = Wide72aac0(NFS_OBJ(data_009031E0, .field_00)) +
                       Wide72aac0(At<float>(table, 0x148));
        } else {
            strength = Wide72aac0(NFS_OBJ(sharedUnitAndBaseInterface, .unity));
        }
        const float level = Narrow72aac0(strength);
        StoreFloat72aac0(f, 0x68, level);
        StoreFloat72aac0(f, 0x60, level);
        ::nfs::world::SubmitScreenEffect(reinterpret_cast<ScreenEffectFrame*>(table), 3u,
            reinterpret_cast<const float*>(f + 0x50), 1u, 0u);

        // 0x0072AED1..0x0072AF57 -- the rain curtain, when it is falling
        // (mask 0x41, `jne`: ordered-greater than zero), between the corners
        // in the order third, fourth, first, second.
        void* const rain = At<void*>(view, 0x68);
        if (rain == nullptr) {
            return;
        }
        if (!(Wide72aac0(At<float>(rain, 0x28c)) >
              Wide72aac0(NFS_OBJ(sharedFloatZero)))) {
            return;
        }
        void* const curtain = At<void*>(view, 0x68);
        ::nfs::StoreWord(curtain, 0x280, 3u);
        ::nfs::Named<Curtain72aac0Fn>(&::nfs::math::StoreFourPointsAndSpan)(
            curtain, LoadWord72aac0(f, 0x84), LoadWord72aac0(f, 0x88),
            LoadWord72aac0(f, 0x8c), LoadWord72aac0(f, 0x90),
            LoadWord72aac0(f, 0x94), LoadWord72aac0(f, 0x98),
            LoadWord72aac0(f, 0x6c), LoadWord72aac0(f, 0x70),
            LoadWord72aac0(f, 0x74), LoadWord72aac0(f, 0x78),
            LoadWord72aac0(f, 0x7c), LoadWord72aac0(f, 0x80));
        return;
    }

    // 0x0072AF71..0x0072B0FB -- out of the tunnel: last frame's quad, moved by
    // how far the camera went, fading by 0.02 while +0x140 is ordered-greater
    // than zero.
    unsigned char* const table = At<unsigned char*>(view, 0x64);
    if (!(Wide72aac0(At<float>(table, 0x140)) >
          Wide72aac0(NFS_OBJ(sharedFloatZero)))) {
        return;
    }
    const float level =
        Narrow72aac0(Wide72aac0(At<float>(table, 0x140)) -
                     Wide72aac0(NFS_OBJ(data_009031DC)));
    StoreFloat72aac0(f, 0x60, level);
    StoreFloat72aac0(f, 0x68, level);
    ::nfs::StoreWord(f, 0x50, 0x43000000u);
    ::nfs::StoreWord(f, 0x54, 0x43000000u);
    ::nfs::StoreWord(f, 0x58, 0x43000000u);
    ::nfs::StoreWord(f, 0x5c, 0x43000000u);
    ::nfs::StoreWord(f, 0x9c, 0u);
    ::nfs::CodeAt<Difference72aac0Fn>(0x004102f0u)(
        position, f + 0x20, &CameraPositions()[index]);
    const float* const moved =
        ::nfs::CodeAt<Scale72aac0Fn>(0x00470080u)(offset, f + 0xb0, 1.0f);

    // 0x0072AFFC..0x0072B014 -- the first sum stays on the x87 stack at full
    // width for the four corners; the other two are rounded into the frame.
    const long double shiftX =
        Wide72aac0(LoadFloat72aac0(f, 0x20)) + Wide72aac0(moved[0]);
    StoreFloat72aac0(f, 0x24, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x24)) +
                                           Wide72aac0(moved[1])));
    StoreFloat72aac0(f, 0x28, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x28)) +
                                           Wide72aac0(moved[2])));
    if (!(Wide72aac0(LoadFloat72aac0(f, 0x60)) >
          Wide72aac0(NFS_OBJ(sharedFloatZero)))) {
        return;
    }

    const float* const quad = TunnelViewCache().quads[index];
    StoreFloat72aac0(f, 0x6c, Narrow72aac0(shiftX + Wide72aac0(quad[0])));
    StoreFloat72aac0(f, 0x70, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x24)) +
                                           Wide72aac0(quad[1])));
    StoreFloat72aac0(f, 0x74, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x28)) +
                                           Wide72aac0(quad[2])));
    StoreFloat72aac0(f, 0x78, Narrow72aac0(shiftX + Wide72aac0(quad[3])));
    StoreFloat72aac0(f, 0x7c, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x24)) +
                                           Wide72aac0(quad[4])));
    StoreFloat72aac0(f, 0x80, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x28)) +
                                           Wide72aac0(quad[5])));
    StoreFloat72aac0(f, 0x84, Narrow72aac0(shiftX + Wide72aac0(quad[6])));
    StoreFloat72aac0(f, 0x88, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x24)) +
                                           Wide72aac0(quad[7])));
    StoreFloat72aac0(f, 0x8c, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x28)) +
                                           Wide72aac0(quad[8])));
    StoreFloat72aac0(f, 0x90, Narrow72aac0(shiftX + Wide72aac0(quad[9])));
    StoreFloat72aac0(f, 0x94, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x24)) +
                                           Wide72aac0(quad[10])));
    StoreFloat72aac0(f, 0x98, Narrow72aac0(Wide72aac0(LoadFloat72aac0(f, 0x28)) +
                                           Wide72aac0(quad[11])));
    ::nfs::world::SubmitScreenEffect(reinterpret_cast<ScreenEffectFrame*>(table), 3u,
            reinterpret_cast<const float*>(f + 0x50), 1u, 0u);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072aac0, nfs::world::AddTunnelEffect_72aac0);
NFS_DIAGNOSTIC_CODE(0x0072aac0, nfs::world::AddTunnelEffect_72aac0);
