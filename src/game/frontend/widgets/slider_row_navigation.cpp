#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);

bool SliderRowList::AdvanceCursor(Cursor& cursor, bool wrapping) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* fixedTail = nullptr;
    if (!wrapping) fixedTail = fields->data.previous;
    for (;;) {
        void* last = NodeOf(wrapping ? fields->data.previous : fixedTail);
        if (cursor.datum == last) {
            if (!wrapping) return false;
            cursor.datum = NodeOf(fields->data.next);
            cursor.position = 1;
            cursor.first = cursor.datum;
        } else {
            cursor.datum = NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(cursor.datum))->next);
            const unsigned index = IndexOfDatum(cursor.datum);
            const unsigned rows = fields->displayRowCount;
            if (index >= rows + cursor.position) {
                OptionRowLink* next = static_cast<volatile OptionRowLink*>(LinkOf(cursor.first))->next;
                ++cursor.position;
                cursor.first = NodeOf(next);
            }
        }
        if (static_cast<volatile OptionTextDatum*>(cursor.datum)->enabled != 0) return true;
    }
}

bool SliderRowList::RetreatCursor(Cursor& cursor, bool wrapping) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    void* const first = NodeOf(fields->data.next);
    for (;;) {
        if (cursor.datum == first) {
            if (!wrapping) return false;
            OptionRowLink* last = fields->data.previous;
            const unsigned count = fields->datumCount;
            const unsigned rows = fields->displayRowCount;
            cursor.position = count - rows + 1u;
            cursor.datum = NodeOf(last);
            cursor.first = cursor.datum;
        } else {
            cursor.datum = NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(cursor.datum))->previous);
            void* previousFirst = NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(cursor.first))->previous);
            if (cursor.datum == previousFirst) {
                --cursor.position;
                cursor.first = cursor.datum;
            }
        }
        if (static_cast<volatile OptionTextDatum*>(cursor.datum)->enabled != 0) return true;
    }
}

void SliderRowList::PublishCursor(const Cursor& cursor, int direction, bool wrapping) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    // The two native scroll entries publish these cells in different orders.
    if (wrapping) {
        fields->selectedDatum = cursor.datum;
        fields->viewPosition = cursor.position;
    } else {
        fields->viewPosition = cursor.position;
        fields->selectedDatum = cursor.datum;
    }
    fields->firstVisible = cursor.first;
    StepSelectedRow(direction);
    SynchronizeRowFlags();
}

void SliderRowList::RefreshAfterScroll() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    auto* methods = reinterpret_cast<const Table*>(fields->table);
    methods->refresh(this);
    if (fields->hasRegion != 0) {
        const unsigned index = IndexOfDatum(fields->selectedDatum);
        const unsigned position = fields->viewPosition;
        const unsigned count = fields->datumCount;
        const unsigned rows = fields->displayRowCount;
        scrollbar.Update(
            static_cast<int>(rows), static_cast<int>(count), static_cast<int>(position), static_cast<int>(index));
    }
}

unsigned char SliderRowList::ScrollCursor(int direction, bool wrapping) {
    if (ListsEmpty()) return 0;
    auto* fields = static_cast<volatile SliderRowList*>(this);
    unsigned char changed = 0;
    if (fields->selectionDirty != 0) {
        SyncView();
    } else {
        Cursor cursor;
        if (wrapping) {
            cursor.first = fields->firstVisible;
            cursor.position = fields->viewPosition;
            cursor.datum = fields->selectedDatum;
        } else {
            cursor.position = fields->viewPosition;
            cursor.datum = fields->selectedDatum;
            cursor.first = fields->firstVisible;
        }
        if (direction == 1) {
            if (!AdvanceCursor(cursor, wrapping)) return 0;
        } else if (direction == -1) {
            if (!RetreatCursor(cursor, wrapping)) return 0;
        }
        if (cursor.datum != fields->selectedDatum) {
            PublishCursor(cursor, direction, wrapping);
            changed = 1;
        }
    }
    RefreshAfterScroll();
    return changed;
}

unsigned char SliderRowList::Scroll(int direction) {
    return ScrollCursor(direction, false);
}
unsigned char SliderRowList::ScrollWrapped(int direction) {
    return ScrollCursor(direction, true);
}

void SliderRowList::AdvanceFromStart(unsigned count) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* firstRow = fields->rows.next;
    if (firstRow != &rows) {
        fields->selectedRow = static_cast<OptionRow*>(NodeOf(firstRow));
        void* first = NodeOf(fields->data.next);
        fields->selectedDatum = first;
        fields->firstVisible = first;
    }
    for (unsigned left = count; left != 0; --left) {
        if (fields->wrap != 0) {
            void* sound = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
            Dispatch_4ae8f0(sound, 0);
            ScrollWrapped(1);
        } else {
            OptionRowLink* last = fields->data.previous;
            void* selected = fields->selectedDatum;
            const int sound = selected != NodeOf(last) ? 0 : 7;
            void* player = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
            Dispatch_4ae8f0(player, sound);
            Scroll(1);
        }
    }
}

void SliderRowList::RefreshLayout(unsigned char full) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (full != 0) {
        auto* methods = reinterpret_cast<const Table*>(fields->table);
        methods->refresh(this);
    }
    if (fields->hasRegion != 0) {
        const unsigned index = IndexOfDatum(fields->selectedDatum);
        const unsigned position = fields->viewPosition;
        const unsigned rows = fields->displayRowCount;
        const unsigned count = fields->datumCount;
        scrollbar.Update(
            static_cast<int>(rows), static_cast<int>(count), static_cast<int>(position), static_cast<int>(index));
    }
}

}  // namespace nfs::frontend
