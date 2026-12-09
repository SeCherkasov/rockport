#include "game/frontend/screens/uiwidgetmenu.h"

#include <bit>

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
char* Concat(char*, const char*, const char*);
int FormatIgnoringSize(char*, int, const char*, ...);
unsigned HashUpperUnsigned(const char*);
unsigned HashFormatted(const char*, ...);
}  // namespace nfs::str
namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}  // namespace nfs::stl
namespace nfs::frontend {
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind2_5251e0(const char*, const void*);
void SelectAttachedByKey_515e90(const char*, const void*);
void SelectEntryByKey(void*, const void*, char);
void ElementOrigin_514fd0(void*, float*, float*);
void ElementExtent_515520(void*, float*, float*);
}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;

template<class T>
volatile T& Field(const void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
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

using SelfCall = void NFS_THISCALL(void*);
using Enter = void NFS_THISCALL(void*, unsigned);
using Place = void NFS_THISCALL(void*, unsigned);
using DeleteItem = void* NFS_THISCALL(void*, unsigned);

void BuildCurrentName(UIWidgetMenu* menu, const char* prefix, char* text) {
    char format[0x20];
    str::Concat(format, prefix,
                reinterpret_cast<const char*>(NFS_AT(rdata_0089D748, 0x1c)));
    const unsigned index = static_cast<volatile UIWidgetMenu*>(menu)->nextRowIndex;
    str::FormatIgnoringSize(text, 0x20, format, index);
}
}  // namespace

int UIWidgetMenu::FilterInputResult(unsigned name, int answer) const {
    if (name == 0x48122792u || name == 0x4ac5e165u) {
        void* const item = static_cast<const volatile UIWidgetMenu*>(this)->selectedItem;
        if (item != nullptr && Field<unsigned char>(item, 0x2a) == 0) {
            return -1;
        }
    }
    return answer;
}

void* UIWidgetMenu::FindCurrentString(const char* prefix) {
    char text[0x20];
    BuildCurrentName(this, prefix, text);
    void* const owner = static_cast<volatile UIWidgetMenu*>(this)->package;
    const unsigned key = str::HashUpperUnsigned(text);
    return SelectNodeOfKind2_5251e0(
        static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
}

void* UIWidgetMenu::FindCurrentObject(const char* prefix) {
    char text[0x20];
    BuildCurrentName(this, prefix, text);
    void* const owner = static_cast<volatile UIWidgetMenu*>(this)->package;
    const unsigned key = str::HashUpperUnsigned(text);
    return SelectByName(
        static_cast<const char*>(owner), reinterpret_cast<const void*>(key));
}

void UIWidgetMenu::SetInitialPositions() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    ElementOrigin_514fd0(fields->nameAnchor, &originX, &originY);
    asm volatile("flds %1\n\tfstps %0"
                 : "=m"(fields->nextY) : "m"(fields->originY) : "st", "memory");
    const unsigned firstX = Field<Word>(this, 0xcc);
    Field<Word>(this, 0xd4) = firstX;
    ElementOrigin_514fd0(fields->dataAnchor, &dataOriginX, &dataOriginY);
    ElementExtent_515520(fields->nameAnchor, &nameWidth, &nameHeight);
    ElementExtent_515520(fields->dataAnchor, &dataWidth, &dataHeight);
    long double farEdge;
    asm volatile("flds %1\n\tfadds %2"
                 : "=t"(farEdge)
                 : "m"(fields->dataOriginX), "m"(fields->dataWidth)
                 : "memory");
    const unsigned height = Field<Word>(this, 0xe8);
    Field<Word>(this, 0xe0) = height;
    asm volatile("fsubrs %2\n\tfabs\n\tfstps %0"
                 : "=m"(fields->rowWidth)
                 : "t"(farEdge), "m"(fields->originX)
                 : "st", "memory");
}

