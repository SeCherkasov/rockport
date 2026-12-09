#include "game/frontend/online/lan_server_selection_screen.h"
#include "game/frontend/widgets/option_rows.h"

#include "core/hook.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
void NFS_THISCALL LinkThenSettle_5922b0(void*, void*);

void OptionRows::BuildRacerRows() {
    // 00558b20: fifteen rows, two kind-2 text holders, then a mouse target.
    for (int number = 1; number <= 15; ++number) {
        OptionRow* row = OptionRow::Allocate();
        void* text = FindNumberedWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089DD30)), number, 0x20);
        if (text != nullptr && static_cast<volatile OptionWidget*>(text)->kind != 2) text = nullptr;
        OptionRow::AppendWidget(row, text, true);
        void* racers = FindNumberedWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089ED50)), number, 0x20);
        if (racers != nullptr && static_cast<volatile OptionWidget*>(racers)->kind != 2) racers = nullptr;
        OptionRow::AppendWidget(row, racers, true);
        static_cast<volatile OptionRow*>(row)->mouseWidget = FindNumberedWidget(
            reinterpret_cast<const char*>(NFS_AT(rdata_0089DB84)), number, 0x20);
        LinkThenSettle_5922b0(reinterpret_cast<unsigned char*>(screen_) + 0x2c, row);
    }
    reinterpret_cast<LanServerSelectionScreen*>(screen_)->RebuildRows();
}

void NFS_THISCALL BuildOptionRows_558b20(void* self) {
    OptionRows(self).BuildRacerRows();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00558b20, nfs::frontend::BuildOptionRows_558b20);
NFS_DIAGNOSTIC_CODE(0x00558b20, nfs::frontend::BuildOptionRows_558b20);
