#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/frontend_cursor.h"
#include "game/input/bindings/cursor_state.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/uiwidgetmenu.h"

#include <bit>

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
bool PointInsideSpannedBox(float, float, const float*, const float*);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}  // namespace nfs::stl
namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char*, const void*);
void* SelectByName(const char*, const void*);
void ElementCentre_524ee0(void*, float*, float*);
bool PointInBounds_54e760(float, float, void*);

namespace {
using Word __attribute__((may_alias)) = unsigned;

template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

template<class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template<class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = Field<void*>(object, 0);
    return Field<Fn*>(table, offset);
}

void* Item(void* link) {
    return link != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u)
        : nullptr;
}

int Signed(unsigned word) {
    return std::bit_cast<int>(word);
}

using SelfCall = void NFS_THISCALL(void*);
using PointerCall = void NFS_THISCALL(void*, void*, unsigned, unsigned);
}  // namespace

void UIWidgetMenu::ScrollSelection(int backward) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    if (fields->itemHead == &itemHead) {
        return;
    }
    if (fields->selectionOutsideWindow != 0) {
        SettleSelection();
        return;
    }
    void* anchor = fields->firstVisibleItem;
    void* cursor = fields->selectedItem;
    if (backward == 1) {
        void* outside = nullptr;
        if (cursor != nullptr && cursor == Item(fields->itemTail) &&
            (outside = fields->outsideFocus) != nullptr) {
            const unsigned key = Field<unsigned>(outside, 0x10);
            void* const owner = fields->package;
            SelectAttachedByKey_515e90(
                static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
            cursor = nullptr;
        } else {
            void* const first = fields->itemTail;
            if (cursor != Item(first)) {
                const int lastRow = Signed(fields->nextRowIndex - 1u);
                for (;;) {
                    cursor = Item(Field<void*>(cursor, 4));
                    int row = Signed(fields->selectionIndex + 1u);
                    if (lastRow < row) {
                        row = lastRow;
                    }
                    fields->selectionIndex = std::bit_cast<unsigned>(row);
                    if (cursor == nullptr || Field<unsigned char>(cursor, 0x28) != 0 ||
                        cursor == Item(first)) {
                        break;
                    }
                }
            }
            const unsigned anchorRow = IndexOf(anchor) + fields->visibleCount;
            const unsigned cursorRow = IndexOf(cursor);
            if (!(cursorRow < anchorRow)) {
                anchor = Item(Field<void*>(anchor, 4));
            }
        }
    } else if (cursor == nullptr) {
        cursor = Item(fields->itemTail);
    } else {
        void* const last = fields->itemHead;
        if (cursor != Item(last)) {
            for (;;) {
                cursor = Item(Field<void*>(cursor, 8));
                int row = Signed(fields->selectionIndex - 1u);
                if (row < 1) {
                    row = 1;
                }
                fields->selectionIndex = std::bit_cast<unsigned>(row);
                if (cursor == nullptr || Field<unsigned char>(cursor, 0x28) != 0 ||
                    cursor == Item(last)) {
                    break;
                }
            }
        }
        void* const beyond = Field<void*>(anchor, 8);
        if (cursor == Item(beyond)) {
            anchor = Item(beyond);
        }
    }
    if (fields->firstVisibleItem != anchor) {
        fields->firstVisibleItem = anchor;
        Reposition();
    }
    if (fields->selectedItem == cursor) {
        return;
    }
    SetOption(cursor);
    if (fields->updateArrows == 0) {
        return;
    }
    void* const selected = fields->selectedItem;
    if (selected == nullptr) {
        return;
    }
    const unsigned selectedRow = IndexOf(selected);
    const unsigned firstRow = IndexOf(fields->firstVisibleItem);
    const unsigned visible = fields->visibleCount;
    const unsigned lastRow = fields->nextRowIndex - 1u;
    scrollBar.Update(
        Signed(visible), Signed(lastRow), Signed(firstRow), Signed(selectedRow));
}

