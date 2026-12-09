#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/car/physics/collision_geometry.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_segment_queries.h"
#include "game/world/collision/wcollisiontrilist.h"
#include "game/sim/activity.h"
#include "game/sim/object.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/world/roads/roadspline.h"
#include "game/attrib/instances/attrib.h"
#include "game/world/roads/astarsearch.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include "game/memory/legacy/memory.h"
#include "game/memory/pools/objpool.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
}  // namespace nfs::car
namespace nfs::math {
bool NFS_THISCALL TakeNearestCrossedBarrier_773170(void* self, void* list, const float* segment, void* record);
void NFS_THISCALL AddIntoPositionAndTotal(void* self, const float* source);
void UMath_Cross(const float* a, const float* b, float* out);
}  // namespace nfs::math
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::stl {
void NFS_THISCALL Reserve40_77f970(void* vector, unsigned count);
}  // namespace nfs::stl
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void* self);
}  // namespace nfs::world



// Collide, Destroy, Dispatch, Lookup and others, zWorld2.obj.

// zWorld2.obj: a body against the barriers of a collision list.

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

long double Wide(float value) {
    return value;
}

}  // namespace

// 0x00772DA0, 969 bytes. Tests a collision body (first stack word, a
// 0xB0-byte geometry) against the 0x28-byte barriers of a list (second:
// +4 begin, +8 end, re-read every step) whose mask byte +0xD misses the
// byte at `this`. Each barrier, the line (+0,+8)-(+0x10,+0x18) with the
// heights +4/+0x14 and +0x1C scaling its normal, becomes a box geometry
// (0x0048B5A0): the matrix starts as the identity at 0x008A3028 once, then
// takes row 2 = the flat normal, row 1 = up and row 0 = up x normal
// (0x00401870); the centre is the midpoint, the half extents half the line
// length (0x005C5E80, a plain fsqrt kept wide) and half the height span,
// and the motion is 0x008A2FB4. When the body meets it (0x0048C100 with the
// body as the record) and faces it -- normal dot the body's +0x80 above
// zero, unless the fifth word is clear and the barrier has bit 0x10 -- the
// answer becomes 1; with no handler (third word) that is the answer at
// once. Otherwise a collision info (0x004048C0) takes the body's +0x70 and
// +0x80 as four-vectors with minus the depth +0xAC (0x004011C0), the
// barrier words and the flags 2/0; the body's +0x70, pushed out along the
// normal when +0x9E is set, goes with it and the fourth word to the
// handler's first slot, and on yes the push is applied (0x004876A0). The
// shared frame block below keeps the half extents, the centre and the
// matrix next to each other as the original's frame does. Thiscall,
// `ret 0x14`.
using Collide772da0SqrtFn = long double(float value);
using Collide772da0CrossFn = void(const float* a, const float* b,
                                  float* out);
using Collide772da0GeometryFn = void* NFS_THISCALL(void* geometry,
                                                   const float* basis,
                                                   const float* centre,
                                                   const float* extents,
                                                   int shape,
                                                   const float* motion);
using Collide772da0InfoFn = void* NFS_THISCALL(void* self);
using Collide772da0MakeFn = unsigned*(void* out, const void* v, float w);
using Collide772da0HandlerFn = bool NFS_THISCALL(void* self, void* info,
                                                 void* position,
                                                 unsigned extra);
using Collide772da0PushFn = void NFS_THISCALL(void* self,
                                              const float* push);

