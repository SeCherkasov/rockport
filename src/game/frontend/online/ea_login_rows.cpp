#include "game/net/link/network_link_runtime.h"
#include "game/net/link/reporting_runtime.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/online/ea_login_detail.h"

namespace nfs::frontend {
using namespace ea_login_detail;
void* OnlineEALoginScreen::FindChoiceWidget(const char* format, unsigned number) {
    // Accepted inline package lookup retains its wrapper, then re-reads the
    // object on the fallback path after active-package lookup returns.
    return OptionRows(this).FindInlineNumberedWidget(format, number, 0x21);
}
void OnlineEALoginScreen::BuildChoiceRows() {
    for (unsigned number = 1; number <= 3; ++number) {
        OptionRow* const row = OptionRow::Allocate();
        void* option = FindChoiceWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089DB94)), number);
        if (option != nullptr && static_cast<volatile OptionWidget*>(option)->kind != 2) option = nullptr;
        void* const mouse = FindChoiceWidget(reinterpret_cast<const char*>(NFS_AT(rdata_0089DB84)), number);
        static_cast<volatile OptionRow*>(row)->mouseWidget = mouse;
        OptionRow::AppendWidget(row, option, false);
        choices.AdoptRow(row);
    }
}
void OnlineEALoginScreen::ResetLobbyMenu() {
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x42adb44cu, 0xc033ea98u);
    BuildChoiceRows();
    PopulateChoices(this);
    View(this)->choices.inputMessage = 0x0c407210u;
    View(this)->choices.unk_ac = 1;
    void* const session = net::OnceObject_794790();
    if (!stl::FirstWordSet(static_cast<const unsigned*>(session))) return;
    if (static_cast<int>(net::SelectionOrNone_78b380(session)) <= 1) return;
    sweep04::ReleaseLocked_78fdd0(session);
    net::NetworkLinkRuntime::StopReporting(
        net::ReportingRuntime::Global());
}
} // namespace nfs::frontend
