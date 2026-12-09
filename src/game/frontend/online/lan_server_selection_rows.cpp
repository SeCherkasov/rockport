#include "game/frontend/online/lan_server_selection_detail.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "core/fill.h"
namespace nfs::frontend {
using namespace lan_server_detail;
namespace {
struct __attribute__((may_alias)) ServerDatum {
    OptionTextDatum text;
    LanServerRecord* server;
    static ServerDatum* Allocate() {
        auto* const datum = static_cast<ServerDatum*>(memory::runtime::Allocate(sizeof(ServerDatum)));
        if (datum != nullptr) {
            auto* const fields = static_cast<volatile ServerDatum*>(datum);
            fields->text.columns.next = &datum->text.columns;
            fields->text.columns.previous = &datum->text.columns;
            fields->text.enabled = 1;
            fields->text.table = NFS_AT(rdata_0089E398,0xc);
        }
        return Opaque(datum);
    }
};
static_assert(sizeof(ServerDatum) == 0x1c);
}
void LanServerSelectionScreen::SaveSelection(char* name) {
    if (static_cast<volatile LanServerSelectionScreen*>(this)->serverCount != 0) {
        str::Copy(name, SelectedName(&serverRows));
        serverRows.ScriptSelected(0x7ab5521au);
    }
    serverRows.DropData();
}
int LanServerSelectionScreen::AppendUniqueServers() {
    auto* const head = reinterpret_cast<LanServerRecord*>(&servers);
    unsigned added = 0;
    for (auto* record = static_cast<volatile LanServerRecord*>(head)->next;
         record != head; record = static_cast<volatile LanServerRecord*>(record)->next) {
        if (serverRows.FindDatum(record->name) == nullptr) {
            sweep48::AddEntry_54e490(this,record);
            ++added;
        }
    }
    return __builtin_bit_cast(int,added);
}
void LanServerSelectionScreen::PadServerRows(int added) {
    if (added >= 15) return;
    unsigned left = 15u - static_cast<unsigned>(added);
    const char* const blank = Text(NFS_AT(sharedZeroSentinel));
    do {
        auto* const datum = ServerDatum::Allocate();
        OptionTextDatum::AppendColumn(datum,blank);
        OptionTextDatum::AppendColumn(datum,blank);
        serverRows.PublishDatum(datum,false);
    } while (--left != 0);
}
void LanServerSelectionScreen::RestoreSelection(const char* name, int added) {
    if (added == 0) {
        if (static_cast<volatile SliderRowList*>(&serverRows)->selectedRow == nullptr) return;
        serverRows.ScriptSelected(0x7ab5521au);
    } else {
        void* const datum = serverRows.FindDatum(name);
        const int index = datum != nullptr ? __builtin_bit_cast(int,
            static_cast<unsigned>(serverRows.DatumIndex(datum)) - 1u) : 0;
        serverRows.SelectIndex(index);
        serverRows.ScriptSelected(0x249db7b7u);
    }
    serverRows.Relayout();
}
void LanServerSelectionScreen::RebuildRows() {
    char selectedName[64];
    selectedName[0] = 0;
    FillWords(selectedName + 1,0,15);
    selectedName[61] = selectedName[62] = selectedName[63] = 0;
    SaveSelection(selectedName);
    const int added = AppendUniqueServers();
    PadServerRows(added);
    RestoreSelection(selectedName,added);
}
} // namespace nfs::frontend
