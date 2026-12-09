#include "game/sim/object_index_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x00419910 -- the scan that hands the two bodies above it the object they
// read attributes out of.
//
// Convention.  The body opens `push ecx` and closes `pop ecx` with a bare
// `ret` at 0x00419A30, so nothing is cleaned for a caller: cdecl.  That lone
// `push ecx` is not an argument either, it is MSVC taking four bytes of stack
// for one local; after the four register saves that follow it the slot is
// reached as [esp+0x10], and it is written 0 at 0x00419925 before anything
// reads it.  No incoming frame slot is touched anywhere in the body, so the
// argument count is nought -- and at cdecl that is safe to state, because the
// caller cleans whatever it pushed.  ecx, edx and eax are all written before
// they are read, so there is no register argument outside the convention and
// no thunk from core/preserve.h is wanted.
//
// Answer.  Not a word: both callers take it as a pointer and dereference it.
// 0x00419A40 does `mov ecx,[ebx+0x8]` and hands that to Attrib_ArrayGetCount
// (0x00452940) at 0x00419A6B; 0x00419AE0 does the same at 0x00419B07.  Both
// also test it against zero first and return early -- `xor al,al` at
// 0x00419A4D, `xor eax,eax` at 0x00419AF3 -- so a null answer is an ordinary
// outcome of this function and not a failure it is expected to avoid.  The
// answer is `void*`.  Nothing here touches the coprocessor, so the width rule
// does not apply.
//
// What it does.  It walks two global arrays of pointers, in order:
//
//   0x0092CD7C base, 0x0092CD84 count -- the list math/forwardspan.cpp takes
//   its first entry from;
//   0x0092CF5C base, 0x0092CF64 count -- the list
//   race/gcharacterisnolongeruseful.cpp walks in OnCourse_5EB800.
//
// Both arrays are re-read from their globals on EVERY turn: the end is
// recomputed at 0x00419985 and 0x00419A11 out of a freshly loaded base and a
// freshly loaded count, not carried in a register from the entry test.  That
// is written out the same way here rather than hoisted, because a body called
// from these lists is free to add to them.
//
// Each element of either array is an object whose +0x04 is a sorted map of
// eight-byte pairs, keyed by the ADDRESS of a class's own TypeName function --
// the same map and the same kind of key attrib/paramblocks.cpp describes.  The
// map is searched with 0x005D59F0, which is ours (nfs::stl::SortedFindValue8),
// so the call is CodeAt and not OriginalAt.  Two keys are asked for:
//
//   0x004037E0 -- the block the answer comes out of, through its vtable slot
//                 +0x10;
//   0x00403700 -- a sibling block, asked its vtable slot +0xA0 for a flag.
//
// Both are real vtables -- `mov edx,[eax]; mov ecx,eax; call [edx+0xA0]` at
// 0x00419956 -- so the object goes in ecx and there are two dereferences, not
// one.  Neither key is ever called; they are class identities, as
// msvc/ownersearch.cpp sets out at length.
//
// The choice between candidates is the whole of the body, and it is two rules
// standing on the one byte `bl`:
//
//   bl is `setne` of the +0xA0 answer (0x00419966, 0x004199F7).  The flags it
//   reads come from the `test eax,eax` two instructions earlier; the
//   `mov eax,[esp+0x10]` between them loads the accumulator and does not touch
//   flags, which is why the original can afford to put it there.
//   * an element is taken when the accumulator is still empty OR bl is set
//     (0x0041996B / 0x0041996F, and the same pair at 0x004199FC);
//   * a taken element with bl set ends the function outright -- `jne 0x419A27`
//     at 0x0041997F jumps clean out of both loops to the epilogue.
//
// So: the first candidate wins by default, and a flagged candidate found later
// overrules it and stops the scan.  bl is only ever read on a path that has
// just written it, so its value does not carry between turns.
//
// The second loop has one gate the first does not: slot +0x58 of the element
// itself is asked first (0x004199B7) and the element is skipped when the
// answer is 0 or 6 (0x004199BC, 0x004199C1).  What those two numbers name is
// not established here, so they are written as the numbers they are.
//
// There is no null-argument refusal to carry over: the function takes no
// arguments.  It writes to no object, so there are no write bounds to match
// and no field is written under one type and read under another.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A real vtable: the object's first word is the table, and the object goes in
// ecx.  All three indirect calls of the original are of this shape.
template <class Fn>
inline Fn* Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn*>(table[offset / 4]);
}

// 0x005D59F0, thiscall, one stack argument, `ret 0x4`; ours,
// nfs::stl::SortedFindValue8.
using SortedFindFn = void* NFS_THISCALL(void* map, unsigned key);

// Slot +0x10 of the 0x004037E0 block: the object the callers read attributes
// out of.  Slot +0xA0 of the 0x00403700 block: the flag the choice turns on.
// Slot +0x58 of a second-list element: the gate value compared with 0 and 6.
using HolderFn = void* NFS_THISCALL(void* block);
using FlagFn = unsigned NFS_THISCALL(void* block);
using KindFn = unsigned NFS_THISCALL(void* element);

constexpr unsigned kHolderKey = 0x004037e0u;
constexpr unsigned kFlagKey = 0x00403700u;

constexpr auto kFirstBase = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)); };
constexpr auto kFirstCount = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u)); };
constexpr auto kSecondBase = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(6u)); };
constexpr auto kSecondCount = [] { return ::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(6u)); };

// The shared half of both loops: look the two blocks up in one element's map,
// and answer whether the scan is finished.  `holder` is the accumulator and is
// left alone when this element is not taken.
inline bool Consider(void* element, void*& holder) {
    void* const map = At<void*>(element, 0x04);

    void* const block = ::nfs::Named<SortedFindFn>(&::nfs::stl::SortedFindValue8)(map,
        CodeAddress(kHolderKey));
    if (block == nullptr) {
        return false;
    }

    void* const sibling = ::nfs::Named<SortedFindFn>(&::nfs::stl::SortedFindValue8)(map,
        CodeAddress(kFlagKey));
    if (sibling == nullptr) {
        return false;
    }

    const bool marked = Slot<FlagFn>(sibling, 0xa0)(sibling) != 0;
    if (holder != nullptr && !marked) {
        return false;
    }

    holder = Slot<HolderFn>(block, 0x10)(block);
    return marked;
}

}  // namespace

void* GetGlobalPursuitLevelAttrib() {
    void* holder = nullptr;

    {
        void** cursor = Global<void**>(NFS_LOCATION_ADDRESS(kFirstBase));
        while (cursor != Global<void**>(NFS_LOCATION_ADDRESS(kFirstBase)) + Global<unsigned>(NFS_LOCATION_ADDRESS(kFirstCount))) {
            if (Consider(*cursor, holder)) {
                return holder;
            }
            cursor += 1;
        }
    }

    {
        void** cursor = Global<void**>(NFS_LOCATION_ADDRESS(kSecondBase));
        while (cursor != Global<void**>(NFS_LOCATION_ADDRESS(kSecondBase)) + Global<unsigned>(NFS_LOCATION_ADDRESS(kSecondCount))) {
            void* const element = *cursor;
            const unsigned kind = Slot<KindFn>(element, 0x58)(element);
            if (kind != 0u && kind != 6u) {
                if (Consider(element, holder)) {
                    return holder;
                }
            }
            cursor += 1;
        }
    }

    return holder;
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00419910, nfs::attrib::GetGlobalPursuitLevelAttrib);
NFS_DIAGNOSTIC_CODE(0x00419910, nfs::attrib::GetGlobalPursuitLevelAttrib);
