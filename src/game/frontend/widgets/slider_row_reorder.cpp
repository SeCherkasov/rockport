#include "game/frontend/widgets/slider_row_list.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);
namespace {
void PlayReorderSound(bool canMove) {
    void* sound = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    Dispatch_4ae8f0(sound, canMove ? 0 : 7);
}
OptionRowLink* NullableLink(void* datum) {
    return Opaque(datum != nullptr
        ? reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(datum) + 4u)
        : nullptr);
}
void UnlinkDatum(void* datum) {
    auto* link = static_cast<volatile OptionRowLink*>(NullableLink(datum));
    OptionRowLink* next = link->next;
    OptionRowLink* previous = link->previous;
    static_cast<volatile OptionRowLink*>(previous)->next = next;
    static_cast<volatile OptionRowLink*>(next)->previous = previous;
}
}

bool SliderRowList::MoveDatumForward() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    void* last = NodeOf(fields->data.previous);
    void* selected = fields->selectedDatum;
    PlayReorderSound(selected != last);
    last = NodeOf(fields->data.previous);
    void* current = fields->selectedDatum;
    if (current == last) return false;
    void* successor = NextNode(current);
    UnlinkDatum(current);

    OptionRowLink* moved = NullableLink(fields->selectedDatum);
    OptionRowLink* anchor = NullableLink(successor);
    OptionRowLink* next = static_cast<volatile OptionRowLink*>(anchor)->next;
    static_cast<volatile OptionRowLink*>(anchor)->next = moved;
    static_cast<volatile OptionRowLink*>(next)->previous = moved;
    static_cast<volatile OptionRowLink*>(moved)->previous = anchor;
    static_cast<volatile OptionRowLink*>(moved)->next = next;

    void* first = fields->firstVisible;
    selected = fields->selectedDatum;
    if (first == selected) {
        fields->firstVisible = PreviousNode(selected);
    } else {
        const unsigned position = fields->viewPosition;
        const unsigned index = IndexOfDatum(selected);
        if (index >= fields->displayRowCount + position) {
            fields->viewPosition = position + 1u;
            fields->firstVisible = NextNode(first);
        }
    }
    return true;
}

bool SliderRowList::MoveDatumBackward() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    void* firstDatum = NodeOf(fields->data.next);
    void* selected = fields->selectedDatum;
    PlayReorderSound(selected != firstDatum);
    firstDatum = NodeOf(fields->data.next);
    void* current = fields->selectedDatum;
    if (current == firstDatum) return false;
    void* predecessor = PreviousNode(current);
    UnlinkDatum(current);

    OptionRowLink* moved = NullableLink(fields->selectedDatum);
    OptionRowLink* anchor = NullableLink(predecessor);
    OptionRowLink* previous = static_cast<volatile OptionRowLink*>(anchor)->previous;
    static_cast<volatile OptionRowLink*>(previous)->next = moved;
    static_cast<volatile OptionRowLink*>(anchor)->previous = moved;
    static_cast<volatile OptionRowLink*>(moved)->previous = previous;
    static_cast<volatile OptionRowLink*>(moved)->next = anchor;

    void* first = fields->firstVisible;
    selected = fields->selectedDatum;
    if (first == selected) {
        fields->viewPosition = fields->viewPosition - 1u;
        fields->firstVisible = selected;
    } else if (PreviousNode(first) == selected) {
        fields->firstVisible = selected;
    }
    return true;
}

unsigned char SliderRowList::MoveSelectedDatum(int direction, unsigned char full) {
    if (ListsEmpty()) return 0;
    if (static_cast<volatile SliderRowList*>(this)->selectionDirty != 0) {
        SyncView();
        RefreshLayout(full);
        return 0;
    }
    if (direction == 1 && !MoveDatumForward()) return 0;
    if (direction == -1 && !MoveDatumBackward()) return 0;
    StepSelectedRow(direction);
    RefreshLayout(full);
    return 1;
}
}  // namespace nfs::frontend
