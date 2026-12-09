#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/widgets/option_session_row.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using TextOf = const char* NFS_THISCALL(void*);
using Copy = void(char*, const char*);
using TakeNumber = void NFS_THISCALL(void*, int);
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}
OptionSessionDatum* OptionSessionDatum::Allocate() {
    auto* datum = static_cast<OptionSessionDatum*>(memory::runtime::Allocate(sizeof(OptionSessionDatum)));
    if (datum != nullptr) {
        auto* fields = static_cast<volatile OptionSessionDatum*>(datum);
        fields->text.columns.next = &datum->text.columns;
        fields->text.columns.previous = &datum->text.columns;
        fields->text.enabled = 1;
        fields->text.table = NFS_AT(rdata_0089DCAC);
        fields->key = ~0u;
        fields->name[0] = 0;
    }
    return Opaque(datum);
}
void OptionScrollScreen::SaveSelectedName(char* name) {
    const char* current = CodeAt<TextOf>(0x00586d90u)(&scrollRegion);
    if (current != nullptr) {
        CodeAt<Copy>(0x00460c70u)(name, current);
        scrollRegion.ScriptSelected(0x7ab5521au);
    }
    scrollRegion.DropData();
}
void OptionScrollScreen::AppendSessionRow(void* source, OptionSessionRecord* record) {
    using TakeRecord = void NFS_THISCALL(void*, unsigned);
    using Label = const char* NFS_THISCALL(void*, void*);
    using Print = int(char*, unsigned, const char*, ...);
    CodeAt<TakeRecord>(0x00796220u)(source, record->key);
    auto* datum = OptionSessionDatum::Allocate();
    OptionTextDatum::AppendColumn(datum, CodeAt<Label>(0x0078bce0u)(source, record));
    int flags = record->flags;
    if (flags < 0) {
        OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(0x034fa2c1u));
    } else if ((flags & 0x40000000) != 0) {
        OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(0xb94fd70eu));
    } else if ((flags & 0x20000000) != 0) {
        OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(0x6f547e4cu));
    }
    char counts[8];
    counts[0] = 0;
    ZeroWordsBlock(counts + 1, 1);
    counts[5] = counts[6] = counts[7] = 0;
    CodeAt<Print>(0x00515e20u)(counts, 8, Text(NFS_AT(rdata_0089EC4C)), record->participants, record->capacity);
    OptionTextDatum::AppendColumn(datum, counts);
    static_cast<volatile OptionSessionDatum*>(datum)->key = record->key;
    CodeAt<Copy>(0x00460c70u)(datum->name, record->name);
    scrollRegion.PublishDatum(datum, true);
}
int OptionScrollScreen::AppendSessionRows() {
    using Source = void*();
    using Count = int NFS_THISCALL(void*);
    using RecordAt = OptionSessionRecord* NFS_THISCALL(void*, int);
    void* source = CodeAt<Source>(0x0079bac0u)();
    int count = CodeAt<Count>(0x0078be30u)(source);
    for (int index = 0; index < count; ++index) {
        AppendSessionRow(source, CodeAt<RecordAt>(0x007908d0u)(source, index));
    }
    return count;
}
void OptionScrollScreen::PadSessionRows(int count) {
    const char* blank = Text(NFS_AT(sharedZeroSentinel));
    for (int filled = count; filled < 9;) {
        auto* datum = OptionSessionDatum::Allocate();
        OptionTextDatum::AppendColumn(datum, blank);
        OptionTextDatum::AppendColumn(datum, blank);
        OptionTextDatum::AppendColumn(datum, blank);
        ++filled;
        CodeAt<TakeNumber>(0x00537120u)(this, filled);
        scrollRegion.PublishDatum(datum, false);
    }
}
void OptionScrollScreen::RestoreSessionSelection(const char* name, int count) {
    int index;
    if (name[0] != 0 && scrollRegion.FindDatum(name) != nullptr) {
        // Both searches are native calls; the second observes the first callback.
        index = scrollRegion.DatumIndex(scrollRegion.FindDatum(name)) - 1;
    } else if (count != 0) {
        index = 0;
    } else return;
    scrollRegion.SelectIndex(index);
    scrollRegion.ScriptSelected(0x249db7b7u);
}
void OptionScrollScreen::FinishRefill(int count) {
    using Dismiss = void(void*);
    auto* fields = static_cast<volatile OptionScrollScreen*>(this);
    void* pending = fields->field_1a0;
    if (pending != nullptr && count > 0) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(pending);
        fields->field_1a0 = nullptr;
    }
    RefreshSessionRows();
}
void OptionScrollScreen::Refill() {
    char name[0x40];
    name[0] = 0;
    ZeroWordsBlock(name + 1, 15);
    name[61] = name[62] = name[63] = 0;
    SaveSelectedName(name);
    int count = AppendSessionRows();
    PadSessionRows(count);
    RestoreSessionSelection(name, count);
    FinishRefill(count);
}
}  // namespace nfs::frontend
