#include "game/world/legacy/wworldpos.h"
#include "game/runtime/exit_registry.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd, const void* segmentStart, const void* normal, void* crossing, void* parameter);
void NFS_STDCALL CopyNearerRecord(const float* point, const void* first, const void* second, void* result);
}  // namespace nfs::math
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// Two contact records gathered for one segment, and the nearer of the two
// handed to the caller.
//
// The record is the 0x58-byte block Construct_4048c0 (0x004048C0) builds: a
// point at +0x00, a normal at +0x10 with 1.0f at +0x1C, a flag byte at +0x51
// that says whether anything was found, and the twenty-two words
// nfs::math::CopyNearerRecord (0x00763FF0) copies out whole. Two of them stand
// in this frame -- at E-0xB4 and E-0x58 -- and both are built before anything
// is decided.
//
// The frame: `sub esp,0xb4` then four pushes, so esp = E-0xC4 for the whole
// body and the four stack words read at [esp+0xC8], [esp+0xCC], [esp+0xD0] and
// [esp+0xD4] are E+0x4, E+0x8, E+0xC and E+0x10 -- the four arguments the
// `ret 0x10` at 0x0077AA24 takes off again. The object itself comes in ecx
// (0x0077A8B9 `mov ebx,ecx`).
//
// The second record is filled by 0x00773650 when the query is there. The first
// is filled from the cached span at 0x009B3B84: the cache is built once --
// bit 0 of 0x009B3BC0 guards it, and the build both settles the cache's +0x34
// with 0x3CCCCCCD and registers its teardown through 0x007C5DF0 -- then
// refreshed against the segment by 0x00779310. When bit 0 of 0x009B3BB4 says
// the cache may answer, the cached span's upward normal goes into the record
// at +0x10 (0x00402690), +0x1C takes 1.0f, and
// nfs::math::IntersectSegmentWithPlane (0x007677D0) looks for where the
// segment crosses that plane, writing the crossing into the record at +0x00.
// On a crossing the record is marked found and the normal is turned around
// when it points away from the segment's first point.
//
// The turn-around test is wide from end to end: the original loads the three
// differences and the three components onto the register stack and compares
// the sum there (0x0077A9C5), with no `fst` anywhere in it, so the sum is a
// long double here as well. `test ah,0x5` with `jp` at 0x0077A9CF sends
// "greater", "equal" and "unordered" past the negation, which is what plain
// `sum < 0` gives.
//
// The answer is not the record: it is whether the destination's flag byte
// came out set, which it does only if one of the two records won and was
// found. The destination's byte is cleared before the copy (0x0077AA07), so a
// copy that does not happen answers no.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

// The cached span object, the word whose bit 0 says it has been built, and the
// byte whose bit 0 says it may answer.
constexpr auto kCache = NFS_DATA_LOCATION(bss_009B3B84);
constexpr auto kBuilt = NFS_DATA_LOCATION(bss_009B3BC0);
constexpr auto kEnabled = NFS_DATA_LOCATION(bss_009B3B84, 0x30);

// 0x004048C0 -- thiscall, no stack words, bare `ret`. Ours
// (nfs::world::Construct_4048c0), hence CodeAt.
using ConstructFn = void* NFS_THISCALL(void* self);

// 0x00449320 -- thiscall, one stack word, `ret 0x4`. Ours
// (nfs::world::Construct_449320), hence CodeAt. The word is a bit pattern
// dropped into the cache's +0x34 as a word; 0x3CCCCCCD is 0.025f.
using SettleFn = ::nfs::world::Construct_449320Fn;

// The ExitRegistry status entry takes the teardown address 0x0088EEC0.
// the original reaches it with `push 0x88eec0`, so it travels as a value.

// 0x00773650 -- `ret 0xC`, three stack words. Its body never reads ecx, but
// the original hands it the object all the same (0x0077A8E7), so this is
// spelled thiscall to put the same value in the same place. Its answer is
// dropped: eax is overwritten at 0x0077A8EE before any read.
using ProbeQueryFn = void NFS_THISCALL(void* self, void* query, void* segment,
                                       void* record);

// 0x00779310: the shared byte-return contract; this caller drops AL.
using RefreshFn = bool NFS_THISCALL(void* self, void* instances,
                                     const void* start, const void* end);
static_assert(__is_same(RefreshFn, ::nfs::world::FindClosestFace_779310Fn));

// 0x00402690 -- thiscall, one stack word, `ret 0x4`. Ours
// (nfs::world::PublishUprightNormal_402690), hence CodeAt.
using NormalFn = void NFS_THISCALL(const void* span, float* normal);

// 0x007677D0 -- cdecl, six stack words, bare `ret` with `add esp,0x18` at the
// call site. Ours (nfs::math::IntersectSegmentWithPlane), hence CodeAt.
using IntersectFn = bool(const void* planePoint, const void* segmentEnd,
                         const void* segmentStart, const void* normal,
                         void* crossing, void* parameter);

