#include "game/world/scenery/scenery_camera_position.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include "game/world/streaming/streamed_member_buckets.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::stl {
}  // namespace nfs::stl



// GetClosestRegionInView, zTrack.obj.

// 0x0072A760, 411 bytes. cdecl -- both exits are a bare `ret` -- and three
// stack words, read as [ebp+0x8], [ebp+0xc] and [ebp+0x10]. One caller,
// 0x0072AAC0. The answer is in eax: the entry it settled on, or nought.
//
// The frame is the aligned kind (`and esp,0xfffffff0`), so every [esp+K]
// below is counted from the aligned base and not from the entry stack.
//
// Three parts.
//
// First (0x0072A76E..0x0072A78F) the reference point is published into
// 0x009A3B40..0x009A3B48 out of the triple at +0x40 of the block the first
// argument keeps at +0x40. The first word is moved with `mov` and the other
// two through the register stack (`fld`/`fstp` at 0x0072A771, 0x0072A783 and
// 0x0072A78F). That difference is kept: a word that has been through the
// coprocessor is not the same word, and a signalling not-a-number comes out
// of it quiet.
//
// The three words at +0x50, +0x54 and +0x58 of that same block are the
// direction the search is measured against. They are moved as words into the
// frame and only ever multiplied afterwards, so they are carried here as the
// four bytes they are.
//
// Then 0x00462830 is asked to put the list at 0x009AA3C0 in order with the
// comparison at 0x00729F30 -- thiscall, one stack word, `ret 0x4`, and the
// object is the list head itself. 0x00729F30 is an address of code handed
// over as a value, which is why it is written as a literal and not called.
//
// Second, four refusals in a row (0x0072A7C2 through 0x0072A800): the link at
// +0x44 of the first argument standing at the field itself, the link being
// nought, the owner four bytes below it being nought, vtable slot +0x10 of
// that owner answering nought, and the sorted list being empty. `lea
// ecx,[eax-0x4]` is the header step MSVC writes for a node whose object
// begins before it, and the test that follows is the original's own.
//
// Third, the walk. For every entry the difference from the reference point is
// taken, rounded into three words, normalised by 0x0045F490 (cdecl, the
// destination first and the source second), and dotted with the direction.
// `test ah,0x41` with `jne` at 0x0072A88A keeps only a strictly positive dot,
// so an entry behind the reference point and a not-a-number are both passed
// over. The distance is then the length of the unnormalised difference, and
// `test ah,0x5` with `jp` at 0x0072A8B3 keeps it only while it is strictly
// below the best so far -- which starts at 0x47C34F80, a hundred thousand.
//
// Both survivors are rounded by their stores and not before: the distance
// into the running best and the dot into the caller's word. The summation
// order of the dot is the original's (third, first, second) and that of the
// square (dz, dy, dx); neither is the order they would fall into on their
// own.

namespace nfs::world {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

inline long double Wide(float value) { return value; }

inline float FromBits(unsigned bits) { return __builtin_bit_cast(float, bits); }

// 0x00462830 -- thiscall, one stack word, `ret 0x4`. The word is the
// comparison it calls through `call DWORD PTR [esp+0x1c]`.
using SortFn = void NFS_THISCALL(void* head, void* compare);

// Slot +0x10 of the owner behind the link at +0x44. Double dereference at
// 0x0072A7DD, no stack word.
using AskFn = void* NFS_THISCALL(void* self);

// 0x0045F490 -- cdecl, two words, bare `ret`; writes the unit vector of the
// second triple into the first and (1,0,0) when the length is nought.
using NormaliseFn = void(float* unit, const float* source);

}  // namespace

void* GetClosestRegionInView(void* self, void* out_position, float* out_dot) {
    void* const block = At<void*>(self, 0x40u);
    ::nfs::StoreWordAt(reinterpret_cast<std::uintptr_t>(&::nfs::world::PublishedSceneryCameraPosition().x), At<unsigned>(block, 0x40u));
    ::nfs::world::PublishedSceneryCameraPosition().y =
        static_cast<float>(Wide(At<float>(block, 0x44u)));
    ::nfs::world::PublishedSceneryCameraPosition().z =
        static_cast<float>(Wide(At<float>(block, 0x48u)));

    void* const again = At<void*>(self, 0x40u);
    unsigned forward[3];
    forward[0] = At<unsigned>(again, 0x50u);
    forward[1] = At<unsigned>(again, 0x54u);
    forward[2] = At<unsigned>(again, 0x58u);

    auto* const head = &streamed_member_buckets::Heads()[8];
    ::nfs::CodeAt<SortFn>(0x00462830u)(head, CodeAddress<void*>(0x00729f30u));

    unsigned char* const link = At<unsigned char*>(self, 0x44u);
    if (link == &At<unsigned char>(self, 0x44u) || link == nullptr) {
        return nullptr;
    }
    unsigned char* const owner = link - 4u;
    if (owner == nullptr) {
        return nullptr;
    }
    if (reinterpret_cast<AskFn*>(VtableOf(owner)[0x10 / 4])(owner) == nullptr) {
        return nullptr;
    }

    auto* cursor = reinterpret_cast<unsigned char*>(head->next);
    unsigned char* best = nullptr;
    float nearest = FromBits(0x47c34f80u);
    if (cursor == reinterpret_cast<unsigned char*>(head)) {
        return nullptr;
    }

    do {
        float difference[3];
        difference[0] = static_cast<float>(Wide(At<float>(cursor, 0x58u)) -
                                           ::nfs::world::PublishedSceneryCameraPosition().x);
        difference[1] = static_cast<float>(Wide(At<float>(cursor, 0x5cu)) -
                                           ::nfs::world::PublishedSceneryCameraPosition().y);
        difference[2] = static_cast<float>(Wide(At<float>(cursor, 0x60u)) -
                                           ::nfs::world::PublishedSceneryCameraPosition().z);

        float unit[3];
        ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(unit, difference);

        const long double dot = Wide(unit[2]) * FromBits(forward[2]) +
                                Wide(unit[0]) * FromBits(forward[0]) +
                                Wide(unit[1]) * FromBits(forward[1]);
        if (dot > NFS_OBJ(sharedFloatZero)) {
            const long double span =
                Wide(difference[2]) * difference[2] +
                Wide(difference[1]) * difference[1] +
                Wide(difference[0]) * difference[0];
            const long double length = ::nfs::SquareRoot(span);
            if (length < nearest) {
                nearest = static_cast<float>(length);
                best = cursor;
                *out_dot = static_cast<float>(dot);
            }
        }
        cursor = At<unsigned char*>(cursor, 0u);
    } while (cursor != reinterpret_cast<unsigned char*>(head));

    if (best == nullptr) {
        return nullptr;
    }
    ::nfs::StoreWord(out_position, 0u, At<unsigned>(best, 0x58u));
    ::nfs::StoreWord(out_position, 4u, At<unsigned>(best, 0x5cu));
    ::nfs::StoreWord(out_position, 8u, At<unsigned>(best, 0x60u));
    return best;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0072a760, nfs::world::GetClosestRegionInView);
NFS_DIAGNOSTIC_CODE(0x0072a760, nfs::world::GetClosestRegionInView);
