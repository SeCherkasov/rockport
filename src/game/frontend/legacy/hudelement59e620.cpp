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
namespace nfs::sweep22 {
}  // namespace nfs::sweep22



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

// 0x0059E620, 264 bytes. HUD element constructor. thiscall, three stack
// words (the COM list, the package, an unread third), `ret 0xC`, answers
// this. Frame arithmetic: the package is `[esp+0x18]` under four words of
// EH frame, the list `[esp+0x24]` under four more pushes.
//
// The element base is inline: vtable 0x008A1E80, the empty circular list
// at +0x8 (both links to itself), the package at +0x10, mask 0x40 at
// +0x18, words +0x1C..+0x24 and byte +0x28 cleared. The interface at +0x30
// carries the list at +0x34 and joins it through _IList::Add (0x005D7930,
// thiscall, `ret 0x8`) under 0x00565350; its vtables 0x00890970 and
// 0x008A0300 are dead stores. The final vtables are 0x008A2168 (+0x0) and
// 0x008A2160 (+0x30); +0x38 is cleared and the byte +0x3C set.
//
// 0x0058BBD0 (thiscall, `ret 0x4`) gets FEHashUpper(0x008A2170) (0x005AF1C0,
// cdecl). FEngFindObject (0x00524850, cdecl, two words) on the package
// fills +0x40 with 0x008A2148 and then finds 0x008A2138 (package read
// again); when that one is found, a node from bPNode::Malloc (0x00466410,
// cdecl, no words) carries it at +0x8 and goes at the tail of +0x8 - a
// failed allocation links null, as the original does. It is kept at +0x44
// either way.
using Hud59e620AddFn = void* NFS_THISCALL(void* list, unsigned key,
                                          void* value);
using Hud59e620HashFn = unsigned(const char* text);
using Hud59e620ExpandFn = void NFS_THISCALL(void* self, unsigned hash);

void* NFS_THISCALL Construct_59e620(void* self, void* list, void* package,
                                    unsigned) {
    void* const head = Shift(self, 0x8);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A1E80);
    At<void*>(head, 0x0) = head;
    At<void*>(head, 0x4) = head;
    At<void*>(self, 0x10) = package;
    At<unsigned>(self, 0x18) = 0x40;
    At<unsigned>(self, 0x1c) = 0;
    At<unsigned>(self, 0x20) = 0;
    At<unsigned>(self, 0x24) = 0;
    At<unsigned char>(self, 0x28) = 0;
    void* const face = Shift(self, 0x30);
    At<unsigned>(face, 0x0) = NFS_AT(sharedUnitAndBaseInterface, 0x4);
    At<void*>(face, 0x4) = list;
    ::nfs::CodeAt<Hud59e620AddFn>(0x005d7930u)(list, CodeAddress(0x00565350u), face);
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008A2160, 0x8);
    At<unsigned>(face, 0x0) = NFS_AT(rdata_008A2160);
    At<unsigned>(self, 0x38) = 0;
    At<unsigned char>(self, 0x3c) = 1;

    ::nfs::CodeAt<Hud59e620ExpandFn>(0x0058bbd0u)(
        self, ::nfs::Named<Hud59e620HashFn>(&::nfs::str::HashUpperUnsigned)(
                  reinterpret_cast<const char*>(NFS_AT(rdata_008A2170))));
    void* const first = At<void*>(self, 0x10);
    At<void*>(self, 0x40) = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(first),
        ::nfs::Named<Hud59e620HashFn>(&::nfs::str::HashUpperUnsigned)(
                   reinterpret_cast<const char*>(NFS_AT(rdata_008A2148))));
    const unsigned hash = ::nfs::Named<Hud59e620HashFn>(&::nfs::str::HashUpperUnsigned)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A2138)));
    void* const found =
        FEPackage::FindCurrentObjectByHash(static_cast<const char*>(At<void*>(self, 0x10)), hash);
    if (found != nullptr) {
        void* node = ::nfs::memory::PooledListNodes::Allocate();
        if (node != nullptr) {
            At<void*>(node, 0x8) = found;
        } else {
            node = nullptr;
        }
        void* const tail = At<void*>(head, 0x4);
        At<void*>(tail, 0x0) = node;
        At<void*>(head, 0x4) = node;
        At<void*>(node, 0x4) = tail;
        At<void*>(node, 0x0) = head;
    }
    At<void*>(self, 0x44) = found;
    return self;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0059e620, nfs::frontend::Construct_59e620);
NFS_DIAGNOSTIC_CODE(0x0059e620, nfs::frontend::Construct_59e620);