bool NFS_THISCALL Collide_772da0(void* self, void* body, void* list,
                                 void* handler, unsigned extra,
                                 unsigned char always) {
    bool hit = false;
    if (list == nullptr) {
        return hit;
    }
    unsigned char* barrier = At<unsigned char*>(list, 0x4);
    if (barrier == nullptr) {
        return hit;
    }
    unsigned char* const end = At<unsigned char*>(list, 0x8);
    if ((end - barrier) / 0x28 == 0 || barrier == end) {
        return hit;
    }
    // [0..2] half extents, [3..5] centre, [6..21] the matrix.
    alignas(4) float block[22];
    ::nfs::CopyWords(block + 6, ::nfs::math::IdentityTransform(),
                     16);
    do {
        if ((At<unsigned char>(self, 0x0) & At<unsigned char>(barrier, 0xd)) !=
            0) {
            continue;
        }
        volatile float centre_x =
            (Wide(At<float>(barrier, 0x0)) + At<float>(barrier, 0x10)) *
            NFS_OBJ(sharedGeneralHalf);
        volatile float centre_y =
            (Wide(At<float>(barrier, 0x14)) + At<float>(barrier, 0x4)) *
            NFS_OBJ(sharedGeneralHalf);
        volatile float centre_z =
            (Wide(At<float>(barrier, 0x8)) + At<float>(barrier, 0x18)) *
            NFS_OBJ(sharedGeneralHalf);
        const long double height = At<float>(barrier, 0x1c);
        block[15] = 0.0f;
        block[14] =
            (Wide(At<float>(barrier, 0x18)) - At<float>(barrier, 0x8)) * height;
        block[16] =
            -((Wide(At<float>(barrier, 0x10)) - At<float>(barrier, 0x0)) *
              height);
        const long double dx =
            Wide(At<float>(barrier, 0x0)) - At<float>(barrier, 0x10);
        const long double dz =
            Wide(At<float>(barrier, 0x8)) - At<float>(barrier, 0x18);
        const float squared = dz * dz + dx * dx;
        const long double length =
            ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
        long double rise =
            Wide(At<float>(barrier, 0x4)) - At<float>(barrier, 0x14);
        if (rise < NFS_OBJ(sharedFloatZero)) {
            rise = -rise;
        }
        block[0] = length * NFS_OBJ(sharedGeneralHalf);
        block[10] = 0.0f;
        block[11] = 1.0f;
        block[1] = rise * NFS_OBJ(sharedGeneralHalf);
        block[12] = 0.0f;
        block[2] = 0.0f;
        ::nfs::Named<Collide772da0CrossFn>(&::nfs::math::UMath_Cross)(block + 10, block + 14,
                                                  block + 6);
        block[3] = centre_x;
        block[4] = centre_y;
        block[5] = centre_z;
        alignas(4) unsigned char geometry[0xb0];
        ::nfs::Named<Collide772da0GeometryFn>(&::nfs::car::DynamicsCollisionGeometry::ConstructEntry)(
            geometry, block + 6, block + 3, block, 1,
            ::nfs::math::vectorConstants.zeroVector);
        if (::nfs::car::DynamicsCollisionGeometry::FindIntersection(body, geometry, body)) {
            bool faces = true;
            if (always != 0 || (At<unsigned char>(barrier, 0xd) & 0x10) == 0) {
                const long double dot =
                    (Wide(block[16]) * At<float>(body, 0x88) +
                     Wide(block[15]) * At<float>(body, 0x84)) +
                    Wide(block[14]) * At<float>(body, 0x80);
                faces = !(dot <= NFS_OBJ(sharedFloatZero));
            }
            if (faces) {
                hit = true;
                if (handler == nullptr) {
                    return true;
                }
                const float depth = -At<float>(body, 0xac);
                alignas(4) unsigned char info[0x58];
                ::nfs::Named<Collide772da0InfoFn>(&::nfs::world::Construct_4048c0)(info);
                alignas(4) unsigned char normal[0x10];
                const unsigned* made = ::nfs::CodeAt<Collide772da0MakeFn>(0x004011c0u)(
                    normal, static_cast<unsigned char*>(body) + 0x80, depth);
                At<unsigned>(info, 0x10) = made[0];
                At<unsigned>(info, 0x14) = made[1];
                At<unsigned>(info, 0x18) = made[2];
                At<unsigned>(info, 0x1c) = made[3];
                At<unsigned char>(info, 0x51) = 2;
                At<unsigned>(info, 0x54) = 0;
                ::nfs::CopyWords(info + 0x20, barrier, 10);
                alignas(4) unsigned char place[0x10];
                made = ::nfs::CodeAt<Collide772da0MakeFn>(0x004011c0u)(
                    place, static_cast<unsigned char*>(body) + 0x70, depth);
                At<unsigned>(info, 0x0) = made[0];
                At<unsigned>(info, 0x4) = made[1];
                At<unsigned>(info, 0x8) = made[2];
                At<unsigned>(info, 0xc) = made[3];
                const long double sink = -Wide(At<float>(body, 0xac));
                float push[3];
                push[0] = sink * At<float>(body, 0x80);
                alignas(4) unsigned position[3];
                position[0] = At<unsigned>(body, 0x70);
                position[1] = At<unsigned>(body, 0x74);
                position[2] = At<unsigned>(body, 0x78);
                push[1] = sink * At<float>(body, 0x84);
                push[2] = sink * At<float>(body, 0x88);
                float* const moved = reinterpret_cast<float*>(position);
                if (At<unsigned short>(body, 0x9e) != 0) {
                    moved[0] = Wide(moved[0]) + push[0];
                    moved[1] = Wide(moved[1]) + push[1];
                    moved[2] = Wide(moved[2]) + push[2];
                }
                void** const table = *static_cast<void***>(handler);
                if (reinterpret_cast<Collide772da0HandlerFn*>(table[0])(
                        handler, info, position, extra)) {
                    ::nfs::Named<Collide772da0PushFn>(&::nfs::math::AddIntoPositionAndTotal)(body, push);
                }
            }
        }
    } while ((barrier += 0x28) != At<unsigned char*>(list, 0x8));
    return hit;
}

}  // namespace nfs::world

