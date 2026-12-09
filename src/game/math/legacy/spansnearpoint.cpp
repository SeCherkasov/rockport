#include "core/original_data/shared/split_scalar_operands.h"
#include "game/world/collision/wcollisiontrilist.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::leaf18 {
void NFS_THISCALL ShiftAndSample_762640(void* self, int index, const float* base, void* dest);
}  // namespace nfs::leaf18
namespace nfs::math {
void ClosestPointOnLineXZ(const float* point, const float* origin, const float* target, float* result);
void CrossProduct_444dc0(const float* a, const float* b, float* out);
void SubtractFromEach(int count, const float* source, const float* value, float* result);
void TransformPoint(const float* point, const void* matrix, float* result);
void* NFS_THISCALL BoundThreePointsXZ(void* result, const void* first, const void* second, const void* third);
}  // namespace nfs::math



// 0x00787710 -- walk every entry of a pool, every strip record of the entry
// and every triangle of the record, and hand the collection each triangle
// whose outline comes within reach of the probe in the plane that drops the
// middle component.
//
// stdcall, `ret 0x10`: four stack arguments and no `this`. The lone caller
// 0x00789320 leaves the reach's own bits in ecx at 0x00789369 and this body
// overwrites ecx at 0x0078771D before reading it, so the register carries
// nothing.
//
//   arg0  the pool, a pointer array between its +0x04 and +0x08
//   arg1  the probe point
//   arg2  the reach, a float
//   arg3  the collection being filled
//
// The same caller reaches 0x007844F0 (math/itemsnearpoint.cpp) eight
// instructions later with the same pool, the same probe and the same reach;
// this is that walk over a different kind of item.
//
// -- the frame ---------------------------------------------------------------
//
// Three of the calls made here are cdecl and one is left standing across its
// own arguments, so `esp` moves inside the body and an `[esp+N]` is not a
// frame offset. With B the esp that holds after the four register pushes at
// 0x0078773F (B = entry esp less 0xFC):
//
//   B+0x10  the first difference along, narrowed
//   B+0x14  the record's radius word, then the countdown of triangles
//   B+0x18  the index of the next triangle
//   B+0x1C  the pool cursor
//   B+0x20  the winding of the triangle, narrowed
//   B+0x24  the reach, squared and narrowed
//   B+0x28  the triangle, three sixteen-byte points
//   B+0x58  the nearest point on the edge under test
//   B+0x64  the record index inside the entry
//   B+0x6C  the probe's rectangle: low along, low across, high along, high
//           across
//   B+0x7C  the record's centre measured from the entry's position
//   B+0x88  the record's centre less the probe, in the entry's frame
//   B+0x94  the entry's frame, four rows of four
//   B+0xD4  a copy of the probe
//   B+0xE0  the triangle's rectangle
//   B+0xF0  the probe in the entry's frame
//
// -- the entry ---------------------------------------------------------------
//
// An entry with no block at +0x1C is passed over. The frame is built from the
// entry's own rows: +0x00 is the first, +0x20 the third and +0x30 the
// position, and the second row is either the cross product of the third by
// the first or the straight up vector, chosen by two bits at +0x12. The
// fourth column is forced to (0, 0, 0, 1) -- the store of the first zero
// (0x00787836) lands after 0x00444DC0 has already read and written that word
// back, which is why the row it fills is left uninitialised here as well.
//
// -- the record --------------------------------------------------------------
//
// Records run sixteen bytes apart from block+0x10 and the block's own word at
// +0x00 counts them; it is re-read on every step. A record is reached when
//
//   (word[0x0C] * 0.0625 + reach)^2 > delta.z^2 + delta.x^2
//
// with delta the record's centre less the probe, both in the entry's frame.
// The strip it names sits at block + word[0x0E] + 0x10 and its own word at
// +0x06 counts the points, two fewer than that being the triangles.
//
// -- the triangle ------------------------------------------------------------
//
// 0x00762530 fills all three points of triangle nought and 0x00762640 shifts
// the older two down and unpacks one more for every triangle after it, the
// same pair that 0x0076C810 walks a strip with. The base both are measured
// from is the record's centre less the entry's position.
//
// The rectangles are compared first: 0x007641F0 spans the three points, and
// the probe's own rectangle is its point grown by the reach on both axes. The
// two low tests are `test ah,0x41 ; je`, which leaves only on strictly
// greater, and the two high tests are `test ah,0x5 ; jnp`, which leaves only
// on strictly less; both are plain comparisons, NaN included.
//
// Then the winding
//
//   w = (p2.x - p0.x) * (p1.z - p0.z) - (p2.z - p0.z) * (p1.x - p0.x)
//
// and, for each edge in turn, the side the probe falls on times that winding.
// `test ah,0x41 ; jp` leaves on greater *and* unordered, so the block below
// each test is the "not strictly inside" one and is written as `<= 0`. Only
// when an edge says the probe is outside is the distance to that edge
// measured, and a distance no smaller than the reach squared drops the
// triangle. A triangle inside all three edges is taken without any distance
// being measured at all.
//
// The first edge's nearest point is 0x00767640 laid down inline (its epsilon
// 0x008B5A0C and its shape are the same), and the other two are calls to it.
// The two are not the same number: the inline copy narrows the difference
// along the first axis and keeps the one along the third wide, and the called
// body does it the other way round. The inline copy also never writes the
// middle component of its answer, which the call does; nothing reads it.
//
// -- the hand-off ------------------------------------------------------------
//
// The fourth word of the triangle's first point is replaced by a dword read
// out of the entry's block at
//
//   block + word[0x06] + word[0x02] + 0x10 + triangle.byte[0x2C] * 4
//
// -- the two word offsets are added together, as they are in 0x007844F0 --
// and the triangle then goes to 0x00787350, thiscall on the collection with
// `ret 0x4`.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline unsigned short Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const unsigned short*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// 0x00444DC0 -- the cross product of the first by the second into the third.
// Ours: nfs::math::CrossProduct_444dc0, hence CodeAt. cdecl, bare `ret`.
inline void Cross(const float* first, const float* second, float* out) {
    ::nfs::Named<void(const float*, const float*, float*)>(&::nfs::math::CrossProduct_444dc0)(
        first, second, out);
}

