#include "game/frontend/screens/online_ranking_board.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "core/hook.h"

namespace nfs::stl {
unsigned NFS_THISCALL StoreFirstWord(unsigned* self, unsigned value);
}
namespace nfs::sweep13 { void* GetSingleton_799f50(); }
namespace nfs::frontend {
namespace {
using StoreFirstWordFn = decltype(::nfs::stl::StoreFirstWord);
}

// Original 0x558AF0 session slot. Keep reset before board recovery, blanking
// rows1..10 before RefreshSelection(0), and the same ignored reply/profile.
void NFS_THISCALL OnlineRankingBoard::Abandon(void* self) {

    ::nfs::Named<StoreFirstWordFn>(&::nfs::stl::StoreFirstWord)(
        static_cast<unsigned*>(::nfs::sweep13::GetSingleton_799f50()), 0);

    void* owner = static_cast<unsigned char*>(self) - 0x2c;
    static_cast<::nfs::frontend::OptionRowPresentation*>(owner)->BlankLeaderboardRows(1, 10);
    ::nfs::frontend::OnlineRankingBoard::RefreshSelection(
        static_cast<::nfs::frontend::Class_0089F044*>(owner), 0u);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00558af0, nfs::frontend::OnlineRankingBoard::Abandon);
NFS_DIAGNOSTIC_CODE(0x00558af0, nfs::frontend::OnlineRankingBoard::Abandon);
