#include "core/hook.h"
#include "game/frontend/widgets/feobject.h"
#include "core/original.h"
#include "game/frontend/legacy/hudelement.h"

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005793F0 -- this in ecx, two words on the stack, `ret 8`.
//
// The region keeps two mask pairs: the pair it was built with at +0x18 and
// +0x1C, and the pair it was last asked about at +0x20 and +0x24. The two
// arguments become the second pair, and whether ANY bit survives the `and`
// against the first pair decides which of the two walks every child gets.
//
// The children hang off the circular list whose head is the two words at +0x8:
// each node carries its next at +0x0 and the widget itself at +0x8, and the
// walk stops when the link comes back round to the head. An empty list is the
// head pointing at itself and costs nothing.
//
// The order below is the original's: the second pair is written between the
// two halves of the test, not before or after both.
void NFS_THISCALL RemaskChildren_5793f0(void* self, unsigned first,
                                        unsigned second) {
    auto* const hudelement = static_cast<HudElement*>(self);
    const unsigned held = hudelement->field_18 & first;
    hudelement->field_20 = first;
    const unsigned mixed = held | (hudelement->field_1c & second);
    hudelement->field_24 = second;

    const bool anyLeft = mixed != 0u;

    void* const head = static_cast<unsigned char*>(self) + 0x8;
    void* node = hudelement->field_8;
    while (node != head) {
        FEObject* const widget = At<FEObject*>(node, 0x8);
        if (anyLeft) {
            FEObject::ShowTree(widget);
        } else {
            FEObject::HideTree(widget);
        }
        node = At<void*>(node, 0x0);
    }
}


}  // namespace nfs::frontend

NFS_BIND_CODE(0x005793f0, nfs::frontend::RemaskChildren_5793f0);
NFS_DIAGNOSTIC_CODE(0x005793f0, nfs::frontend::RemaskChildren_5793f0);