// 0x00486610 -- UMath::RotateTranslate. Ours: nfs::math::TransformPoint,
// hence CodeAt. cdecl, bare `ret`.
inline void RotateTranslate(const float* point, const void* matrix,
                            float* out) {
    ::nfs::Named<void(const float*, const void*, float*)>(&::nfs::math::TransformPoint)(
        point, matrix, out);
}

// 0x005C6860 -- out = a - b, three floats at a time. Ours:
// nfs::math::SubtractFromEach, hence CodeAt. cdecl, bare `ret`.
inline void Subtract(int count, const float* a, const float* b, float* out) {
    ::nfs::Named<void(int, const float*, const float*, float*)>(&::nfs::math::SubtractFromEach)(
        count, a, b, out);
}

// 0x00762530 -- a triangle of the strip unpacked out of its shorts and
// offset by the base. Ours: nfs::math::ExpandShortTriplesFromBase, hence
// CodeAt. thiscall, `ret 0xc`.
using ExpandFn = void NFS_THISCALL(const void* strip, unsigned index,
                                   const float* base, void* span);

// 0x00762640 -- the same, one point at a time, the two older points shifted
// down first. Ours: nfs::leaf18::ShiftAndSample_762640, hence CodeAt.
// thiscall, `ret 0xc`.
using ShiftFn = void NFS_THISCALL(void* strip, int index, const float* base,
                                  void* span);

// 0x007641F0 -- the rectangle three points span in the plane of the first and
// third components. Ours: nfs::math::BoundThreePointsXZ, hence CodeAt.
// thiscall, `ret 0xc`. The answer is the object again and is dropped here,
// exactly as the original drops it.
using BoundFn = void* NFS_THISCALL(void* result, const void* first,
                                   const void* second, const void* third);

// 0x00767640 -- the point on a line nearest another, worked in that same
// plane. Ours: nfs::math::ClosestPointOnLineXZ, hence CodeAt. cdecl, bare
// `ret`.
using NearestFn = void(const float* point, const float* origin,
                       const float* target, float* result);

}  // namespace

