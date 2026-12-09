#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/wworldpos.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool PointInsideTriangleXZ(const void* point, const void* triangle);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// 0x00779170, 406 bytes, thiscall, `ret 0xc` -- `this` in ecx and three stack
// words. One caller, 0x00789CC0.
//
// The object is a cached triangle: its first 0x30 bytes are a span of three
// points laid out the way 0x00762D00 reads them (x at +0, y at +4, z at +8,
// stride 0x10), with two flag bytes at +0x2C and +0x2D. Behind that it keeps
// its own state -- a word of flags at +0x30 whose bit 0 means "the span is
// filled in", a call counter at +0x32, a y offset at +0x34 that every query is
// lifted by, and a word at +0x38 taken from the winning point's own +0xC.
//
// The query point is copied into the frame as three words, not through the
// coprocessor, and it is that copy which is lifted by +0x34 and then asked
// about. The cached span is tried first, and only when bit 0 says it holds
// something; when it answers yes and the caller asked to stop there, nothing
// else runs.
//
// Otherwise the search walks a container of containers: the first holds
// pointers at +0x4..+0x8, and each of those holds 0x30-byte spans at its own
// +0x4..+0x8. The height of a span's plane under the point is
//
//     first.y - ((point.z - first.z) * n.z + (point.x - first.x) * n.x) / n.y
//
// with the normal handed back by 0x00402690 and the first point of the span --
// not the third, the way the strip walker at 0x0076C810 does it -- and it is
// the first point's own y when the normal has no y at all. `fucompp` against
// 0x00890968 (0.0) with mask 0x44 leaves one bit of the pair set for "equal"
// alone, so only "equal" falls through the `jp`.
//
// The span kept is the one with the smallest positive-side difference: mask
// 0x5 with `jp` keeps only "less", mask 0x41 with `jne` keeps only "greater",
// and the floor is 0x00890DA8 (-1.0). Taking a span copies its 0x30 bytes over
// the cache, which is what brings its +0x2D along -- and +0x2D bit 2 is then
// what decides whether the walk goes on: without it the rest of the group is
// passed over and the outer walk stops at the head of its next turn.
//
// The answer is not the span. It is whether the cached span did *not* already
// hold the point: eax is `sete` on the flag the first test left.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x00762D00 -- is the point inside the span, looking down the y axis. Ours:
// nfs::math::PointInsideTriangleXZ, hence CodeAt. cdecl, bare `ret`.
using InsideFn = bool(const void* point, const void* span);

// 0x00402690 -- the upward normal of a span. Ours:
// nfs::world::PublishUprightNormal_402690, hence CodeAt. thiscall, `ret 0x4`.
using NormalFn = void NFS_THISCALL(const void* span, float* normal);

}  // namespace

bool NFS_THISCALL RefreshSpanUnderPoint_779170(void* self, void* groups,
                                               const float* point,
                                               char stopWhenCached) {
    auto* const pos = static_cast<::nfs::world::WWorldPos*>(self);
    // 0x0077917B: increment the high WORD before reading its DWORD view.
    // Both views use the visible union so this alias is preserved.
    pos->field_32 += 1;

    const unsigned flags = pos->field_30_bits;

    // 0x00779197..0x0077919F: three words, copied as words.
    float probe[3];
    const unsigned* const words = reinterpret_cast<const unsigned*>(point);
    ::nfs::StoreWord(probe, 0x0, words[0]);
    ::nfs::StoreWord(probe, 0x4, words[1]);
    ::nfs::StoreWord(probe, 0x8, words[2]);

    bool cached = false;
    if ((flags & 1u) != 0) {
        cached = ::nfs::Named<InsideFn>(&::nfs::math::PointInsideTriangleXZ)(probe, self);
    }

    // 0x007791BD: the immediate 0x7E967699, which is 1e38 exactly. It is put
    // into the caller's own second argument slot, before the refusal below.
    float best = 1e38f;  // 0x7E967699 exactly

    if (!cached || stopWhenCached == 0) {
        // 0x007791D3: the query is lifted, and the cache is declared empty
        // until something is found again.
        volatile float lifted = Wide(probe[1]) + ::nfs::world::ReadWorldPos34(pos);
        probe[1] = lifted;
        pos->field_30_bits = flags & ~1u;

        void** group = At<void**>(groups, 0x4);
        if (group != At<void**>(groups, 0x8)) {
            bool taken = false;
            for (;;) {
                // 0x00779200: once something has been taken, a cache whose
                // +0x2D has no bit 2 ends the walk.
                if (taken && (pos->field_2d & 4) == 0) {
                    break;
                }

                void* const list = *group;
                unsigned char* span = At<unsigned char*>(list, 0x4);
                if (span != At<unsigned char*>(list, 0x8)) {
                    for (;;) {
                        bool leaveGroup = false;
                        if (::nfs::Named<InsideFn>(&::nfs::math::PointInsideTriangleXZ)(probe, span)) {
                            float normal[3];
                            ::nfs::CodeAt<NormalFn>(0x00402690u)(span, normal);

                            long double plane;
                            if (normal[1] == Constant(NFS_AT_INT(sharedFloatZero))) {
                                // 0x00779259: the plane is level.
                                plane = At<float>(span, 0x4);
                            } else {
                                // 0x0077925E..0x00779279.
                                plane = At<float>(span, 0x4) -
                                        ((Wide(probe[2]) - At<float>(span, 0x8)) *
                                             normal[2] +
                                         (Wide(probe[0]) - At<float>(span, 0x0)) *
                                             normal[0]) /
                                            normal[1];
                            }

                            const long double difference = Wide(probe[1]) - plane;

                            // 0x00779280, 0x0077928B.
                            if (difference < best &&
                                difference > Constant(NFS_AT_INT(earlySharedFloatNegativeOne))) {
                                // 0x00779298: the cache is declared filled
                                // before it is written.
                                pos->field_30_bits |= 1u;
                                volatile float slot = difference;
                                best = slot;
                                ::nfs::CopyWords(self, span, 0xc);
                                pos->field_38 = At<unsigned>(span, 0xc);
                                taken = true;
                                leaveGroup =
                                    (pos->field_2d & 4) == 0;
                            }
                        }
                        if (leaveGroup) {
                            break;
                        }
                        // 0x007792C5: the end is read again each turn.
                        span += 0x30;
                        if (span == At<unsigned char*>(list, 0x8)) {
                            break;
                        }
                    }
                }

                // 0x007792D3.
                ++group;
                if (group == At<void**>(groups, 0x8)) {
                    break;
                }
            }
        }
    }

    // 0x007792EF: the answer is the first test, inverted.
    return !cached;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00779170, nfs::math::RefreshSpanUnderPoint_779170);
NFS_DIAGNOSTIC_CODE(0x00779170, nfs::math::RefreshSpanUnderPoint_779170);

#else
#include "game/world/collision/world_queries.h"
namespace nfs::math {
bool RefreshSpanUnderPoint_779170(nfs::world::WWorldPos& position,std::span<const nfs::world::CollisionTriangleGroup> groups,const float* point,bool keep) {
    return nfs::world::RefreshWorldSpan(position,groups,point,keep);
}
}
#endif
