#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "core/hook.h"

namespace nfs::frontend {

// 0x5603A0, 196B. Keep every signed counter store before its clamp; the
// lower page test uses the held sum, not a callback-dependent reread.
// Drop/position/rows/arrows remain ordered, with fresh fields after callbacks.
void NFS_THISCALL OnlineRankingBoard::AdvanceCursor(Class_0089F044* self, int step) {
    const int stepped = self->field_350 + step;
    self->field_350 = stepped;
    if (stepped > 9) {
        self->field_350 = 9;
    }
    if (self->field_350 < 0) {
        self->field_350 = 0;
    }

    const int row = self->field_40 + step;
    self->field_40 = row;
    if (row > 5) {
        const int page = self->field_3c + step;
        self->field_3c = page;
        if (page > 4) {
            self->field_3c = 4;
        }
        self->field_40 = 5;
    }

    if (self->field_40 < 2 && self->field_350 > 1) {
        const int page = self->field_3c + step;
        self->field_40 = 2;
        self->field_3c = page;
        if (page < 0) {
            self->field_3c = 0;
        }
    }

    if (self->field_40 < 0) {
        self->field_40 = 0;
    }

    RetirePosition(self, self->field_40);
    RefreshPositionPanel(self);
    PublishRows(self);
    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(self) + 0x2e0)->Update(
        5, 9, self->field_3c + 1, self->field_350 - 2);
}

// 0x5602F0: zero count refuses; zero delta still redraws. Up follows the
// cursor exactly, down only drags the ten-row window when it must.
void NFS_THISCALL OnlineRankingBoard::MoveVisibleCursor(Class_0089F044* self, int delta) {
    const int count = self->field_348;
    if (count == 0) {
        return;
    }

    if (delta < 0) {
        int cursor = self->field_340 + delta;
        self->field_340 = cursor;
        if (cursor < 1) {
            self->field_340 = 1;
        }
        cursor = self->field_340;
        if (self->field_33c > cursor) {
            self->field_33c = cursor;
        }
    } else if (delta > 0) {
        const int cursor = self->field_340 + delta;
        self->field_340 = cursor;
        if (cursor > count) {
            self->field_340 = count;
        }
        const int lowest = self->field_340 - 9;
        if (self->field_33c < lowest) {
            self->field_33c = lowest;
        }
    }

    reinterpret_cast<::nfs::frontend::FEScrollBar*>(reinterpret_cast<unsigned char*>(self) + 0x284)->Update(
        10, count, self->field_33c, self->field_340);
    PublishRows(self);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005603a0, nfs::frontend::OnlineRankingBoard::AdvanceCursor);
NFS_DIAGNOSTIC_CODE(0x005603a0, nfs::frontend::OnlineRankingBoard::AdvanceCursor);

NFS_BIND_CODE(0x005602f0, nfs::frontend::OnlineRankingBoard::MoveVisibleCursor);
NFS_DIAGNOSTIC_CODE(0x005602f0, nfs::frontend::OnlineRankingBoard::MoveVisibleCursor);