void NFS_THISCALL WCollisionMgr_GetTriList(void* /*self*/, void* pool, const float* probe,
                                              float reach, void* collection) {
    // 0x00787716..0x00787731: the reach is squared and parked as a float, and
    // every later comparison reads the parked copy.
    volatile float squaredSlot = Wide(reach) * reach;
    const float reachSquared = squaredSlot;

    unsigned char** cursor = At<unsigned char**>(pool, 0x04);
    if (cursor == At<unsigned char**>(pool, 0x08)) {
        return;
    }

    do {
        unsigned char* const entry = *cursor;
        unsigned char* const block = At<unsigned char*>(entry, 0x1c);
        if (block != nullptr) {
            // 0x0078775F..0x0078778C: three plain word moves, so the
            // copy is bit for bit and nothing passes through the
            // coprocessor on the way.
            float probeCopy[3];
            __builtin_memcpy(probeCopy, probe, sizeof probeCopy);

            float frame[16];
            frame[0] = At<float>(entry, 0x00);
            frame[1] = At<float>(entry, 0x04);
            frame[2] = At<float>(entry, 0x08);
            ::nfs::StoreWord(frame, 0x0c, 0u);

            // 0x00787778: two bits of the entry choose between the row the
            // third and first give and the straight up one.
            if ((At<unsigned char>(entry, 0x12) & 0x3u) != 0) {
                Cross(&At<float>(entry, 0x20), &At<float>(entry, 0x00),
                      frame + 4);
            } else {
                ::nfs::StoreWord(frame, 0x10, 0u);
                ::nfs::StoreWord(frame, 0x14, 0x3f800000u);  // 1.0f
                ::nfs::StoreWord(frame, 0x18, 0u);
            }

            frame[8] = At<float>(entry, 0x20);
            frame[9] = At<float>(entry, 0x24);
            frame[10] = At<float>(entry, 0x28);
            frame[12] = At<float>(entry, 0x30);
            frame[13] = At<float>(entry, 0x34);
            frame[14] = At<float>(entry, 0x38);

            // 0x00787836, 0x00787841, 0x0078784C: the fourth column, and the
            // first of the three lands after the cross product above has
            // already read that word out and written it back.
            ::nfs::StoreWord(frame, 0x1c, 0u);
            ::nfs::StoreWord(frame, 0x2c, 0u);
            ::nfs::StoreWord(frame, 0x3c, 0x3f800000u);  // 1.0f

            float local[3];
            RotateTranslate(probeCopy, frame, local);

            // 0x0078785C..0x007878A1: the probe's own rectangle, grown by the
            // reach along the first and third axes.
            volatile float slot;
            slot = Wide(probe[0]) - reach;
            const float lowAlong = slot;
            slot = Wide(probe[2]) - reach;
            const float lowAcross = slot;
            slot = Wide(reach) + probe[0];
            const float highAlong = slot;
            slot = Wide(reach) + probe[2];
            const float highAcross = slot;

            unsigned char* record = block + 0x10;
            for (int which = 0; which < static_cast<int>(Word(block, 0x00));
                 ++which, record += 0x10) {
                float delta[3];
                Subtract(1, reinterpret_cast<const float*>(record), local,
                         delta);

                // 0x007878D3: the word is sixteenths of the record's reach.
                const long double radius =
                    static_cast<long double>(
                        static_cast<int>(Word(record, 0x0c))) *
                        Constant(NFS_AT_INT(sharedFloatOneSixteenth)) +
                    reach;
                const long double flat =
                    Wide(delta[2]) * delta[2] + Wide(delta[0]) * delta[0];
                if (!(radius * radius > flat)) {
                    continue;
                }

                float base[3];
                base[0] = At<float>(record, 0x0) - At<float>(entry, 0x30);
                base[1] = At<float>(record, 0x4) - At<float>(entry, 0x34);
                base[2] = At<float>(record, 0x8) - At<float>(entry, 0x38);

                unsigned char* const strip =
                    block + Word(record, 0x0e) + 0x10;
                const int triangles =
                    static_cast<int>(Word(strip, 0x06)) - 2;

                alignas(4) unsigned char span[0x30];
                // 0x00787960, 0x00787965: cleared before the fill lands.
                At<unsigned char>(span, 0x2c) = 0;
                At<unsigned char>(span, 0x2d) = 0;
                ::nfs::CodeAt<ExpandFn>(0x00762530u)(strip, 0u, base, span);

                if (triangles <= 0) {
                    continue;
                }

                const float* const first = &At<float>(span, 0x00);
                const float* const second = &At<float>(span, 0x10);
                const float* const third = &At<float>(span, 0x20);

                int index = 1;
                int remaining = triangles;
                for (;;) {
                    float nearest[3];
                    float bounds[4];
                    do {
                        ::nfs::Named<BoundFn>(&::nfs::math::BoundThreePointsXZ)(bounds, first,
                                                            second, third);
                        if (lowAlong > bounds[2]) { break; }
                        if (lowAcross > bounds[3]) { break; }
                        if (highAlong < bounds[0]) { break; }
                        if (highAcross < bounds[1]) { break; }

                        // 0x00787A03..0x00787A2F. The difference along the
                        // first axis is parked as a float and the one along
                        // the third stays wide for the rest of the triangle.
                        const long double alongAcross =
                            Wide(second[2]) - first[2];
                        volatile float alongSlot =
                            Wide(second[0]) - first[0];
                        const float along = alongSlot;
                        volatile float windingSlot =
                            (Wide(third[0]) - first[0]) * alongAcross -
                            (Wide(third[2]) - first[2]) * along;
                        const float winding = windingSlot;

                        const long double side =
                            ((Wide(first[0]) - second[0]) *
                                 (Wide(probe[2]) - second[2]) -
                             (Wide(first[2]) - second[2]) *
                                 (Wide(probe[0]) - second[0])) *
                            winding;
                        if (side <= Constant(NFS_AT_INT(sharedFloatZero))) {
                            // 0x00787A6B..0x00787AC7 -- 0x00767640 inline.
                            const long double lengthSquared =
                                alongAcross * alongAcross +
                                Wide(along) * along;
                            long double fraction;
                            if (lengthSquared > Constant(NFS_AT_INT(sharedFloat1eMinus6))) {
                                fraction =
                                    ((Wide(probe[2]) - first[2]) *
                                         alongAcross +
                                     (Wide(probe[0]) - first[0]) * along) /
                                    lengthSquared;
                            } else {
                                fraction = Constant(NFS_AT_INT(sharedFloatZero));
                            }
                            nearest[0] =
                                static_cast<float>(along * fraction + first[0]);
                            nearest[2] = static_cast<float>(
                                alongAcross * fraction + first[2]);

                            const long double across =
                                Wide(probe[2]) - nearest[2];
                            const long double towards =
                                Wide(probe[0]) - nearest[0];
                            if (!(towards * towards + across * across <
                                  reachSquared)) {
                                break;
                            }
                        }

                        const long double sideSecond =
                            ((Wide(second[0]) - third[0]) *
                                 (Wide(probe[2]) - third[2]) -
                             (Wide(second[2]) - third[2]) *
                                 (Wide(probe[0]) - third[0])) *
                            winding;
                        if (sideSecond <= Constant(NFS_AT_INT(sharedFloatZero))) {
                            ::nfs::Named<NearestFn>(&::nfs::math::ClosestPointOnLineXZ)(
                                probe, second, third, nearest);
                            const long double across =
                                Wide(probe[2]) - nearest[2];
                            const long double towards =
                                Wide(probe[0]) - nearest[0];
                            if (!(across * across + towards * towards <
                                  reachSquared)) {
                                break;
                            }
                        }

                        const long double sideThird =
                            ((Wide(third[0]) - first[0]) *
                                 (Wide(probe[2]) - first[2]) -
                             (Wide(third[2]) - first[2]) *
                                 (Wide(probe[0]) - first[0])) *
                            winding;
                        if (sideThird <= Constant(NFS_AT_INT(sharedFloatZero))) {
                            ::nfs::Named<NearestFn>(&::nfs::math::ClosestPointOnLineXZ)(
                                probe, third, first, nearest);
                            const long double across =
                                Wide(probe[2]) - nearest[2];
                            const long double towards =
                                Wide(probe[0]) - nearest[0];
                            if (!(across * across + towards * towards <
                                  reachSquared)) {
                                break;
                            }
                        }

                        // 0x00787BDF: the two word offsets are added
                        // together, and the index is a byte of the triangle.
                        const unsigned char* const table =
                            block + Word(block, 0x06) + Word(block, 0x02) +
                            0x10;
                        At<int>(span, 0x0c) = *reinterpret_cast<const int*>(
                            table + At<unsigned char>(span, 0x2c) * 4);
                        ::nfs::world::WCollisionTriList::AddTriangle(collection, span);
                    } while (false);

                    if (index < triangles) {
                        ::nfs::Named<ShiftFn>(&::nfs::leaf18::ShiftAndSample_762640)(strip, index, base,
                                                            span);
                    }
                    ++index;
                    --remaining;
                    if (remaining == 0) {
                        break;
                    }
                }
            }
        }

        ++cursor;
    } while (cursor != At<unsigned char**>(pool, 0x08));
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00787710, nfs::math::WCollisionMgr_GetTriList);
NFS_DIAGNOSTIC_CODE(0x00787710, nfs::math::WCollisionMgr_GetTriList);