namespace nfs::world {
namespace {
using Barrier773650Fn = bool NFS_THISCALL(void* self, void* list,
                                          const float* segment,
                                          void* record);

}  // namespace

// 0x00773650, 144 bytes. Probes the barriers (0x00773170, this passed on
// in ecx untouched) and, when one is crossed, fills the record's normal:
// x = (+0x38 - +0x28) * +0x3C and z = -((+0x30 - +0x20) * +0x3C), each
// rounded by its fstp, y and w nought; +0x54 and byte +0x50 cleared. When
// the segment start lies behind it -- (p.x - r.x) * x + (p.z - r.z) * z
// wide and strictly below 0.0 (`test ah,0x5; jp`) -- both components are
// negated. Byte +0x51 becomes 2. The answer is whether +0x51 is not zero.
// Thiscall, `ret 0xc`.
bool NFS_THISCALL Probe_773650(void* self, void* list, const float* segment,
                               void* record) {
    unsigned char* const at = static_cast<unsigned char*>(record);
    At<unsigned char>(at, 0x51) = 0;
    if (::nfs::Named<Barrier773650Fn>(&::nfs::math::TakeNearestCrossedBarrier_773170)(self, list, segment,
                                                    record)) {
        const long double scale = At<float>(at, 0x3c);
        At<float>(at, 0x14) = 0.0f;
        volatile float x =
            (static_cast<long double>(At<float>(at, 0x38)) -
             At<float>(at, 0x28)) * scale;
        At<float>(at, 0x10) = x;
        volatile float z =
            -((static_cast<long double>(At<float>(at, 0x30)) -
               At<float>(at, 0x20)) * scale);
        At<float>(at, 0x18) = z;
        At<float>(at, 0x1c) = 0.0f;
        ::nfs::StoreWord(at, 0x54, 0u);
        At<unsigned char>(at, 0x50) = 0;
        const long double side =
            (static_cast<long double>(segment[0]) - At<float>(at, 0x0)) *
                At<float>(at, 0x10) +
            (static_cast<long double>(segment[2]) - At<float>(at, 0x8)) *
                At<float>(at, 0x18);
        if (side < Global<const float>(NFS_AT(sharedFloatZero))) {
            At<float>(at, 0x10) = -At<float>(at, 0x10);
            At<float>(at, 0x18) = -At<float>(at, 0x18);
        }
        At<unsigned char>(at, 0x51) = 2;
    }
    return At<unsigned char>(at, 0x51) != 0;
}

}  // namespace nfs::world


