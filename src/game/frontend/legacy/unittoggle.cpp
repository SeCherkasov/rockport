#include "game/frontend/language/language_services.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL CopySelected_510450(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
}  // namespace nfs::stl



// Toggle, zFe.obj.

// A frontend screen's unit toggle from zFe.obj.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x0052A380, 191 bytes. thiscall, one stack word (a byte flag), `ret 0x4`,
// no answer.
//
// A set flag runs 0x00510450 (thiscall, no stack words) first. The word at
// 0x0091CA24 flips to `old == 0`. When +0x24 of the settings at +0x10 of
// the object at 0x0091CF90 is 4, the five words at +0x80 + 0x14 * new of
// those settings go to the record +0x13C points at, and FEngSetLanguageHash
// (0x00525220, cdecl, three words) puts 0x7B070984 plus `word != 0` (the
// word read again) under 0x53BF826D in the package at +0x10.
//
// Then every entry of the bList at +0x2C is visited: the count comes from
// bList::TraversebList (0x0045D3A0, thiscall, `ret 0x4`) with 0 before each
// step and is compared signed, bList::GetNode (0x0045D380, thiscall,
// `ret 0x4`) gives the node, the object sits 4 bytes below it (null for a
// null node, as the original computes it) and its slot +0xC runs with no
// stack words.
using Toggle52a380PlainFn = void NFS_THISCALL(void* self);
using Toggle52a380CountFn = int NFS_THISCALL(void* list, void* node);
using Toggle52a380NodeFn = void* NFS_THISCALL(void* list, int index);

void NFS_THISCALL Toggle_52a380(void* self, unsigned char flag) {
    if (flag != 0) {
        ::nfs::Named<Toggle52a380PlainFn>(&::nfs::frontend::CopySelected_510450)(self);
    }
    const unsigned state = NFS_OBJ(bss_0091CA24) == 0 ? 1u : 0u;
    NFS_OBJ(bss_0091CA24) = state;
    void* const settings = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
    if (At<int>(settings, 0x24) == 4) {
        const unsigned* const source = reinterpret_cast<const unsigned*>(
            Shift(settings, 0x80 + state * 0x14));
        unsigned* const target = At<unsigned*>(self, 0x13c);
        target[0] = source[0];
        target[1] = source[1];
        target[2] = source[2];
        target[3] = source[3];
        target[4] = source[4];
        const unsigned hash =
            0x7b070984u + (NFS_OBJ(bss_0091CA24) != 0 ? 1u : 0u);
        ::nfs::frontend::language::SetObjectTextKey(At<void*>(self, 0x10),
                                                    0x53bf826du, hash);
    }
    void* const list = Shift(self, 0x2c);
    for (int index = 0;
         index < ::nfs::CodeAt<Toggle52a380CountFn>(0x0045d3a0u)(list, nullptr);
         ++index) {
        void* const node = ::nfs::CodeAt<Toggle52a380NodeFn>(0x0045d380u)(list, index);
        void* const object =
            node != nullptr ? static_cast<unsigned char*>(node) - 4 : nullptr;
        using SlotFn = void NFS_THISCALL(void* self);
        reinterpret_cast<SlotFn*>(
            At<void*>(*static_cast<void**>(object), 0xc))(object);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0052a380, nfs::frontend::Toggle_52a380);
NFS_DIAGNOSTIC_CODE(0x0052a380, nfs::frontend::Toggle_52a380);
