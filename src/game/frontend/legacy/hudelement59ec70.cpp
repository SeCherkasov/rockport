#include "game/frontend/packages/fepackage.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::str {
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// Construct, zFe2.obj.

// A HUD element constructor from zFe2.obj (built from 0x005A6600).

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* Shift(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x0059EC70, 222 bytes. HUD element constructor, the sibling of
// 0x0059E620. thiscall, three stack words (the COM list, the package, an
// unread third), `ret 0xC`, answers this.
//
// The inline element base is the same (vtable 0x008A1E80, empty list at
// +0x8, package at +0x10, words cleared, byte +0x28 cleared) with mask
// 0x20 at +0x18. The interface at +0x30 carries the list at +0x34 and
// joins it through _IList::Add (0x005D7930, thiscall, `ret 0x8`) under
// 0x00565880; 0x00890970 and 0x008A0418 are dead stores. The final
// vtables are 0x008A2280 (+0x0) and 0x008A2278 (+0x30); the byte +0x3C and
// the words +0x40 and +0x44 are cleared.
//
// FEngFindImage (0x005251A0, cdecl, two words) looks FEHashUpper(0x008A2268)
// (0x005AF1C0, cdecl) up in the package (read after the hash); a found
// image goes at the tail of +0x8 in a node from bPNode::Malloc (0x00466410,
// cdecl, no words) - a failed allocation links null, as the original does -
// and is kept at +0x38 either way.
using Hud59ec70AddFn = void* NFS_THISCALL(void* list, unsigned key,
                                          void* value);
using Hud59ec70HashFn = unsigned(const char* text);

void* NFS_THISCALL Construct_59ec70(void* self, void* list, void* package,
                                    unsigned) {
    void* const head = Shift(self, 0x8);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x0) = head;
    At<void*>(head, 0x4) = head;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x20;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    void* const face = Shift(self, 0x30);
    At<unsigned>(face, 0x0) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(face, 0x4) = list;
    ::nfs::CodeAt<Hud59ec70AddFn>(0x005d7930u)(list, CodeAddress(0x00565880u), face);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2278, 0x8);
    At<unsigned>(face, 0x0) = NFS_AT(rdata_008A2278);
    At<unsigned char>(self, 0x3c) = 0;
    At<unsigned>(self, 0x40) = 0;
    At<unsigned>(self, 0x44) = 0;

    const unsigned hash = ::nfs::Named<Hud59ec70HashFn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A2268)));
    void* const found =
        FEPackage::FindCurrentObjectByHash(
            static_cast<const char*>(At<void*>(self, 0x10)), hash, FEObjectKind::Image);
    if (found != nullptr) {
        void* const node = ::nfs::memory::PooledListNodes::Allocate();
        if (node != nullptr) {
            At<void*>(node, 0x8) = found;
        }
        void* const tail = At<void*>(head, 0x4);
        At<void*>(tail, 0x0) = node;
        At<void*>(head, 0x4) = node;
        At<void*>(node, 0x4) = tail;
        At<void*>(node, 0x0) = head;
    }
    At<void*>(self, 0x38) = found;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059ec70, nfs::frontend::Construct_59ec70);
NFS_DIAGNOSTIC_CODE(0x0059ec70, nfs::frontend::Construct_59ec70);
