#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/render/models/scene_model.h"
#include "game/string/string.h"
#include "game/string/search_operations.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/archives/object_package.h"
#include "game/frontend/original_data/objects.h"
#include "game/string/original_data/objects.h"

#include <cstdint>

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x007A9090 -- find every entry of a global list whose name starts with the
// one given, build an array of records from them, and note which of three
// render passes each one names.
//
// thiscall, `ret 0x4`: one stack argument, the name. Neither caller
// (0x007A9620, 0x007BEED0) reads eax after the `call` -- both overwrite it with
// their next instruction -- so it is `void`.
//
// -- the SEH frame ---------------------------------------------------------
//
// The original opens with the MSVC exception prologue (`push -1`, the scope
// table at 0x00882A07, the old `fs:0`) and moves the try level to 0 and back to
// -1 around the array construction. That frame exists only so that a throw out
// of the element constructor destroys the elements already built. The module is
// `-fno-exceptions`, there is no unwinder beside the game, and nothing on this
// path can throw: the callees are bStrLen, bStrNICmp, a string search, malloc
// -- which answers null and is checked for null right here -- and the vector
// constructor helper. So the frame is left out, and the two try-level stores
// with it.
//
// -- the walk --------------------------------------------------------------
//
// Links are stored at object+4. Compare against the package ring's own
// sentinel before converting a link to its containing object. Native
// 0x007A90C5..0x007A9114 treats a null link as an object at address zero,
// not as the sentinel; the walk keeps the same reads for that case.
//
// A node matches when bStrNICmp of its name at +0xA0 against the argument, over
// the argument's length, answers nought -- a prefix test, since the length is
// the argument's and not the node's. Matches are collected into a local array
// of thirty-two pointers, which is the space the original's frame leaves for
// them, and the count goes into self[0x0C].
//
// -- the array -------------------------------------------------------------
//
//   size = count * 24 + 4
//   block = 0x00652AD0(size)          the allocator thunk -- plain malloc
//   block[0] = count
//   0x007C90A0(block + 4, 0x18, count, 0x00410D20, 0x00410D30)
//
// 0x007C90A0 is the MSVC vector constructor helper: it is `ret 0x14`, stdcall
// with five arguments, and runs the constructor at 0x00410D20 over `count`
// elements of twenty-four bytes each, with 0x00410D30 as the destructor it
// would need on a throw. self[0x10] is the array -- block + 4, or null when the
// allocation failed.
//
// -- the flags -------------------------------------------------------------
//
// For each element in turn: 0x00506AF0 (`ret 4`, thiscall) is called on the
// element with the matched node's +0x10, and then the element's own +0x0C is
// followed to a name at +0xA0 and searched for three strings. Each hit sets the
// element's bit in one of three words:
//
//   "CAST_SHADOW_MAP"  self[0x00]
//   "CURRGEN"          self[0x04]
//   self[0x08]         "NEXTGEN"
//
// self[0x10] is re-read before each of the three, exactly as the original does.
// The shift is `shl eax,cl`, which on x86 takes the count modulo 32; that mask
// is written out because C++ leaves a shift of 32 or more undefined and the
// count comes from a field.

namespace nfs::str {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00461360 -- cdecl, `ret`, two arguments; non-zero when the second is found
// in the first.
inline int Contains(const char* text, const char* pattern) {
    return FindSubstringIgnoringCase(const_cast<char*>(text), pattern) != nullptr;
}

}  // namespace

void NFS_THISCALL GatherPassFlags_7a9090(void* self, const char* name) {
    At<unsigned>(self, 0x0c) = 0;

    const unsigned length = Length(name);

    using Link = file::ObjectPackageListNode;
    const Link* const sentinel = file::ObjectPackage::RetainedListHead();
    const Link* link = sentinel->next;

    void* matches[32];
    while (link != sentinel) {
        const std::uintptr_t object = link != nullptr
            ? reinterpret_cast<std::uintptr_t>(link) - Link::kObjectOffset : 0u;
        if (CompareNoCaseN(reinterpret_cast<const char*>(object + 0xa0u),
                           name, static_cast<int>(length)) == 0) {
            const unsigned taken = At<unsigned>(self, 0x0c);
            matches[taken] = reinterpret_cast<void*>(object);
            At<unsigned>(self, 0x0c) = taken + 1;
        }
        link = reinterpret_cast<const Link*>(object + Link::kObjectOffset)->next;
    }

    const unsigned count = At<unsigned>(self, 0x0c);
    if (count == 0) {
        return;
    }

    unsigned char* const block = static_cast<unsigned char*>(
        ::nfs::memory::runtime::Allocate(count * 0x18u + 4u));

    unsigned char* elements = nullptr;
    if (block != nullptr) {
        *reinterpret_cast<unsigned*>(block) = count;
        elements = block + 4;
        ::nfs::array::ConstructElements(
            elements, 0x18u, static_cast<int>(count),
            &::nfs::render::SceneModel::ResetStorage,
            &::nfs::render::SceneModel::ReleaseStorage);
    }
    At<unsigned char*>(self, 0x10) = elements;

    if (static_cast<int>(At<unsigned>(self, 0x0c)) <= 0) {
        return;
    }

    unsigned offset = 0;
    int index = 0;
    do {
        void* matched = matches[index];
        reinterpret_cast<::nfs::render::SceneModel*>(At<unsigned char*>(self, 0x10) + offset)->Initialize(reinterpret_cast<unsigned>(At<void*>(matched, 0x10)));

        const unsigned bit = 1u << (static_cast<unsigned>(index) & 31u);

        const char* text = reinterpret_cast<const char*>(
            At<void*>(At<unsigned char*>(self, 0x10) + offset, 0x0c));
        if (Contains(text + 0xa0, reinterpret_cast<const char*>(NFS_AT(rdata_008B74E4))) !=
            0) {
            At<unsigned>(self, 0x00) |= bit;
        }

        text = reinterpret_cast<const char*>(
            At<void*>(At<unsigned char*>(self, 0x10) + offset, 0x0c));
        if (Contains(text + 0xa0, reinterpret_cast<const char*>(NFS_AT(rdata_008B74DC))) !=
            0) {
            At<unsigned>(self, 0x04) |= bit;
        }

        text = reinterpret_cast<const char*>(
            At<void*>(At<unsigned char*>(self, 0x10) + offset, 0x0c));
        if (Contains(text + 0xa0, reinterpret_cast<const char*>(NFS_AT(rdata_008B74D4))) !=
            0) {
            At<unsigned>(self, 0x08) |= bit;
        }

        ++index;
        offset += 0x18;
    } while (index < static_cast<int>(At<unsigned>(self, 0x0c)));
}

}  // namespace nfs::str

NFS_BIND_CODE(0x007a9090, nfs::str::GatherPassFlags_7a9090);
NFS_DIAGNOSTIC_CODE(0x007a9090, nfs::str::GatherPassFlags_7a9090);