namespace nfs::world {
// 0x00779430, 37 bytes. The list at 0x00913BE4 (key at +0, handler at +4,
// next at +8) is walked for the key the object
// keeps at +0x34; the matching handler takes the object and its answer goes
// back (tail `jmp DWORD PTR [eax+0x4]` with the argument slot rewritten to
// the same value). No match answers zero. The caller 0x00779460 stores eax
// at +0x44. cdecl, `ret`.
using Dispatch779430HandlerFn = unsigned(void* object);

unsigned Dispatch_779430(void* object) {
    const unsigned key = At<unsigned>(object, 0x34);
    for (void* node = NFS_OBJ(bss_00913BE4, .field_00); node != nullptr;
         node = At<void*>(node, 0x8)) {
        if (At<unsigned>(node, 0x0) == key) {
            return At<Dispatch779430HandlerFn*>(node, 0x4)(object);
        }
    }
    return 0u;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077B900, 88 bytes. Turns a distance along the segment into a ratio:
// the length is the word at +0x4 times [0x009B3A14]; distance is clamped
// to the length when strictly greater (`test ah,0x41; jne` at 0x0077B924)
// and to [0x00890968] when below it (`test ah,0x5; jp` at 0x0077B935), so
// NaN passes both; the rounded quotient goes to 0x0077B720 (stdcall,
// `ret 0xc`, whose answer is returned). stdcall, `ret 0xc`.

int NFS_STDCALL PointAtDistance_77b900(const void* segment, float distance,
                                       float* out) {
    const long double length =
        static_cast<long double>(
            static_cast<int>(At<unsigned short>(
                const_cast<void*>(segment), 0x4))) *
        NFS_OBJ(roadSegmentLengthScale);
    long double along = distance;
    if (along > length) {
        along = length;
    }
    if (along < NFS_OBJ(sharedFloatZero)) {
        along = NFS_OBJ(sharedFloatZero);
    }
    return RoadSegmentQueries::PointOnSegment(
        const_cast<void*>(segment), static_cast<float>(along / length), out);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077C740, 77 bytes. Frees the 48-byte element block of the vector at
// +0x4 (capacity end +0xC) to gFastMem (0x005D0370, thiscall, `ret 0xc`)
// and clears begin, end and capacity. thiscall with no stack words, `ret`.

void NFS_THISCALL ReleaseCollisionTriangleArray(void* self) {
    unsigned char* const begin = At<unsigned char*>(self, 0x4);
    if (begin != nullptr) {
        const int count =
            static_cast<int>(At<unsigned char*>(self, 0xc) - begin) / 48;
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, begin,
            static_cast<unsigned>(count * 48), nullptr);
    }
    At<unsigned>(self, 0x4) = 0;
    At<unsigned>(self, 0x8) = 0;
    At<unsigned>(self, 0xc) = 0;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077CCD0, 49 bytes. The object registered under a key in the map at
// 0x009B3A08 (find 0x0077C500, thiscall, `ret 0x8`, the iterator through a
// slot): its +0x10, or 0 for a zero key or when the answer is the end node
// held at 0x009B3A0C. Cdecl, bare `ret`.
using Lookup77ccd0FindFn = void NFS_THISCALL(void* map, void** out,
                                             const unsigned* key);

void* Lookup_77ccd0(unsigned key) {
    if (key == 0) {
        return nullptr;
    }
    void* found;
    CodeAt<Lookup77ccd0FindFn>(0x0077c500u)(
        reinterpret_cast<void*>(NFS_AT(bss_009B3A08)), &found, &key);
    if (found == NFS_OBJ(bss_009B3A08, .field_04)) {
        return nullptr;
    }
    return At<void*>(found, 0x10);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x0077CDD0, 30 bytes. The same index conversion ahead of a tail jump to
// 0x0077B810 (stdcall, `ret 0x10`: segment, amount, point, direction); the
// amount word is passed on untouched. stdcall, `ret 0x10` by the callee.
using Point77cdd0Fn = void NFS_STDCALL(void* segment, float amount,
                                       float* point, float* direction);

void NFS_STDCALL Point_77cdd0(int index, float amount, float* point,
                              float* direction) {
    unsigned char* const table = reinterpret_cast<unsigned char*>(::nfs::world::PublishedRoadNetwork().segments);
    // The original tail forwards this stack word without an x87 load/store.
    unsigned amountBits;
    __builtin_memcpy(&amountBits, &amount, sizeof amountBits);
    ::nfs::Named<Point77cdd0Fn>(&::nfs::world::PointAndVector_77b810)(
        table + static_cast<unsigned>(index * 0x16),
        __builtin_bit_cast(float, amountBits),
        point, direction);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00781670, 68 bytes. Reserves the parts the flag byte names (the
// counterpart of 0x00782AB0): 0x8 the list at +0x3C for 100 (0x0077FDF0)
// and the triangle list at +0x5C for 8 (0x0077FCF0); 0x4 the list at +0x4C
// for 25 (0x0077F970); 0x10 the list at +0x70 for 25 (0x0077FAB0); all
// thiscall, `ret 0x4`. thiscall, `ret 0x4`.
using Reserve781670Fn = void NFS_THISCALL(void* self, unsigned count);

void NFS_THISCALL Reserve_781670(void* self, unsigned char flags) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if ((flags & 0x8) != 0) {
        CodeAt<Reserve781670Fn>(0x0077fdf0u)(at + 0x3c, 0x64);
        CodeAt<Reserve781670Fn>(0x0077fcf0u)(at + 0x5c, 0x8);
    }
    if ((flags & 0x4) != 0) {
        ::nfs::Named<Reserve781670Fn>(&::nfs::stl::Reserve40_77f970)(at + 0x4c, 0x19);
    }
    if ((flags & 0x10) != 0) {
        CodeAt<Reserve781670Fn>(0x0077fab0u)(at + 0x70, 0x19);
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00772da0, nfs::world::Collide_772da0);
NFS_DIAGNOSTIC_CODE(0x00772da0, nfs::world::Collide_772da0);
NFS_BIND_CODE(0x00773650, nfs::world::Probe_773650);
NFS_DIAGNOSTIC_CODE(0x00773650, nfs::world::Probe_773650);
NFS_BIND_CODE(0x00779430, nfs::world::Dispatch_779430);
NFS_DIAGNOSTIC_CODE(0x00779430, nfs::world::Dispatch_779430);
NFS_BIND_CODE(0x0077b900, nfs::world::PointAtDistance_77b900);
NFS_DIAGNOSTIC_CODE(0x0077b900, nfs::world::PointAtDistance_77b900);
NFS_BIND_CODE(0x0077c740, nfs::world::ReleaseCollisionTriangleArray);
NFS_DIAGNOSTIC_CODE(0x0077c740, nfs::world::ReleaseCollisionTriangleArray);
NFS_BIND_CODE(0x0077d3b0, nfs::world::ReleaseCollisionTriangleArray);
NFS_DIAGNOSTIC_CODE(0x0077d3b0, nfs::world::ReleaseCollisionTriangleArray);
NFS_BIND_CODE(0x0077ccd0, nfs::world::Lookup_77ccd0);
NFS_DIAGNOSTIC_CODE(0x0077ccd0, nfs::world::Lookup_77ccd0);
NFS_BIND_CODE(0x0077cdd0, nfs::world::Point_77cdd0);
NFS_DIAGNOSTIC_CODE(0x0077cdd0, nfs::world::Point_77cdd0);
NFS_BIND_CODE(0x00781670, nfs::world::Reserve_781670);
NFS_DIAGNOSTIC_CODE(0x00781670, nfs::world::Reserve_781670);
