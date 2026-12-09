#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/language/language_services.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/runtime/process_state.h"
#include "game/frontend/screens/base_screen.h"
#include "game/net/link/network_link_runtime.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_connecting_screen.h"
#include "game/frontend/screens/session_search_screen.h"
#include "game/frontend/screens/onlineloginscreenmanager.h"
#include "game/frontend/online/uionlinelogin.h"
#include "game/frontend/engine/fengine.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);

}
namespace nfs::net {
void* OnceObject_794790();
}
namespace nfs::stl { bool NFS_THISCALL FirstWordSet(const unsigned*); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
OnlineLoginScreenManager* CurrentFlow() { return Global<OnlineLoginScreenManager*>(NFS_AT(bss_0091CA68)); }
void* Package(OnlineConnectingScreen* screen) {
    return const_cast<char*>(static_cast<volatile OnlineConnectingScreen*>(screen)->base.packageName);
}
#define CONNECT_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define CONNECT_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define CONNECT_ESI CONNECT_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define CONNECT_POP_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct OnlineConnectingScreen::Construction {
    OnlineConnectingScreen* screen;
    void* setup;
    volatile bool baseCredit = false;
};
struct OnlineConnectingScreen::Creation {
    const volatile unsigned* argumentCell;
    void* volatile allocation = nullptr;
    OnlineConnectingScreen* volatile result = nullptr;
    volatile bool allocationCredit = false;
};
void OnlineConnectingScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        reinterpret_cast<::nfs::frontend::BaseScreen*>(state.screen)->Destroy();
    }
}
void OnlineConnectingScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.setup);
    state.baseCredit = true;
    static_cast<volatile OnlineConnectingScreen*>(screen)->base.table = NFS_AT(rdata_0089B230, 0x64);
    screen->loginResult = 0;
    screen->dialog = nullptr;
    screen->canCancel = 0;
    screen->handedOff = 0;
    screen->loginAnswered = 0;
    screen->broadcastSent = 0;
    screen->countdown = 0xffffffffu;
    unsigned status = 0xd5344356u;
    if (nfs::stl::FirstWordSet(static_cast<const unsigned*>(nfs::net::OnceObject_794790()))) {
        status = (Field<unsigned>(Global<void*>(NFS_AT(bss_0091CF90)), 0x12c) & 0x40u)
                     ? 0x60129941u : 0x1b9c916eu;
    }
    if (SetStatusAndReadSession(screen, status) == 0) StartSession();
    screen->phase = 1;
    if (Global<unsigned char>(NFS_AT(bss_0091CA6F)) == 0) screen->canCancel = 1;
    state.baseCredit = false;
}
OnlineConnectingScreen* NFS_THISCALL OnlineConnectingScreen::Initialize(OnlineConnectingScreen* screen, void* setup) {
    Construction state{screen, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return screen;
}
unsigned OnlineConnectingScreen::SetStatusAndReadSession(OnlineConnectingScreen*, unsigned) {
    // Language's three cdecl words remain pending across the fresh session read.
    asm volatile("movl 4(%%esp), %%eax\n\tmovl 16(%%eax), %%eax\n\t"
        CONNECT_PUSH("8(%%esp)") CONNECT_PUSH("$0x42adb44c") CONNECT_PUSH("%%eax")
        "call " NFS_ASM_CODE(5394976) "\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t"
        "movl 412(%%eax), %%eax\n\t" CONNECT_ADD("12") "ret" : : : "memory");
}
void OnlineConnectingScreen::StartSession() {
    asm volatile("movl $%c[ring], %%ecx\n\tcall %P[link_start]\n\t"
        CONNECT_PUSH("$0") CONNECT_PUSH("$0") "call " NFS_ASM_CODE(8637712) "\n\t"
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t" CONNECT_ADD("8")
        CONNECT_PUSH("$1") "addl $308, %%ecx\n\tcall " NFS_ASM_CODE(5694208) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : [link_start] "i" (&::nfs::net::NetworkLinkRuntime::Start),
        [ring] "i" (::nfs::net::SessionRingOwner::GlobalImmediate()) : "memory");
}
void OnlineConnectingScreen::ShowUpdateRequired(OnlineConnectingScreen*) {
    asm volatile(CONNECT_ESI "movl 8(%%esp), %%eax\n\tmovl 16(%%eax), %%esi\n\t"
        CONNECT_PUSH("$0x10073c4f") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        CONNECT_PUSH("%%eax") CONNECT_PUSH("$1") CONNECT_PUSH("$0x2c0e485a") CONNECT_PUSH("$0x2c0e485a")
        CONNECT_PUSH("$0xa8de4cd2") CONNECT_PUSH("$0x1a294dad") CONNECT_PUSH("$0x417b2601")
        CONNECT_PUSH("$1") CONNECT_PUSH("$" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978)) CONNECT_PUSH("%%esi")
        "call " NFS_ASM_CODE(5868464) "\n\t" CONNECT_ADD("44") CONNECT_POP_ESI "ret" : : : "memory");
}
void OnlineConnectingScreen::BroadcastCancel() {
    void* const holder = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned head = reinterpret_cast<unsigned>(Field<void*>(holder, 0)) + 0xd8u;
    if (head != 0) {
        void* node = *reinterpret_cast<void* volatile*>(head + 8);
        while (node != nullptr) {
            static_cast<FEngine*>(Field<void*>(holder, 0))->QueueMessage(
                reinterpret_cast<void*>(0x461a18eeu), nullptr, node,
                reinterpret_cast<void*>(0xffffffffu), nullptr);
            node = Field<void*>(node, 4);
        }
    }
    broadcastSent = 1;
}
void OnlineConnectingScreen::Cancel() {
    void* const heldDialog = dialog;
    if (heldDialog != nullptr) { ::nfs::frontend::OwnedDialogSession::Dismiss(heldDialog); dialog = nullptr; }
    if (handedOff != 0) return;
    if (Field<unsigned char>(CurrentFlow(), 0xd) != 0 &&
        !nfs::stl::FirstWordSet(static_cast<const unsigned*>(nfs::net::OnceObject_794790()))) return;
    handedOff = 1;
    OnlineLoginScreenManager::MovePrevious(CurrentFlow());
}
unsigned OnlineConnectingScreen::CompleteLogin(OnlineConnectingScreen*) {
    // 55BEF0 retains the step's full EAX when loginResult is not two. A C++
    // volatile load can overwrite it, so keep the native memory comparison.
    asm volatile(CONNECT_ESI "movl 8(%%esp), %%esi\n\tmovl %%esi, %%ecx\n\t"
        "call %c[step]\n\tcmpl $2, 44(%%esi)\n\tjne 1f\n\t"
        "movl %c[flow], %%ecx\n\tcall %c[next]\n\t"
        "call " NFS_ASM_CODE(5318240) "\n\t1:\n\t" CONNECT_POP_ESI "ret"
        : : [step] "i"(&UIOnlineLogin::ProcessLobbyLogin), [flow] "i"(NFS_AT(bss_0091CA68)),
            [next] "i"(&OnlineLoginScreenManager::MoveNext) : "memory");
}
void NFS_THISCALL OnlineConnectingScreen::Notify(OnlineConnectingScreen* screen, unsigned message,
                                               unsigned, unsigned, unsigned) {
    switch (message) {
    case 0xc98356bau: CompleteLogin(screen); return;
    case 0xa8de4cd2u:
        if (CodeAt<int()>(0x006cbd20u)() > 0x20) {
            static_cast<volatile unsigned&>(
                ::nfs::game::ProcessState::QuitRequestWord()) = 1u;
        }
        else ShowUpdateRequired(screen);
        return;
    case 0x80e8874fu:
        Field<unsigned char>(CurrentFlow(), 0x10) = 1;
        Field<unsigned char>(CurrentFlow(), 0xf) = 1;
        OnlineLoginScreenManager::MoveNext(CurrentFlow());
        return;
    case 0x94292dd0u: {
        void* const package = Package(screen);
        screen->handedOff = 1;
        CodeAt<void(void*)>(0x00533460u)(package);
        return;
    }
    case 0x7e998e5eu: {
        if (Global<unsigned char>(NFS_AT(bss_0091CA6F)) == 0) return;
        auto* const flow = CurrentFlow();
        Global<unsigned char>(NFS_AT(bss_0091CA6F)) = 0;
        Global<unsigned char>(NFS_AT(bss_0091CA70)) = 0;
        if (screen->broadcastSent != 0) OnlineLoginScreenManager::MovePrevious(flow);
        else OnlineLoginScreenManager::MoveNext(flow);
        return;
    }
    case 0x5afe12f4u:
        screen->countdown = Global<unsigned char>(NFS_AT(bss_0091CA70)) != 0 ? 30u : 25u;
        return;
    case 0x5577a88bu:
        if (Global<unsigned char>(NFS_AT(bss_0091CA6F)) != 0) screen->BroadcastCancel();
        else OnlineLoginScreenManager::MovePrevious(CurrentFlow());
        return;
    case 0x0c407210u: case 0x406415e3u: screen->Cancel(); return;
    default: return;
    }
}
void OnlineConnectingScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(sizeof(OnlineConnectingScreen));
    state.allocationCredit = true;
    if (state.allocation != nullptr) state.result = Initialize(static_cast<OnlineConnectingScreen*>(state.allocation),
        reinterpret_cast<void*>(*state.argumentCell));
    state.allocationCredit = false;
}
void OnlineConnectingScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.allocationCredit) {
        state.allocationCredit = false;
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
OnlineConnectingScreen* OnlineConnectingScreen::CreateArguments(const volatile unsigned* cell) {
    void* const application = Global<void*>(NFS_AT(bss_0091CF90));
    const int phase = Field<int>(application, 0x180);
    if (phase == 2) {
        // Native captures the input before clearing this phase; phase 3 loads it afterwards.
        void* const setup = reinterpret_cast<void*>(*cell);
        Field<int>(application, 0x180) = 0;
        unsigned kind = 2;
        return reinterpret_cast<OnlineConnectingScreen*>(SessionSearchScreen::Create(setup, &kind));
    }
    if (phase == 3) {
        Field<int>(application, 0x180) = 0;
        void* const setup = reinterpret_cast<void*>(*cell);
        unsigned kind = 3;
        return reinterpret_cast<OnlineConnectingScreen*>(SessionSearchScreen::Create(setup, &kind));
    }
    if (phase != 0) return nullptr;
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineConnectingScreen* OnlineConnectingScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" CONNECT_PUSH("%%eax")
        "call %P[body]\n\t" CONNECT_ADD("4") "ret" : : [body] "i"(&CreateArguments) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00533650, nfs::frontend::OnlineConnectingScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x00533650, nfs::frontend::OnlineConnectingScreen::Initialize);
NFS_BIND_CODE(0x0055bd10, nfs::frontend::OnlineConnectingScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x0055bd10, nfs::frontend::OnlineConnectingScreen::Notify);
NFS_BIND_CODE(0x00570910, nfs::frontend::OnlineConnectingScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570910, nfs::frontend::OnlineConnectingScreen::Create);