void UIWidgetMenu::StepSelectionPage(int forward) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    if (fields->itemHead == &itemHead) {
        return;
    }
    if (fields->selectionOutsideWindow != 0) {
        SettleSelection();
        return;
    }
    void* anchor = fields->firstVisibleItem;
    void* cursor = fields->selectedItem;
    if (forward == 1) {
        for (;;) {
            bool wrap = cursor == nullptr;
            if (!wrap && cursor == Item(fields->itemTail) && fields->outsideFocus == nullptr) {
                wrap = true;
            }
            if (wrap) {
                cursor = Item(fields->itemHead);
                anchor = cursor;
            } else {
                if (cursor == Item(fields->itemTail) && fields->outsideFocus != nullptr) {
                    void* const outside = fields->outsideFocus;
                    const unsigned key = Field<unsigned>(outside, 0x10);
                    void* const owner = fields->package;
                    SelectAttachedByKey_515e90(
                        static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
                    cursor = nullptr;
                    break;
                }
                cursor = Item(Field<void*>(cursor, 4));
                const unsigned top = fields->selectionIndex + 1u;
                fields->selectionIndex = top;
                if (top > fields->nextRowIndex - 1u) {
                    fields->selectionIndex = 1;
                }
            }
            if (cursor == nullptr || Field<unsigned char>(cursor, 0x28) != 0) {
                break;
            }
        }
        const unsigned reached = IndexOf(cursor);
        unsigned held = IndexOf(anchor);
        const unsigned visible = fields->visibleCount;
        while (reached >= held + visible) {
            anchor = Item(Field<void*>(anchor, 4));
            held = IndexOf(anchor);
        }
    } else {
        for (;;) {
            bool wrap = cursor == nullptr;
            if (!wrap && cursor == Item(fields->itemHead) && fields->outsideFocus == nullptr) {
                wrap = true;
            }
            if (wrap) {
                cursor = Item(fields->itemTail);
                int page = Signed(fields->nextRowIndex - fields->visibleCount - 1u);
                if (page < 0) {
                    page = 0;
                }
                anchor = Item(stl::RingNodeAt_45d380(&itemHead, std::bit_cast<unsigned>(page)));
            } else {
                if (cursor == Item(fields->itemHead) && fields->outsideFocus != nullptr) {
                    void* const outside = fields->outsideFocus;
                    const unsigned key = Field<unsigned>(outside, 0x10);
                    void* const owner = fields->package;
                    SelectAttachedByKey_515e90(
                        static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
                    cursor = nullptr;
                    break;
                }
                cursor = Item(Field<void*>(cursor, 8));
                const unsigned top = fields->selectionIndex - 1u;
                fields->selectionIndex = top;
                if (top < 1u) {
                    fields->selectionIndex = fields->nextRowIndex - 1u;
                }
            }
            if (cursor == nullptr || Field<unsigned char>(cursor, 0x28) != 0) {
                break;
            }
        }
        if (fields->nextRowIndex - 1u > fields->visibleCount) {
            void* const before = Field<void*>(fields->firstVisibleItem, 8);
            if (cursor == Item(before)) {
                anchor = Item(before);
            }
        }
    }
    if (fields->firstVisibleItem != anchor) {
        fields->firstVisibleItem = anchor;
        Reposition();
    }
    if (fields->selectedItem != cursor) {
        SetOption(cursor);
        if (fields->updateArrows != 0 && fields->selectedItem != nullptr) {
            const unsigned selectedRow = IndexOf(fields->selectedItem);
            const unsigned firstRow = IndexOf(fields->firstVisibleItem);
            const unsigned visible = fields->visibleCount;
            const unsigned lastRow = fields->nextRowIndex - 1u;
            scrollBar.Update(Signed(visible), Signed(lastRow), Signed(firstRow), Signed(selectedRow));
        }
    }
}

void UIWidgetMenu::ScrollWindow(int steps) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    if (fields->itemHead == &itemHead) {
        return;
    }
    const unsigned count = fields->nextRowIndex;
    const unsigned visible = fields->visibleCount;
    if (count < visible) {
        return;
    }
    void* const saved = fields->firstVisibleItem;
    unsigned left = std::bit_cast<unsigned>(steps);
    if (Signed(left) >= 1) {
        const unsigned limit = count - visible;
        do {
            void* const entry = fields->firstVisibleItem;
            if (IndexOf(entry) >= limit) {
                break;
            }
            void* const link = Field<void*>(entry, 4);
            --left;
            fields->firstVisibleItem = Item(link);
        } while (Signed(left) >= 1);
    }
    if (Signed(left) <= -1) {
        void* const head = fields->itemHead;
        do {
            void* const entry = fields->firstVisibleItem;
            if (entry == Item(head)) {
                break;
            }
            void* const link = Field<void*>(entry, 8);
            ++left;
            fields->firstVisibleItem = Item(link);
        } while (Signed(left) <= -1);
    }
    void* const current = fields->firstVisibleItem;
    if (saved == current) {
        return;
    }
    const unsigned selected = IndexOf(fields->selectedItem);
    const unsigned top = IndexOf(current);
    fields->selectionOutsideWindow =
        selected >= top && selected < fields->visibleCount + top ? 0 : 1;
    Reposition();
}

void UIWidgetMenu::ScrollPageBackward() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    unsigned index = 0;
    while (index < fields->visibleCount) {
        ScrollWindow(-1);
        ++index;
    }
}

void UIWidgetMenu::ScrollPageForward() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    unsigned index = 0;
    while (index < fields->visibleCount) {
        ScrollWindow(1);
        ++index;
    }
}

