#include "core/field.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/collision/collision_world_publication.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void GuardedPlanarDifferenceAndInverseSquare(const float* from, const float* to, float* inverse, float* difference);
void InvertRigidTransformInPlace(void* matrix);
}  // namespace nfs::math
namespace nfs::world {
}  // namespace nfs::world



// 0x00783E50 -- walk every item hanging off a list of cells and hand the sink
// each one whose sphere meets the query segment, both across the ground plane
// and in height.
//
// thiscall, `ret 0xC`: three stack arguments -- the cell list, the sink, and a
// segment given as two three-float points sixteen bytes apart. It answers
// nothing; its single caller 0x007840E0 does `lea ecx,[esp+0x8]` on the
// instruction after the `call`.
//
// -- the two globals at the top ----------------------------------------------
//
//   eax = ds:0x009B38A8        the pool the cell ids index
//   ++ WORD PTR ds:0x009B38A4  a visit stamp, bumped once per query
//
// The read comes before the increment and both happen before anything else,
// including the argument loads. The stamp is what stops one item being handed
// over twice when it hangs off two cells: each item carries the stamp of the
// last query that saw it in its own word at +0x10, and the loop re-reads the
// global rather than keeping the value from the top.
//
// -- the segment -------------------------------------------------------------
//
// 0x00763F10 is cdecl, `ret`, four arguments `(from, to, scaleOut, deltaOut)`:
//
//   delta   = to - from, with delta.y forced to 0 after being computed
//   len2    = delta.x^2 + delta.z^2
//   *scale  = len2 > 0 ? 1.0 / len2 : 0
//
// so `scale` is the reciprocal of the *squared* length, which is what the
// projection below wants. `delta.y` really is computed, stored and then
// overwritten with zero -- the flattening is done in the store, not in the
// subtraction.
//
// The two height bounds come out of the same two fields with opposite
// polarities, and both take the segment's second point when the comparison is
// unordered:
//
//   low  = from.y < to.y ? from.y : to.y      (`test ah,0x5  ; jp`)
//   high = from.y > to.y ? from.y : to.y      (`test ah,0x41 ; jne`)
//
// -- the cells ---------------------------------------------------------------
//
// The list is `list[0x04]` words of `list[0x0C]` entries, and both are re-read
// from the list at the bottom of every iteration -- the sink is free to have
// grown it. Each word indexes the pool's table at +0x20; a null entry there
// skips straight to the next cell.
//
// -- the walker --------------------------------------------------------------
//
// 0x0077A740 is the step: thiscall, no stack arguments, and it answers the next
// element in eax while advancing the object it is given. The object is a
// twenty-four byte local built here from the cell entry, and the two flags at
// +0x10 are what tell the step there is anything to walk at all:
//
//   +0x00 = 0
//   +0x04 = entry
//   +0x08 = entry[0x08]                     the inline count, a byte
//   +0x0C = entry + entry.word[0x0C] + 0x14 when that count is non-zero
//   +0x10 = 1 when either source has anything
//   +0x11 = 0
//   +0x14 = **(entry[0x00])[0x04]           when the entry carries a chain
//
// Both sources set +0x10, and when both fire the second store writes the same 1
// the first did.
//
// -- decoding one element ----------------------------------------------------
//
// The element's first word packs a table index in its top half and a slot in
// its bottom half:
//
//   if ((word >> 16) >= 0xA8C) -> nothing
//   record = ds:0x009B38A0 [word >> 16]
//   if (record == 0)           -> nothing
//   item   = record[0x08] + (word & 0xFFFF) * 0x40
//
// 0xA8C is the table's length and the comparison is unsigned, so it is a bounds
// check and not a sentinel.
//
// -- the four gates ----------------------------------------------------------
//
//   item.word[0x18] != 0 and the byte table at 0x00902160 answers 0 for it
//   item[0x1C] == 0
//   this[0x00] & item.word[0x12]                       -- a mask on the query
//   item.word[0x10] == the stamp                       -- seen this query
//
// any of which drops the item. Only past all four is the stamp written.
//
// -- the distance ------------------------------------------------------------
//
// 0x007632B0 is thiscall on the item, `ret 0x8`, and fills a sixty-four byte
// transform; 0x005C8CC0 is cdecl and transposes it in place. The item's world
// position is that transform's fourth row, at +0x30, and only its x and z are
// used for the plane test while its y carries the height test below.
//
// 0x00763F80 is cdecl, `ret`, five arguments `(point, from, scale, delta, out)`:
//
//   s = ((point.z - from.z) * delta.z + (point.x - from.x) * delta.x) * scale
//   s = s < 1.0 ? (s > 0.0 ? s : 0.0) : 1.0
//   out.x = s * delta.x + from.x
//   out.z = s * delta.z + from.z
//
// -- both comparisons take the far side when unordered, and `out.y` is never
// written, which is why the buffer it fills is only read at +0x00 and +0x08.
//
// Then, with `r` the item's radius at +0x3C:
//
//   if (!(r*r > (point.x - out.x)^2 + (point.z - out.z)^2)) -> nothing
//
// `test ah,0x41 ; jne` after `fcompp`, so the item survives only on strictly
// greater and an unordered answer drops it. The register stack is unwound with
// two `fstp st(0)` around the test because the two differences are still on it.
//
// -- the height --------------------------------------------------------------
//
// Items with either of the low two bits of word[0x12] set skip the height test
// entirely. The rest have to overlap the segment's height band:
//
//   if (!(point.y + item[0x14] >  low ))  -> nothing   (`test ah,0x41 ; jne`)
//   if (!(point.y - item[0x14] <  high))  -> nothing   (`test ah,0x5  ; jp`)
//
// and `item[0x14]` is a second radius, in height, distinct from the +0x3C one
// used on the plane.
//
// -- handing it over ---------------------------------------------------------
//
// 0x007822C0 is thiscall on the sink, `ret 0x4`, and its argument is the
// *address* of the slot holding the item pointer, not the pointer. That slot is
// the same stack word the segment's reciprocal was read out of before the loop
// began; MSVC reused it once the reciprocal was safely in a register. The two
// are separate names here because nothing reads the reciprocal after the loop
// starts, and one C object cannot be both.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Field(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline unsigned short Word(const void* base, unsigned offset) {
    return *reinterpret_cast<const unsigned short*>(
        static_cast<const unsigned char*>(base) + offset);
}

