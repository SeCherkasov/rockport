#include "game/frontend/packages/fepackage.h"
#include "core/field.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"



// The front-end world map; belongs next to frontend/worldmap.cpp.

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

}  // namespace

// 0x00516AF0 cFEng::FindPackage: thiscall, `ret 0x4`.
// 0x005B8550 FEPackage::FindObjectByHash: thiscall, `ret 0x4`.
// 0x00511D90: thiscall, `ret 0x4`; turns the two floats it is handed into
// map coordinates in place.
using ToMap5315a0Fn = void NFS_THISCALL(void* map, void* position);
// 0x00652AD0: cdecl, one stack word; a jump to operator new 0x007C66D0.
// 0x0052F500: thiscall, `ret 0x18`; the icon constructor, answers this.
using Icon5315a0Fn = void* NFS_THISCALL(void* self, unsigned kind,
                                        void* object, void* mapped,
                                        void* world, unsigned flag,
                                        void* source);

// 0x005315A0, 251 bytes. Adds an icon to the world map. Nothing happens
// unless the hash (second word), the source (third word) and the package
// name at +0x10 are all set, the package is found through the cFEng at
// 0x0091CADC, the object of that hash is found in it and its word +0x18
// is 1. The source's position (+0x10, +0x14) is copied twice as words:
// one copy goes through 0x00511D90 into map coordinates, the other stays.
// A 0x38-byte icon is built (0x0052F500) from the first word, the object,
// both copies, 0 and the source; its link at +4 (or null, when the block
// or the constructor gives none) is appended to the list at +0x154
// (tail at +0x158). The EH frame (0x0086F644) only unwinds. Thiscall,
// `ret 0xc`.
void NFS_THISCALL AddIcon_5315a0(void* self, unsigned kind, unsigned hash,
                                 void* source) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    if (hash == 0 || source == nullptr) {
        return;
    }
    void* const name = At<void*>(at, 0x10);
    if (name == nullptr) {
        return;
    }
    void* const package = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(name));
    if (package == nullptr) {
        return;
    }
    unsigned char* const object = reinterpret_cast<unsigned char*>(
        static_cast<FEPackage*>(package)->FindObjectByHash(hash));
    if (object == nullptr || At<unsigned>(object, 0x18) != 1) {
        return;
    }
    unsigned mapped[2];
    unsigned world[2];
    mapped[0] = At<unsigned>(source, 0x10);
    mapped[1] = At<unsigned>(source, 0x14);
    world[0] = mapped[0];
    world[1] = mapped[1];
    ::nfs::CodeAt<ToMap5315a0Fn>(0x00511d90u)(self, mapped);
    void* const block = ::nfs::memory::runtime::Allocate(0x38u);
    unsigned char* link = nullptr;
    if (block != nullptr) {
        unsigned char* const icon = static_cast<unsigned char*>(
            ::nfs::CodeAt<Icon5315a0Fn>(0x0052f500u)(
                block, kind, object, mapped, world, 0u, source));
        if (icon != nullptr) {
            link = icon + 4;
        }
    }
    link = ::nfs::Opaque(link);
    unsigned char* const head = at + 0x154;
    unsigned char* const tail = At<unsigned char*>(at, 0x158);
    At<unsigned char*>(tail, 0x0) = link;
    At<unsigned char*>(head, 0x4) = link;
    At<unsigned char*>(link, 0x4) = tail;
    At<unsigned char*>(link, 0x0) = head;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005315a0, nfs::frontend::AddIcon_5315a0);
NFS_DIAGNOSTIC_CODE(0x005315a0, nfs::frontend::AddIcon_5315a0);