void UIWidgetMenu::ApplyPointerMove() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    scrollBar.UpdatePointer();
    const int move = fields->scrollBar.pendingMove;
    if (move == 0x2711) {
        const unsigned selected = IndexOf(fields->selectedItem);
        const unsigned top = IndexOf(fields->firstVisibleItem);
        const unsigned last = fields->nextRowIndex - 1u;
        const unsigned visible = fields->visibleCount;
        scrollBar.Update(Signed(visible), Signed(last), Signed(top), Signed(selected));
    } else if (move == 0x2710) {
        ScrollPageForward();
    } else if (move == -0x2710) {
        ScrollPageBackward();
    } else {
        ScrollWindow(move);
    }
}

void* UIWidgetMenu::HitTest(unsigned xWord, unsigned yWord) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const sentinel = Item(&itemHead);
    void* node = Item(fields->itemHead);
    while (node != sentinel) {
        if (Field<unsigned char>(node, 0x29) == 0) {
            unsigned corner[2];
            unsigned span[2];
            corner[1] = Field<Word>(node, 0x10);
            span[0] = Field<Word>(node, 0x14);
            corner[0] = Field<Word>(node, 0x0c);
            span[1] = Field<Word>(node, 0x18);
            if (math::PointInsideSpannedBox(
                    std::bit_cast<float>(xWord), std::bit_cast<float>(yWord),
                    reinterpret_cast<const float*>(corner), reinterpret_cast<const float*>(span))) {
                return node;
            }
        }
        node = Item(Field<void*>(node, 4));
    }
    return nullptr;
}

void UIWidgetMenu::MovePointer() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    float first = 0.0f;
    float second = 0.0f;
    ::nfs::frontend::FrontendCursor::ReadPosition(&first, &second);
    void* const anchor = SelectByName(
        static_cast<const char*>(fields->package), reinterpret_cast<const void*>(0x78b4e2a9u));
    float across = 0.0f;
    float down = 0.0f;
    ElementCentre_524ee0(anchor, &across, &down);
    // The held-byte load lies between the first subtraction and its FSTP32.
    long double acrossDifference;
    asm volatile("flds %1\n\tfsubs %2"
                 : "=t"(acrossDifference) : "m"(first), "m"(across) : "memory");
    const unsigned char held = input::CursorState::Published().buttons[0].pressed;
    asm volatile("fstps %0" : "=m"(first) : "t"(acrossDifference) : "st", "memory");
    asm volatile("flds %1\n\tfsubs %2\n\tfstps %0"
                 : "=m"(second) : "m"(second), "m"(down) : "st", "memory");
    const unsigned acrossWord = std::bit_cast<unsigned>(first);
    const unsigned downWord = std::bit_cast<unsigned>(second);
    if (held != 0) {
        void* const row = HitTest(acrossWord, downWord);
        if (row != nullptr && Field<unsigned char>(row, 0x28) != 0) {
            void* const selected = fields->selectedItem;
            if (selected != nullptr && row == selected) {
                auto* const call = Slot<PointerCall>(selected, 8);
                void* const owner = fields->package;
                call(selected, owner, acrossWord, downWord);
                return;
            }
            SetOption(row);
            return;
        }
        if (fields->inputEnabled == 0) {
            return;
        }
        if (!PointInBounds_54e760(first, second, fields->outsideFocus)) {
            return;
        }
        const char* const owner = static_cast<const char*>(fields->package);
        void* const host = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
        PostScreenEvent(host, reinterpret_cast<void*>(0x406415e3u), owner, 0xff);
        return;
    }
    if (input::CursorState::Published().wheel != 0) {
        long double wheel;
        asm volatile("fildl %1" : "=t"(wheel)
                     : "m"(input::CursorState::Published().wheel) : "memory");
        if (wheel > ReadGlobal<float>(NFS_AT(sharedFloatZero))) {
            ScrollWindow(-1);
        } else if (wheel < ReadGlobal<float>(NFS_AT(sharedFloatZero))) {
            ScrollWindow(1);
        }
        return;
    }
    if (input::CursorState::Published().deltaX == 0 &&
        input::CursorState::Published().deltaY == 0) {
        return;
    }
    if (HitTest(acrossWord, downWord) != nullptr) {
        return;
    }
    if (!PointInBounds_54e760(first, second, fields->outsideFocus)) {
        return;
    }
    if (fields->inputEnabled == 0) {
        return;
    }
    void* const selected = fields->selectedItem;
    if (selected != nullptr) {
        Slot<SelfCall>(selected, 0x28)(selected);
        fields->selectedItem = nullptr;
    }
    void* const outside = fields->outsideFocus;
    const unsigned key = Field<unsigned>(outside, 0x10);
    void* const owner = fields->package;
    SelectAttachedByKey_515e90(
        static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
}

}  // namespace nfs::frontend
