#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "core/hook.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/frontend/widgets/icon_scroller.h"

#include "core/original.h"
#include "game/input/controller.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void SetFlagById_515f20(void* page, unsigned id, unsigned char enabled);
void MarkSubtree(void* node);
void ClearSubtree(void* node);
void SelectEntryByKey(void* node, const void* key, char clear);

bool IconScroller::Select(void* entry) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Index = int NFS_THISCALL(void*, void*);
    using Current = void(void*, unsigned);
    const int index = Slot<Index>(this, 0x24)(this, entry);
    if (index < 0 || index >= fields->itemCount) {
        return false;
    }
    void* const first = fields->firstLink;
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    void* node = Record(first);
    while (node != Record(ring)) {
        void* const child = Item(node)->image;
        const unsigned key = At<Word>(child, 0x10);
        void* const page = fields->package;
        SetFlagById_515f20(page, key, 0);
        node = Record(Item(node)->next);
    }
    if (Item(entry)->disabled != 0) {
        return false;
    }
    void* const page = fields->package;
    fields->selected = entry;
    void* child = Item(entry)->image;
    unsigned key = At<Word>(child, 0x10);
    SetFlagById_515f20(page, key, 1);
    void* const current = fields->selected;
    child = Item(current)->image;
    key = At<Word>(child, 0x10);
    void* const freshPage = fields->package;
    CodeAt<Current>(0x00515e90u)(freshPage, key);
    fields->selectedIndex = Slot<Index>(this, 0x24)(this, entry);
    return true;
}

int IconScroller::IndexOf(void* target) {
    if (target == nullptr) {
        return -1;
    }
    auto* const fields = static_cast<volatile IconScroller*>(this);
    void* const first = fields->firstLink;
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    void* node = Record(first);
    unsigned index = 1;
    for (;;) {
        if (node == Record(ring)) {
            return -1;
        }
        if (node == target) {
            break;
        }
        node = Record(Item(node)->next);
        ++index;
    }
    const int half = fields->windowCount / 2;
    return Signed(index - static_cast<unsigned>(half));
}

void IconScroller::Scroll(int direction) {
    ScrollArgument(direction);
}

void IconScroller::ScrollArgument(const int& argument) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Count = int NFS_THISCALL(const void*, const void*);
    using Announce = void NFS_THISCALL(void*, void*);
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    const int count = CodeAt<Count>(0x0045d3a0u)(ring, nullptr);
    if (Signed(static_cast<unsigned>(count) - static_cast<unsigned>(fields->windowCount)) < 1) {
        return;
    }
    const int direction = static_cast<const volatile int&>(argument);
    void* const current = fields->selected;
    void* node = current;
    bool foundEnabled = false;
    if (direction == -1 || direction == 1) {
        void* const boundary = direction == -1 ? fields->beforeWindow : fields->afterWindow;
        const unsigned boundaryOffset = direction == -1 ? 4u : 8u;
        const unsigned stepOffset = direction == -1 ? 8u : 4u;
        void* const endpoint = Record(At<void*>(boundary, boundaryOffset));
        if (node != endpoint) {
            do {
                node = Record(At<void*>(node, stepOffset));
                if (Item(node)->disabled == 0) {
                    foundEnabled = true;
                    break;
                }
            } while (node != endpoint);
        }
    }
    if (!foundEnabled && Item(node)->disabled != 0) {
        return;
    }
    if (node == current) {
        return;
    }
    Slot<Announce>(this, 0x28)(this, node);
    fields->selectionDirty = 1;
}

void IconScroller::ScrollWrapped(int direction) {
    ScrollWrappedArgument(direction);
}

void IconScroller::ScrollWrappedArgument(const int& argument) {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Count = int NFS_THISCALL(const void*, const void*);
    using Announce = void NFS_THISCALL(void*, void*);
    void* const ring = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 4u);
    const int count = CodeAt<Count>(0x0045d3a0u)(ring, nullptr);
    if (Signed(static_cast<unsigned>(count) - static_cast<unsigned>(fields->windowCount)) < 1) {
        return;
    }
    const int direction = static_cast<const volatile int&>(argument);
    void* const current = fields->selected;
    void* node = current;
    if (direction == -1) {
        void* const before = fields->beforeWindow;
        void* const endpoint = Record(At<void*>(before, 4));
        do {
            void* const from = node == endpoint ? fields->afterWindow : node;
            node = Record(At<void*>(from, 8));
        } while (Item(node)->disabled != 0);
    } else if (direction == 1) {
        void* const after = fields->afterWindow;
        void* const endpoint = Record(At<void*>(after, 8));
        do {
            void* const from = node == endpoint ? fields->beforeWindow : node;
            node = Record(At<void*>(from, 4));
        } while (Item(node)->disabled != 0);
    }
    if (Item(node)->disabled != 0 || node == current) {
        return;
    }
    Slot<Announce>(this, 0x28)(this, node);
    fields->selectionDirty = 1;
}