unsigned UIWidgetMenu::IndexOf(const void* wanted) const {
    const auto* const fields = static_cast<const volatile UIWidgetMenu*>(this);
    const void* const sentinel = reinterpret_cast<const void*>(
        reinterpret_cast<unsigned>(this) + 0x28u);
    void* node = Item(fields->itemHead);
    unsigned index = 1;
    while (node != sentinel) {
        if (node == wanted) {
            return index;
        }
        node = Item(Field<void*>(node, 4));
        ++index;
    }
    return 0;
}

void UIWidgetMenu::ClearItems() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const ring = &itemHead;
    void* const sentinel = Item(ring);
    void* node = Item(fields->itemHead);
    while (node != sentinel) {
        Slot<SelfCall>(node, 0x18)(node);
        Slot<SelfCall>(node, 0x28)(node);
        node = Item(Field<void*>(node, 4));
    }
    while (fields->itemHead != ring) {
        void* const link = fields->itemHead;
        void* const next = Field<void*>(link, 0);
        void* const previous = Field<void*>(link, 4);
        Field<void*>(previous, 0) = next;
        Field<void*>(next, 4) = previous;
        void* const item = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(link) - 4u);
        if (item != nullptr) {
            Slot<DeleteItem>(item, 0)(item, 1);
        }
    }
    fields->nextRowIndex = 1;
    fields->selectionIndex = 1;
    fields->selectedItem = nullptr;
    fields->selectionInitialized = 0;
    SetInitialPositions();
}

void UIWidgetMenu::RefreshItems() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const sentinel = Item(&itemHead);
    void* node = Item(fields->itemHead);
    while (node != sentinel) {
        Slot<SelfCall>(node, 0x0c)(node);
        node = Item(Field<void*>(node, 4));
    }
}

void UIWidgetMenu::UpdateCursorPosition() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const sink = fields->cursorWidget;
    if (sink == nullptr) {
        return;
    }
    void* const selected = fields->selectedItem;
    if (selected == nullptr) {
        SelectEntryByKey(sink, reinterpret_cast<const void*>(0x0016a259u), 1);
        return;
    }
    const unsigned top = IndexOf(fields->firstVisibleItem);
    const unsigned here = IndexOf(selected);
    const unsigned number = 1u - top + here;
    if (number == 0 || number > fields->visibleCount) {
        SelectEntryByKey(sink, reinterpret_cast<const void*>(0x0016a259u), 1);
        return;
    }
    const unsigned key = str::HashFormatted(
        reinterpret_cast<const char*>(NFS_AT(rdata_0089C32C)), number);
    SelectEntryByKey(fields->cursorWidget, reinterpret_cast<const void*>(key), 1);
}

void UIWidgetMenu::SetOption(void* option) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const previous = fields->selectedItem;
    if (previous != option && previous != nullptr) {
        Slot<SelfCall>(previous, 0x28)(previous);
    }
    fields->selectedItem = option;
    if (option != nullptr) {
        Slot<Enter>(option, 0x24)(option, reinterpret_cast<unsigned>(fields->package));
    }
    UpdateCursorPosition();
}

void UIWidgetMenu::Reposition() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    const unsigned start = IndexOf(fields->firstVisibleItem);
    volatile unsigned position = Field<Word>(this, 0xd0);
    void* const sentinel = Item(&itemHead);
    void* node = Item(fields->itemHead);
    for (unsigned index = 1; node != sentinel; ++index) {
        if (index >= start && index < fields->visibleCount + start) {
            Slot<SelfCall>(node, 0x14)(node);
            Slot<Place>(node, 0x34)(node, position);
            Slot<SelfCall>(node, 0x0c)(node);
            Slot<SelfCall>(node, 0x10)(node);
            asm volatile("flds %0\n\tfadds %1\n\tfstps %0"
                         : "+m"(position) : "m"(fields->rowStep) : "st", "memory");
        } else {
            Slot<Place>(node, 0x34)(node, 0x45d9c800u);
            Slot<SelfCall>(node, 0x18)(node);
        }
        node = Item(Field<void*>(node, 4));
    }
    UpdateCursorPosition();
}