// 0x00763FF0 -- `ret 0x10`, four stack words, and its body never reads ecx;
// ours (nfs::math::CopyNearerRecord) and declared stdcall there, so it is
// declared stdcall here too.
using CopyNearerFn = void NFS_STDCALL(const float* point, const void* first,
                                      const void* second, void* result);

}  // namespace

// 0x0077A8B0, 375 bytes. thiscall, `ret 0x10` at 0x0077AA24.
bool NFS_THISCALL ProbeNearerRecord_77a8b0(void* self, void* groups,
                                           void* query, void* segment,
                                           void* result) {
    // 0x0077A8C0 and 0x0077A8C9: both records are built first, whatever the
    // arguments turn out to be.
    unsigned char fromCache[0x58];
    ::nfs::Named<ConstructFn>(&::nfs::world::Construct_4048c0)(fromCache);
    unsigned char fromQuery[0x58];
    ::nfs::Named<ConstructFn>(&::nfs::world::Construct_4048c0)(fromQuery);

    if (query != nullptr) {
        ::nfs::CodeAt<ProbeQueryFn>(0x00773650u)(self, query, segment,
                                                 fromQuery);
    }

    if (groups != nullptr) {
        void* const cache = reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCache));

        // 0x0077A8FD: the byte is tested and the word is written, which is
        // how the original spells the once-only build.
        if ((Global<const unsigned char>(NFS_LOCATION_ADDRESS(kBuilt)) & 1u) == 0u) {
            // The flag is raised before the build runs, not after
            // (0x0077A919 stands above the call at 0x0077A91F).
            Global<unsigned>(NFS_LOCATION_ADDRESS(kBuilt)) = Global<unsigned>(NFS_LOCATION_ADDRESS(kBuilt)) | 1u;
            ::nfs::Named<SettleFn>(&::nfs::world::Construct_449320)(cache, 0x3ccccccdu);
            ::nfs::runtime::ExitRegistry::RegisterAtExit(
                CodeAddress<void (*)()>(0x0088eec0u));
        }

        ::nfs::Named<RefreshFn>(&::nfs::world::FindClosestFace_779310)(
            cache, groups, segment, Bytes(segment, 0x10));

        if ((Global<const unsigned char>(NFS_LOCATION_ADDRESS(kEnabled)) & 1u) != 0u) {
            ::nfs::CodeAt<NormalFn>(0x00402690u)(
                cache, reinterpret_cast<float*>(Bytes(fromCache, 0x10)));
            // 0x0077A973: the fourth component of the normal block, stored as
            // a word next to three floats.
            ::nfs::StoreWord(fromCache, 0x1c, 0x3f800000u);

            // Written by the callee and read by nobody here.
            float parameter;
            if (::nfs::Named<IntersectFn>(&::nfs::math::IntersectSegmentWithPlane)(
                    segment, Bytes(segment, 0x10), cache,
                    Bytes(fromCache, 0x10), fromCache, &parameter)) {
                fromCache[0x51] = 1u;
                ::nfs::StoreWord(fromCache, 0x54, 0u);
                fromCache[0x50] = 0u;

                // The three differences and the three products stay on the
                // register stack: 0x0077A987..0x0077A9C5 has no store in it.
                const long double along =
                    Wide(At<float>(segment, 0x0)) - At<float>(fromCache, 0x0);
                const long double across =
                    Wide(At<float>(segment, 0x4)) - At<float>(fromCache, 0x4);
                const long double through =
                    Wide(At<float>(segment, 0x8)) - At<float>(fromCache, 0x8);
                const long double facing =
                    (Wide(At<float>(fromCache, 0x18)) * through +
                     along * At<float>(fromCache, 0x10)) +
                    across * At<float>(fromCache, 0x14);

                if (facing < Constant(NFS_AT_INT(sharedFloatZero))) {
                    At<float>(fromCache, 0x10) = -At<float>(fromCache, 0x10);
                    At<float>(fromCache, 0x14) = -At<float>(fromCache, 0x14);
                    At<float>(fromCache, 0x18) = -At<float>(fromCache, 0x18);
                }
            }
        }
    }

    // 0x0077AA07: cleared before the copy, so "nothing was copied" reads the
    // same as "nothing was found".
    At<unsigned char>(result, 0x51) = 0u;
    ::nfs::Named<CopyNearerFn>(&::nfs::math::CopyNearerRecord)(
        reinterpret_cast<const float*>(segment), fromCache, fromQuery, result);
    return At<unsigned char>(result, 0x51) != 0u;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0077a8b0, nfs::math::ProbeNearerRecord_77a8b0);
NFS_DIAGNOSTIC_CODE(0x0077a8b0, nfs::math::ProbeNearerRecord_77a8b0);