bool IconScroller::ProcessPointer() {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    using Inside = bool(unsigned, unsigned, void*);
    using Step = void NFS_THISCALL(void*, int);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x34u))->UpdatePointer();
    if (!input::controller::MousePointerEnabled() || fields->hitRegion == nullptr) {
        return false;
    }
    unsigned cursor[2];
    ::nfs::frontend::FrontendCursor::ReadPosition(reinterpret_cast<float*>(&cursor[1]),
        reinterpret_cast<float*>(&cursor[0]));
    void* const region = fields->hitRegion;
    const unsigned x = cursor[1];
    const unsigned y = cursor[0];
    if (!CodeAt<Inside>(0x0054e760u)(x, y, region)) {
        return false;
    }
    float wheel;
    FrontendCursor::ReadWheel(&wheel);
    unsigned message;
    int direction;
    if (Load(wheel) < 0.0L) {
        message = 0x039feffdu;
        direction = 1;
    } else if (Load(wheel) > 0.0L) {
        message = 0x0018c32au;
        direction = -1;
    } else {
        return true;
    }
    void* const page = fields->package;
    void* const engine = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(engine), message,
        static_cast<const char*>(static_cast<const void*>(page)), 0);
    const unsigned slot = fields->wrap != 0 ? 0x38u : 0x34u;
    Slot<Step>(this, slot)(this, direction);
    return true;
}

void IconScroller::UpdateArrows() {
    auto* const fields = static_cast<volatile IconScroller*>(this);
    void* const first = fields->firstLink;
    void* const current = fields->selected;
    if (current == Record(first)) {
        void* const arrow = fields->firstArrow;
        MarkSubtree(arrow);
        SelectEntryByKey(arrow, reinterpret_cast<const void*>(0x0016a259u), 1);
        return;
    }
    if (current == Record(fields->lastLink)) {
        void* const arrow = fields->lastArrow;
        MarkSubtree(arrow);
        SelectEntryByKey(arrow, reinterpret_cast<const void*>(0x0016a259u), 1);
        return;
    }
    void* const firstArrow = fields->firstArrow;
    ClearSubtree(firstArrow);
    SelectEntryByKey(firstArrow, reinterpret_cast<const void*>(0x001ca7c0u), 1);
    void* const lastArrow = fields->lastArrow;
    ClearSubtree(lastArrow);
    SelectEntryByKey(lastArrow, reinterpret_cast<const void*>(0x001ca7c0u), 1);
}

bool NFS_THISCALL IconScroller::SelectStorage(IconScroller* scroller, void* entry) {
    void* const volatile held = entry;
    return scroller->Select(held);
}

int NFS_THISCALL IconScroller::IndexOfStorage(IconScroller* scroller, void* target) {
    return scroller->IndexOf(target);
}

void NFS_THISCALL IconScroller::ScrollStorage(IconScroller* scroller, int direction) {
    scroller->ScrollArgument(direction);
}

void NFS_THISCALL IconScroller::ScrollWrappedStorage(IconScroller* scroller, int direction) {
    scroller->ScrollWrappedArgument(direction);
}

bool NFS_THISCALL IconScroller::ProcessPointerStorage(IconScroller* scroller) {
    return scroller->ProcessPointer();
}

void NFS_THISCALL IconScroller::UpdateArrowsStorage(IconScroller* scroller) {
    scroller->UpdateArrows();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005878c0, nfs::frontend::IconScroller::SelectStorage);
NFS_DIAGNOSTIC_CODE(0x005878c0, nfs::frontend::IconScroller::SelectStorage);
NFS_BIND_CODE(0x00587980, nfs::frontend::IconScroller::IndexOfStorage);
NFS_DIAGNOSTIC_CODE(0x00587980, nfs::frontend::IconScroller::IndexOfStorage);
NFS_BIND_CODE(0x005879f0, nfs::frontend::IconScroller::ScrollStorage);
NFS_DIAGNOSTIC_CODE(0x005879f0, nfs::frontend::IconScroller::ScrollStorage);
NFS_BIND_CODE(0x00587ab0, nfs::frontend::IconScroller::ScrollWrappedStorage);
NFS_DIAGNOSTIC_CODE(0x00587ab0, nfs::frontend::IconScroller::ScrollWrappedStorage);
NFS_BIND_CODE(0x00592f10, nfs::frontend::IconScroller::ProcessPointerStorage);
NFS_DIAGNOSTIC_CODE(0x00592f10, nfs::frontend::IconScroller::ProcessPointerStorage);
NFS_BIND_CODE(0x00593000, nfs::frontend::IconScroller::UpdateArrowsStorage);
NFS_DIAGNOSTIC_CODE(0x00593000, nfs::frontend::IconScroller::UpdateArrowsStorage);
