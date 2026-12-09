#include "game/net/transport/callback_registry.h"
#include "game/net/transport/ipv4_socket_address.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/online/lan_server_selection_detail.h"
#include "game/frontend/widgets/option_text_datum.h"
namespace nfs::frontend {
void SelectAttachedByKey_515e90(const char* name, const void* key);
using namespace lan_server_detail;
namespace {
enum Message : unsigned {
    JoinServer = 0x0c407210u, ActivateServer = 0x406415e3u,
    RequestServerAction = 0x35f8620bu, PreviousServer = 0x72619778u,
    DiscoveryDismissed = 0x7345710fu, ConnectionFailed = 0x911ab364u,
    NextServer = 0x911c0a4bu, CreateServer = 0xc519bfc0u, Tick = 0xc98356bau
};
struct __attribute__((may_alias)) ServerDatum {
    OptionTextDatum text;
    LanServerRecord* server;
};
}
void LanServerSelectionScreen::OpenLobby(volatile unsigned* arguments) {
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = NFS_AT(rdata_0089F054);
    ::nfs::frontend::ScreenPackageStack::Push(Engine(),reinterpret_cast<unsigned char*>(arguments[0]),
        reinterpret_cast<void*>(arguments[1]),reinterpret_cast<void*>(arguments[2]),
        static_cast<char>(arguments[3]));
}
void LanServerSelectionScreen::ReturnToLanMenu(volatile unsigned* arguments) {
    SetMode(0);
    arguments[3] = 0;
    arguments[2] = 0;
    arguments[1] = 0;
    arguments[0] = NFS_AT(rdata_0089AE54);
    ::nfs::frontend::ScreenPackageStack::Switch(Engine(),reinterpret_cast<unsigned char*>(arguments[0]),
        reinterpret_cast<void*>(arguments[1]),reinterpret_cast<void*>(arguments[2]),
        static_cast<char>(arguments[3]));
}
void LanServerSelectionScreen::JoinSelectedServer(volatile unsigned* arguments) {
    if (NameExists_516b50(Engine(),Text(NFS_AT(rdata_0089F054)))) return;
    At<unsigned char>(Settings(),0x172) = 0;
    auto* const datum = static_cast<ServerDatum*>(serverRows.FindDatum(SelectedName(&serverRows)));
    if (datum == nullptr || static_cast<volatile ServerDatum*>(datum)->text.enabled == 0) return;
    auto* const server = static_cast<volatile ServerDatum*>(datum)->server;
    const unsigned address = static_cast<volatile LanServerRecord*>(server)->address;
    void* const destination = static_cast<unsigned char*>(Settings()) + 0x134;
    CopyToGlobal_56e480(destination,net::IPv4SocketAddress::FormatHostWord(address));
    OpenLobby(arguments);
}
void LanServerSelectionScreen::PollDiscovery() {
    StepListPointer_5a5540(&serverRows);
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(this);
    if (fields->discoveryHandle == nullptr) return;
    net::CallbackRegistry::Poll();
    const int dialogStamp = fields->dialogDeadline;
    bool refresh = true;
    if (dialogStamp == 0 || dialogStamp == 0x7fffffff) {
        const long double deadline = static_cast<long double>(fields->refreshDeadline) *
            Global<float>(NFS_AT(sharedQuarterMillisecond));
        refresh = WideTicks() > deadline;
    }
    if (refresh) {
        fields->refreshDeadline = ToDeadline(WideTicks() + Global<float>(NFS_AT(rdata_0089A490)));
        RefreshDiscovery();
    }
    void* const dialog = fields->discoveryDialog;
    if (dialog == nullptr || HasValue_466bf0(&dialogDeadline) == 0) return;
    const long double deadline = static_cast<long double>(fields->dialogDeadline) *
        Global<float>(NFS_AT(sharedQuarterMillisecond));
    if (!(WideTicks() > deadline)) return;
    ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
    fields->discoveryDialog = nullptr;
    fields->dialogDeadline = 0;
}
void LanServerSelectionScreen::HandleMessage(volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(this);
    switch (message) {
    case RequestServerAction:
        if (fields->serverCount != 0) {
            const char* const package = fields->base.packageName;
            const unsigned key = str::HashUpperUnsigned(Text(NFS_AT(rdata_0089F064)));
            SelectAttachedByKey_515e90(package, reinterpret_cast<const void*>(key));
        }
        return;
    case JoinServer: case ActivateServer: JoinSelectedServer(arguments); return;
    case PreviousServer:
        if (fields->serverCount != 0) DispatchEdgeCode_5a8cb0(&serverRows);
        return;
    case DiscoveryDismissed:
        fields->dialogDeadline = 0;
        fields->discoveryDialog = nullptr;
        return;
    case NextServer:
        if (fields->serverCount != 0) ScrollNext_5a8c50(&serverRows);
        return;
    case ConnectionFailed: ReturnToLanMenu(arguments); return;
    case CreateServer:
        At<unsigned char>(Settings(),0x172) = 1;
        OpenLobby(arguments);
        return;
    case Tick: PollDiscovery(); return;
    default: return;
    }
}
} // namespace nfs::frontend