void UIWidgetMenu::ResetSelection() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const head = fields->itemHead;
    if (head == &itemHead) {
        return;
    }
    void* const item = Item(head);
    fields->selectedItem = item;
    fields->firstVisibleItem = item;
    fields->selectionOutsideWindow = 0;
    if (item != nullptr) {
        Slot<Enter>(item, 0x24)(item, reinterpret_cast<unsigned>(fields->package));
    }
    UpdateCursorPosition();
    Reposition();
}

void UIWidgetMenu::SettleSelection() {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    if (fields->itemHead == &itemHead) {
        return;
    }
    void* const pending = fields->selectedItem;
    if (pending == nullptr && fields->outsideFocus == nullptr) {
        ResetSelection();
        return;
    }
    const unsigned visible = fields->visibleCount;
    const unsigned nextIndex = fields->nextRowIndex;
    if (nextIndex - 1u > visible) {
        const unsigned index = IndexOf(pending);
        if (index <= nextIndex - visible) {
            fields->firstVisibleItem = pending;
            Reposition();
            fields->selectionOutsideWindow = 0;
            return;
        }
    }
    const int span = std::bit_cast<int>(nextIndex - visible - 1u);
    const unsigned index = span < 0 ? 0u : static_cast<unsigned>(span);
    fields->firstVisibleItem = Item(stl::RingNodeAt_45d380(&itemHead, index));
    Reposition();
    fields->selectionOutsideWindow = 0;
}

void UIWidgetMenu::SelectInitialIndex(unsigned index) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    void* const sentinel = Item(&itemHead);
    if (index != 0) {
        void* const raw = stl::RingNodeAt_45d380(&itemHead, index - 1u);
        if (raw != nullptr) {
            void* const item = Item(raw);
            if (item != nullptr && item != sentinel &&
                Field<unsigned char>(item, 0x28) != 0) {
                SetOption(item);
                fields->selectionIndex = index;
                fields->selectionInitialized = 1;
                return;
            }
        }
    } else {
        void* const outside = fields->outsideFocus;
        if (outside != nullptr) {
            void* const showing = fields->selectedItem;
            if (showing != nullptr) {
                Slot<SelfCall>(showing, 0x28)(showing);
                fields->selectedItem = nullptr;
            }
            void* const currentOutside = fields->outsideFocus;
            const void* const key = Field<const void*>(currentOutside, 0x10);
            SelectAttachedByKey_515e90(static_cast<const char*>(fields->package), key);
            return;
        }
    }
    fields->selectionIndex = 1;
    void* const first = fields->itemHead;
    if (first == nullptr) {
        return;
    }
    void* node = Item(first);
    if (node == nullptr) {
        return;
    }
    for (;;) {
        if (Field<unsigned char>(node, 0x28) != 0 || node == sentinel) {
            SetOption(node);
            fields->selectionInitialized = 1;
            return;
        }
        void* const link = Field<void*>(node, 4);
        void* const next = Item(link);
        fields->selectionIndex = fields->selectionIndex + 1u;
        if (next == nullptr) {
            return;
        }
        node = next;
    }
}

void UIWidgetMenu::SetInitialOption(unsigned index) {
    auto* const fields = static_cast<volatile UIWidgetMenu*>(this);
    if (fields->itemHead != &itemHead && fields->selectionInitialized == 0) {
        SelectInitialIndex(index);
        SettleSelection();
    }
    if (fields->updateArrows == 0) {
        return;
    }
    const unsigned selected = IndexOf(fields->selectedItem);
    const unsigned top = IndexOf(fields->firstVisibleItem);
    const unsigned last = fields->nextRowIndex - 1u;
    const unsigned visible = fields->visibleCount;
    scrollBar.Update(std::bit_cast<int>(visible), std::bit_cast<int>(last),
                     std::bit_cast<int>(top), std::bit_cast<int>(selected));
}
}  // namespace nfs::frontend