// 0x00763F10 -- cdecl, `ret`, `(from, to, scaleOut, deltaOut)`.
inline void FlattenSegment(const float* from, const float* to, float* scaleOut,
                           float* deltaOut) {
    ::nfs::Named<void(const float*, const float*, float*, float*)>(&::nfs::math::GuardedPlanarDifferenceAndInverseSquare)(from, to, scaleOut, deltaOut);
}

// 0x00763F80 -- cdecl, `ret`, `(point, from, scale, delta, out)`.
inline void ClosestOnSegment(const float* point, const float* from, float scale,
                             const float* delta, float* out) {
    ::nfs::CodeAt<void(const float*, const float*, float, const float*, float*)>(0x00763f80u)(point, from, scale, delta, out);
}

// 0x0077A740 -- thiscall, no stack arguments, answers the next element.
inline unsigned* StepWalker(void* walker) {
    return ::nfs::CodeAt<unsigned* NFS_THISCALL(void*)>(0x0077a740u)(walker);
}

}  // namespace

void NFS_THISCALL CollectItemsAlongSegment_783e50(void* self, void* list,
                                                  void* sink,
                                                  const float* segment) {
    void* const pool = ::nfs::world::PublishedWGrid().activeGrid;
    ++::nfs::world::CollisionWorld().visitStamp;

    float reciprocal;
    float delta[3];
    FlattenSegment(segment, segment + 4, &reciprocal, delta);

    const float fromHeight = segment[1];
    const float toHeight = segment[5];
    const float low = (fromHeight < toHeight) ? fromHeight : toHeight;
    const float high = (fromHeight > toHeight) ? fromHeight : toHeight;

    const int* cursor = At<const int*>(list, 0x04);
    if (cursor == At<const int*>(list, 0x04) + At<int>(list, 0x0c)) {
        return;
    }

    do {
        void* const entry =
            *(At<void**>(pool, 0x20) + static_cast<unsigned>(*cursor));
        if (entry != nullptr) {
            // The walker, laid out field by field as the original lays it out.
            alignas(4) unsigned char walker[0x18];
            const unsigned inline_count = *Field(entry, 0x08);
            ::nfs::StoreWord(walker, 0x00, 0u);
            ::nfs::StoreWord(walker, 0x04, entry);
            ::nfs::StoreWord(walker, 0x0c, 0u);
            walker[0x10] = 0;
            walker[0x11] = 0;
            ::nfs::StoreWord(walker, 0x14, 0u);
            ::nfs::StoreWord(walker, 0x08, inline_count);

            if (static_cast<int>(inline_count) > 0) {
                walker[0x10] = 1;
                ::nfs::StoreWord(
                    walker, 0x0c,
                    Field(entry, 0x14) + Word(entry, 0x0c));
            }

            void* const chain = At<void*>(entry, 0x00);
            if (chain != nullptr) {
                ::nfs::StoreWord(walker, 0x14,
                                 At<unsigned>(At<void*>(chain, 0x04), 0x00));
                walker[0x10] = 1;
            }

            for (unsigned* element = StepWalker(walker); element != nullptr;
                 element = StepWalker(walker)) {
                const unsigned packed = *element;
                unsigned char* item = nullptr;
                if ((packed >> 16) < 0xa8cu) {
                    void* const record =
                        *(reinterpret_cast<void**>(::nfs::world::CollisionWorld().instancePackTable) + (packed >> 16));
                    if (record != nullptr) {
                        item = At<unsigned char*>(record, 0x08) +
                               (packed & 0xffffu) * 0x40u;
                    }
                }
                if (item == nullptr) {
                    continue;
                }

                const unsigned short kind = Word(item, 0x18);
                if (kind != 0 &&
                    reinterpret_cast<const unsigned char*>(NFS_AT(data_00902160))[kind] ==
                        0) {
                    continue;
                }
                if (At<int>(item, 0x1c) == 0) {
                    continue;
                }
                const unsigned mask = Word(item, 0x12);
                if ((At<unsigned>(self, 0x00) & mask) != 0) {
                    continue;
                }
                const unsigned short stamp = ::nfs::world::CollisionWorld().visitStamp;
                if (At<unsigned short>(item, 0x10) == stamp) {
                    continue;
                }
                At<unsigned short>(item, 0x10) = stamp;

                // Written as a word by the original and read back as a float.
                float radius;
                ::nfs::StoreWord(&radius, 0x00, At<unsigned>(item, 0x3c));

                alignas(4) unsigned char transform[0x40];
                // 0x007632B0 -- thiscall on the item, `ret 0x8`.
                ::nfs::CodeAt<void NFS_THISCALL(void*, void*, unsigned)>(0x007632b0u)(item, transform, 1u);
                // 0x005C8CC0 -- cdecl, transposes in place.
                ::nfs::Named<void(void*)>(&::nfs::math::InvertRigidTransformInPlace)(transform);

                const float* const place =
                    reinterpret_cast<const float*>(transform + 0x30);

                float closest[3];
                ClosestOnSegment(place, segment, reciprocal, delta, closest);

                const long double acrossX =
                    static_cast<long double>(place[0]) - closest[0];
                const long double acrossZ =
                    static_cast<long double>(place[2]) - closest[2];
                const long double spread =
                    acrossZ * acrossZ + acrossX * acrossX;
                if (!(static_cast<long double>(radius) * radius > spread)) {
                    continue;
                }

                if ((item[0x12] & 0x03u) == 0) {
                    const float reach = At<float>(item, 0x14);
                    if (!(static_cast<long double>(place[1]) + reach > low)) {
                        continue;
                    }
                    if (!(static_cast<long double>(place[1]) - reach < high)) {
                        continue;
                    }
                }

                // 0x007822C0 -- thiscall on the sink, `ret 0x4`, taking the
                // address of the slot rather than the item.
                unsigned char* candidate = item;
                ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned char**)>(
                    0x007822c0u)(sink, &candidate);
            }
        }

        ++cursor;
    } while (cursor != At<const int*>(list, 0x04) + At<int>(list, 0x0c));
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00783e50, nfs::world::CollectItemsAlongSegment_783e50);
NFS_DIAGNOSTIC_CODE(0x00783e50, nfs::world::CollectItemsAlongSegment_783e50);
