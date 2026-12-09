#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/transport/socket_subsystem.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/transport/session_transport.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/online/lan_server_selection_detail.h"
#include "game/init/build_identity.h"
#include "game/memory/runtime_memory.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/fill.h"
namespace nfs::frontend {
using namespace lan_server_detail;
struct LanServerSelectionScreen::Lifetime {
    LanServerSelectionScreen* screen;
    void* setup;
    Credit credit = Credit::None;
};
void LanServerSelectionScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == Credit::None) return;
    // Each native funclet drops one credit before invoking its destructor.
    // Keep the remaining credits armed if that destructor itself throws.
    const auto releaseOne = [](void* current) {
        auto& state = *static_cast<Lifetime*>(current);
        switch (state.credit) {
        case Credit::Records:
            state.credit = Credit::Rows;
            state.screen->ClearServerRecords();
            break;
        case Credit::Rows:
            state.credit = Credit::Base;
            state.screen->serverRows.Destroy();
            break;
        case Credit::Base:
            state.credit = Credit::None;
            state.screen->base.Destroy();
            break;
        case Credit::None:
            break;
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStage, payload);
}
void LanServerSelectionScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    state.credit = Credit::Base;
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(screen);
    const char* const package = fields->base.packageName;
    fields->base.table = NFS_AT(rdata_0089E398);
    const char* const listName = Text(NFS_AT(rdata_0089E8AC));
    screen->serverRows.Initialize(package, listName, listName, 1, 0, 0, 1);
    state.credit = Credit::Rows;
    fields->refreshDeadline = ToDeadline(WideTicks() - Global<float>(NFS_AT(sharedUnitAndBaseInterface)));
    fields->discoveryHandle = nullptr;
    fields->dialogDeadline = 0;
    fields->discoveryDialog = nullptr;
    fields->servers.next = &screen->servers;
    fields->servers.previous = &screen->servers;
    fields->unk_8f8 = 0;
    fields->serverCount = 0;
    FillWords(screen->discoveryWords, 0, 0x200);
    state.credit = Credit::Records;
    BuildOptionRows_558b20(screen);
    str::Copy(screen->productName, init::BuildIdentity::ProductName());
    screen->InitializeDiscovery();
    screen->RetirePreviousScreen();
    state.credit = Credit::None;
}
LanServerSelectionScreen* LanServerSelectionScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStage, &state);
    return this;
}
void LanServerSelectionScreen::InitializeDiscovery() {
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(this);
    void* const package = const_cast<char*>(fields->base.packageName);
    const char* const format = CodeAt<const char*(unsigned)>(0x0056bc60u)(0x43003b5bu);
    fields->discoveryDialog = CodeAt<void*(void*,const char*,unsigned,unsigned,unsigned,const char*,...)>(0x00598a30u)(
        package, Text(NFS_AT(sharedZeroSentinel)), 1, 0x1a294dadu, 0x7345710fu, format);
    fields->dialogDeadline = ToDeadline(WideTicks() + Global<float>(NFS_AT(earlySharedFloatFive)));
    OpenDiscovery();
}
void LanServerSelectionScreen::OpenDiscovery() {
    if (net::NetworkLinkRuntime::Start(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress())) &&
        net::SocketSubsystem::Query(net::SocketQuery::Open) == 1) {
        void* const handle = net::SessionTransport::Create();
        static_cast<volatile LanServerSelectionScreen*>(this)->discoveryHandle = handle;
        if (handle != nullptr) {
            SetMode(1);
            CodeAt<int(unsigned,unsigned)>(0x0083cd10u)(0,0);
            return;
        }
    }
    ShowConnectionError();
}
void LanServerSelectionScreen::ShowConnectionError() {
    void* const package = const_cast<char*>(static_cast<volatile LanServerSelectionScreen*>(this)->base.packageName);
    const char* const format = CodeAt<const char*(unsigned)>(0x0056bc60u)(0xa392d977u);
    CodeAt<void*(void*,const char*,unsigned,unsigned,unsigned,const char*,...)>(0x00598a30u)(
        package, Text(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, 0x911ab364u, format);
}
void LanServerSelectionScreen::RetirePreviousScreen() {
    void* const previous = Global<void*>(NFS_AT(bss_0091CA68));
    if (previous != nullptr) {
        using Delete = void NFS_THISCALL(void*,unsigned);
        struct __attribute__((may_alias)) Table { Delete* destroy; };
        auto* const table = At<Table*>(previous,0);
        auto* const destroy = static_cast<volatile Table*>(table)->destroy;
        destroy(previous,1);
        Global<void*>(NFS_AT(bss_0091CA68)) = nullptr;
    }
}
void LanServerSelectionScreen::ClearServerRecords() {
    auto* const head = reinterpret_cast<LanServerRecord*>(&servers);
    auto* node = static_cast<volatile LanServerRecord*>(head)->next;
    while (node != head) {
        auto* const next = static_cast<volatile LanServerRecord*>(node)->next;
        auto* const previous = static_cast<volatile LanServerRecord*>(node)->previous;
        static_cast<volatile LanServerRecord*>(previous)->next = next;
        static_cast<volatile LanServerRecord*>(next)->previous = previous;
        memory::runtime::Release(node);
        node = static_cast<volatile LanServerRecord*>(head)->next;
    }
}
void LanServerSelectionScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile LanServerSelectionScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089E398);
    screen->serverRows.DropData();
    void* const dialog = fields->discoveryDialog;
    if (dialog != nullptr) ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
    void* const handle = fields->discoveryHandle;
    if (handle != nullptr) net::SessionTransport::Destroy(static_cast<net::SessionTransportPrefix*>(handle));
    if (At<unsigned>(Settings(),0x19c) == 0)
        net::NetworkLinkRuntime::Shutdown(reinterpret_cast<::nfs::net::OnlineSessionRuntimePrefix*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    screen->ClearServerRecords();
    state.credit = Credit::Base;
    screen->serverRows.Destroy();
    state.credit = Credit::None;
    screen->base.Destroy();
}
void LanServerSelectionScreen::Destroy() {
    Lifetime state{this, nullptr, Credit::Records};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStage, &state);
}
LanServerSelectionScreen* LanServerSelectionScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct LanServerSelectionScreen::Allocation {
    void* const volatile* setup;
    LanServerSelectionScreen* block = nullptr;
    LanServerSelectionScreen* result = nullptr;
    bool armed = false;
};
void LanServerSelectionScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<LanServerSelectionScreen*>(memory::runtime::Allocate(sizeof(LanServerSelectionScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void LanServerSelectionScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
LanServerSelectionScreen* LanServerSelectionScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
