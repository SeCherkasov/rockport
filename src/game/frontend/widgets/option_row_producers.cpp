#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/widgets/option_rows.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "core/opaque.h"
#include <initializer_list>
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::frontend {
namespace {
using Plain = void NFS_THISCALL(void*);
using Store = int(const char*, unsigned, const char*, ...);
using Push = void* NFS_THISCALL(void*, void*);
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
OptionWidget* TextWidget(void* widget) {
    auto* value = static_cast<OptionWidget*>(widget);
    return value != nullptr && value->kind == 2 ? value : nullptr;
}
SliderRowList* ListAt(BaseScreen* screen, unsigned offset) {
    return reinterpret_cast<SliderRowList*>(reinterpret_cast<unsigned char*>(screen) + offset);
}
}
OptionTextDatum* OptionTextDatum::Allocate() {
    auto* datum = static_cast<OptionTextDatum*>(memory::runtime::Allocate(sizeof(OptionTextDatum)));
    if (datum != nullptr) {
        volatile OptionTextDatum* fields = datum;
        fields->table = NFS_AT(rdata_0089D344);
        fields->columns.next = &datum->columns;
        fields->columns.previous = &datum->columns;
        fields->enabled = 1;
    }
    return Opaque(datum);
}
void OptionTextDatum::AppendColumn(void* datum, const char* text) {
    using Append = void NFS_THISCALL(void*, const char*, int);
    CodeAt<Append>(0x0051dcf0u)(datum, text, 0);
}
void OptionRows::BuildNumberedRow(void* list, const char* label, const char* mouse,
                                  unsigned number) {
    auto* row = OptionRow::Allocate();
    OptionRow::AppendWidget(row, TextWidget(FindInlineNumberedWidget(label, number, 0x20)), true);
    static_cast<volatile OptionRow*>(row)->mouseWidget = FindInlineNumberedWidget(mouse, number, 0x20);
    static_cast<SliderRowList*>(list)->AdoptRow(row);
}
void OptionRows::BuildMenuRows() {
    for (unsigned number = 1; number <= 7; ++number) {
        BuildNumberedRow(ListAt(screen_, 0x34), Text(NFS_AT(rdata_0089DB94)),
                         Text(NFS_AT(rdata_0089ECDC)), number);
    }
    CodeAt<Plain>(0x0054c0f0u)(screen_);
}
void OptionRows::BuildNamedRows() {
    auto* list = ListAt(screen_, 0x2c);
    list->DropData();
    list->ScriptSelected(0x7ab5521au);
    for (unsigned number = 1; number <= 9; ++number) {
        BuildNumberedRow(list, Text(NFS_AT(rdata_0089DBD8)), Text(NFS_AT(rdata_0089DBC8)),
                         number);
    }
}
void OptionRows::AddLabelledDatum(void* target, unsigned hash, const char* label, bool formatText) {
    auto* datum = OptionTextDatum::Allocate();
    OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(hash));
    const char* package = PackageName();
    const char* text = ::nfs::frontend::language::LookupText(hash);
    if (formatText) {
        const char* format = Text(NFS_AT(singleStringFormat));
        unsigned key = str::HashFormatted(label, format, text);
        ::nfs::frontend::FormatPackageText(package, key, format, text);
    } else {
        unsigned key = str::HashFormatted(label, text);
        ::nfs::frontend::FormatPackageText(package, key, text);
    }
    static_cast<SliderRowList*>(target)->PublishDatum(datum, true);
}
void OptionRows::BuildLabelledRows() {
    auto* list = ListAt(screen_, 0x34);
    for (unsigned number = 1; number <= 7; ++number) {
        BuildNumberedRow(list, Text(NFS_AT(rdata_0089E348)), Text(NFS_AT(rdata_0089E16C)),
                         number);
    }
    AddLabelledDatum(list, 0xc91d620fu, Text(NFS_AT(rdata_0089E338)), false);
    AddLabelledDatum(list, 0xa5b53f2bu, Text(NFS_AT(rdata_0089E328)), false);
    AddLabelledDatum(list, 0x0a276384u, Text(NFS_AT(rdata_0089E318)), false);
    AddLabelledDatum(list, 0xa0c5d893u, Text(NFS_AT(rdata_0089E308)), false);
    AddLabelledDatum(list, 0xdbff7776u, Text(NFS_AT(rdata_0089E2F8)), true);
    AddLabelledDatum(list, 0x1c775494u, Text(NFS_AT(rdata_0089E2E8)), false);
    AddLabelledDatum(list, 0x017b2522u, Text(NFS_AT(rdata_0089E2E8)), false);
    list->ScriptSelected(0x249db7b7u);
    list->Relayout();
    list->scrollbar.Update(7, 7, 1, -1);
}
void OptionRows::BuildScrollEntries() {
    auto* region = ListAt(screen_, 0x2c);
    for (unsigned number = 1; number <= 9; ++number) {
        auto* row = OptionRow::Allocate();
        OptionRow::AppendWidget(row, TextWidget(FindInlineNumberedWidget(Text(NFS_AT(rdata_0089DD30)), number, 0x24)), true);
        OptionRow::AppendWidget(row, TextWidget(FindInlineWidget(0x116d2d5cu)), true);
        OptionRow::AppendWidget(row, TextWidget(FindInlineNumberedWidget(Text(NFS_AT(rdata_0089ED50)), number, 0x24)), true);
        static_cast<volatile OptionRow*>(row)->mouseWidget = FindInlineNumberedWidget(Text(NFS_AT(rdata_0089EC68)), number, 0x24);
        region->AdoptRow(row);
    }
    auto* buttons = ListAt(screen_, 0xe0);
    auto* row = OptionRow::Allocate();
    OptionRow::AppendWidget(row, TextWidget(FindInlineWidget(0x980822b3u)), true);
    buttons->AdoptRow(row);
    for (unsigned hash : {0x063d57a0u, 0x7ad18f04u, 0x39751bdfu, 0x813251f6u}) {
        auto* datum = OptionTextDatum::Allocate();
        OptionTextDatum::AppendColumn(datum, ::nfs::frontend::language::LookupText(hash));
        CodeAt<Push>(0x005868e0u)(buttons, datum);
        buttons->Previous();
        buttons->Relayout();
    }
    static_cast<OptionScrollScreen*>(static_cast<void*>(screen_))->Refill();
}
}  // namespace nfs::frontend
