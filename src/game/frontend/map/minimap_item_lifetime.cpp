#include "game/frontend/legacy/minimap.h"
#include "game/memory/pools/fast_memory.h"
#include "core/hook.h"

namespace nfs::frontend {
void MarkSubtree(void*);

namespace {
// The remaining words contain the item's map position and heading; clearing
// the ring reads only the links and the art object at +8.
struct __attribute__((may_alias)) ItemNode {
    Minimap::ItemLink link;
    void* object;
    unsigned unk_0c[4];
};
static_assert(offsetof(ItemNode, link) == 0);
static_assert(offsetof(ItemNode, object) == 8);
static_assert(sizeof(ItemNode) == 0x1c);
}

unsigned __attribute__((noipa, force_align_arg_pointer)) Minimap::ClearItemElements() {
    ItemLink* const ring = &itemElements;
    ItemLink* node = static_cast<volatile ItemLink*>(ring)->next;
    while (node != ring) {
        void* const object = reinterpret_cast<volatile ItemNode*>(node)->object;
        MarkSubtree(object);
        // Hiding the object can change the item's next link.
        node = static_cast<volatile ItemLink*>(node)->next;
    }

    node = static_cast<volatile ItemLink*>(ring)->next;
    while (node != ring) {
        ItemLink* const next = static_cast<volatile ItemLink*>(node)->next;
        ItemLink* const previous = static_cast<volatile ItemLink*>(node)->previous;
        static_cast<volatile ItemLink*>(previous)->next = next;
        static_cast<volatile ItemLink*>(next)->previous = previous;
        memory::FastMem::Global().Free(node, sizeof(ItemNode), nullptr);
        // Release can change the head; do not continue from the freed node.
        node = static_cast<volatile ItemLink*>(ring)->next;
    }
    return reinterpret_cast<unsigned>(node);
}

unsigned __attribute__((thiscall, noipa, force_align_arg_pointer))
Minimap::ClearItemElementsStorage(Minimap* self) {
    return self->ClearItemElements();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00594e50, nfs::frontend::Minimap::ClearItemElementsStorage);
NFS_DIAGNOSTIC_CODE(0x00594e50, nfs::frontend::Minimap::ClearItemElementsStorage);
