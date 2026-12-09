#include "game/frontend/widgets/page_child_lifecycle.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/map/world_map_screen.h"

namespace nfs::frontend {
namespace {

using ChildNotification = void NFS_THISCALL(FEPageChildPrefix*);
using DeleteChild = void NFS_THISCALL(FEPageChildPrefix*, unsigned);

volatile FEPageChildPrefix* ChildFields(FEPageChildPrefix* item) {
    return item;
}

}  // namespace

void WorldMapScreen::NotifyChildrenForRelease() {
    auto* const head = reinterpret_cast<FEPageChildLink*>(&iconHead);
    auto* const ring = static_cast<volatile FEPageChildLink*>(head);
    FEPageChildPrefix* const sentinel = PageChildFromLink(head);
    FEPageChildPrefix* item = PageChildFromLink(ring->next);
    while (item != sentinel) {
        // Each callback can change the table; the selected item remains held.
        unsigned table = ChildFields(item)->table;
        auto* const first = reinterpret_cast<ChildNotification* volatile*>(table);
        first[5](item);
        table = ChildFields(item)->table;
        auto* const second = reinterpret_cast<ChildNotification* volatile*>(table);
        second[6](item);
        item = PageChildFromLink(ChildFields(item)->links.next);
    }
}

void WorldMapScreen::DestroyReleasedChildren() {
    auto* const head = reinterpret_cast<FEPageChildLink*>(&iconHead);
    auto* const ring = static_cast<volatile FEPageChildLink*>(head);
    FEPageChildLink* link = ring->next;
    while (link != head) {
        auto* const selected = static_cast<volatile FEPageChildLink*>(link);
        FEPageChildLink* const next = selected->next;
        FEPageChildLink* const previous = selected->previous;
        static_cast<volatile FEPageChildLink*>(previous)->next = next;
        static_cast<volatile FEPageChildLink*>(next)->previous = previous;

        // Unlink both directions before the deleting callback. No poisoning or
        // count update belongs to this circular-ring protocol.
        auto* const item = reinterpret_cast<FEPageChildPrefix*>(
            reinterpret_cast<std::uintptr_t>(link) - 4u);
        if (item != nullptr) {
            const unsigned table = ChildFields(item)->table;
            auto* const destroy = reinterpret_cast<DeleteChild* volatile*>(table);
            destroy[0](item, 1u);
        }
        link = ring->next;
    }
}

void WorldMapScreen::MarkMenuChildrenForReset() {
    auto* const head = reinterpret_cast<FEPageChildLink*>(&menu.itemHead);
    auto* const ring = static_cast<volatile FEPageChildLink*>(head);
    FEPageChildPrefix* const sentinel = PageChildFromLink(head);
    FEPageChildPrefix* item = PageChildFromLink(ring->next);
    while (item != sentinel) {
        reinterpret_cast<volatile unsigned char*>(item)[0x49] = 1;
        item = PageChildFromLink(ChildFields(item)->links.next);
    }
}

// Native 5305B0 has ECX self and no stack arguments. Its terminal jump is the
// accepted void ClearItems operation (588C90); no incidental EAX value is an API.
void NFS_THISCALL WorldMapScreen::ReleaseChildren(WorldMapScreen* self) {
    self->NotifyChildrenForRelease();
    self->DestroyReleasedChildren();
    self->MarkMenuChildrenForReset();
    self->menu.ClearItems();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005305b0, nfs::frontend::WorldMapScreen::ReleaseChildren);
NFS_DIAGNOSTIC_CODE(0x005305b0, nfs::frontend::WorldMapScreen::ReleaseChildren);
