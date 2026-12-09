#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void*, int);
}
namespace nfs::stl { void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned); }
namespace nfs::sweep08 { void NFS_THISCALL Scrollerina_CountListIndices(void*); }
namespace nfs::frontend {
namespace {
void PlayNavigationSound(int code) {
    void* sound = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    Dispatch_4ae8f0(sound, code);
}
}
void SliderRowList::SelectRow(OptionRow* row) {
    if (row == nullptr || static_cast<volatile OptionRow*>(row)->enabled == 0) return;
    void* datum = DatumForRow(row);
    if (datum == nullptr) return;
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRow* previous = fields->selectedRow;
    if (previous != nullptr) previous->SelectScript(0x7ab5521au);
    fields->selectedRow = row;
    fields->selectedDatum = datum;
    row->SelectScript(0x249db7b7u);
    auto* table = reinterpret_cast<const Table*>(fields->table);
    table->refresh(this);
    if (fields->hasRegion != 0) {
        unsigned index = IndexOfDatum(fields->selectedDatum);
        scrollbar.Update(fields->displayRowCount, fields->datumCount, fields->viewPosition, index);
    }
    fields->selectionDirty = 0;
}
void SliderRowList::SyncView() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->data.next == &data || fields->rows.next == &rows) return;
    unsigned start = fields->displayRowCount;
    unsigned end = fields->datumCount;
    if (end <= start) return;
    unsigned span = end - start;
    void* selection = fields->selectedDatum;
    OptionRow* row;
    if (IndexOfDatum(selection) <= span + 1u) {
        fields->firstVisible = selection;
        row = static_cast<OptionRow*>(NodeOf(fields->rows.next));
    } else {
        auto* link = static_cast<OptionRowLink*>(stl::RingNodeAt_45d380(&data, span));
        fields->firstVisible = NodeOf(link);
        row = RowForDatum(fields->selectedDatum);
    }
    fields->selectedRow = row;
    fields->selectionDirty = 0;
    SynchronizeRowFlags();
    OptionRow* current = fields->selectedRow;
    if (current != nullptr) current->SelectScript(0x249db7b7u);
    sweep08::Scrollerina_CountListIndices(this);
}
unsigned char SliderRowList::Next() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->wrap != 0) {
        PlayNavigationSound(0);
        return ScrollWrapped(1);
    }
    void* last = NodeOf(fields->data.previous);
    int code = fields->selectedDatum != last ? 0 : 7;
    PlayNavigationSound(code);
    return Scroll(1);
}
void SliderRowList::Previous() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->wrap != 0) {
        PlayNavigationSound(0);
        ScrollWrapped(-1);
        return;
    }
    void* first = NodeOf(fields->data.next);
    int code = fields->selectedDatum == first ? 7 : 0;
    PlayNavigationSound(code);
    Scroll(-1);
}
void NFS_THISCALL Select_5929d0(void* self, void* row) {
    static_cast<SliderRowList*>(self)->SelectRow(static_cast<OptionRow*>(row));
}
void NFS_THISCALL SyncView_59b660(void* self) { static_cast<SliderRowList*>(self)->SyncView(); }
unsigned char NFS_THISCALL ScrollNext_5a8c50(void* self) { return static_cast<SliderRowList*>(self)->Next(); }
void NFS_THISCALL DispatchEdgeCode_5a8cb0(void* self) { static_cast<SliderRowList*>(self)->Previous(); }
}
NFS_BIND_CODE(0x005929d0, nfs::frontend::Select_5929d0);
NFS_DIAGNOSTIC_CODE(0x005929d0, nfs::frontend::Select_5929d0);
NFS_BIND_CODE(0x0059b660, nfs::frontend::SyncView_59b660);
NFS_DIAGNOSTIC_CODE(0x0059b660, nfs::frontend::SyncView_59b660);
NFS_BIND_CODE(0x005a8c50, nfs::frontend::ScrollNext_5a8c50);
NFS_DIAGNOSTIC_CODE(0x005a8c50, nfs::frontend::ScrollNext_5a8c50);
NFS_BIND_CODE(0x005a8cb0, nfs::frontend::DispatchEdgeCode_5a8cb0);
NFS_DIAGNOSTIC_CODE(0x005a8cb0, nfs::frontend::DispatchEdgeCode_5a8cb0);
