#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/online_ranking_board.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/option_row_presentation.h"
#include "game/frontend/screens/online_leaderboard_screen.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::net {
void* NFS_THISCALL Construct_51a2f0(void*);
unsigned NFS_THISCALL ClearBlock_78b7d0(void*);
}
namespace nfs::sweep04 { void NFS_THISCALL ResetTableUsingSingleton_795060(void*); }
namespace nfs::sweep13 {
void* GetSingleton_796d30();
void* GetSingleton_799f50();
}
namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);


namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Package(OnlineLeaderboardScreen* screen) {
    return static_cast<volatile OnlineLeaderboardScreen*>(screen)->base.packageName;
}
#define BOARD_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define BOARD_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define BOARD_SAVE_ESI BOARD_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define BOARD_RESTORE_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}

struct OnlineLeaderboardScreen::Lifetime {
    OnlineLeaderboardScreen* volatile screen;
    void* volatile owner;
    volatile unsigned credits = 0;
};
struct OnlineLeaderboardScreen::Creation {
    const volatile unsigned* ownerCell;
    void* volatile block = nullptr;
    OnlineLeaderboardScreen* volatile result = nullptr;
    volatile bool armed = false;
};

void OnlineLeaderboardScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credits == 0) return;
    state.credits = 0;
    state.screen->base.Destroy();
}
void OnlineLeaderboardScreen::InitializeLayout(OnlineLeaderboardScreen* screen) {
    static_cast<volatile OnlineLeaderboardScreen*>(screen)->base.table = NFS_AT(rdata_0089F044, 4);
    screen->sessionTable = NFS_AT(rdata_0089F044);
    screen->state = 0;
    screen->initialSort = 3;
    screen->selectedRow = -1;
    screen->page = 0;
    screen->sortMode = 2;
    screen->selectedColumn = -1;
}
void OnlineLeaderboardScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.owner);
    screen->sessionTable = NFS_AT(leaderboardSessionDispatch);
    state.credits = 1;
    InitializeLayout(screen);
    nfs::net::Construct_51a2f0(screen->networkRecord);
    BindScrollbars(screen);

    screen->word33c = 1;
    screen->word340 = 1;
    screen->flag344 = 0;
    screen->word348 = 0;
    // Native leaves +34C untouched; later methods own that word.
    screen->currentColumn = 2;
    screen->word354 = 0;
    screen->word358 = 2;
    screen->word35c = 0;
    FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
    ConfigureColumns(screen);

    const int answer = RequestPage(screen);
    if (answer < 0) {
        ShowFetchFailure(screen);
    } else {
        if (answer == 0) OnlineRankingBoard::StartPendingAction(
            reinterpret_cast<Class_0089F044*>(screen));
        StopStartupScript(screen);
        PublishFinalLabels(screen);
    }
    state.credits = 0;
}
OnlineLeaderboardScreen* OnlineLeaderboardScreen::InitializeArguments(
    OnlineLeaderboardScreen* screen, const volatile unsigned* cell) {
    // The original reads the incoming owner before the base callback.
    Lifetime state{screen, reinterpret_cast<void*>(*cell)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &state);
    return state.screen;
}
OnlineLeaderboardScreen* NFS_THISCALL OnlineLeaderboardScreen::Initialize(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" BOARD_PUSH("%%eax") BOARD_PUSH("%%ecx")
        "call %P[entry]\n\t" BOARD_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}
void OnlineLeaderboardScreen::ConfigureColumns(OnlineLeaderboardScreen* incoming) {
    OnlineLeaderboardScreen* volatile screen = incoming;
    // The first package is held before publishing the column keys.
    const char* const package = Package(screen);
    screen->columnKeys[0] = 0x034fa2c1u;
    screen->columnKeys[1] = 0xb94fd70eu;
    screen->columnKeys[2] = 0x6f547e4cu;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(package), 0xca5bcc10u, 0x99602893u);
    reinterpret_cast<OptionRowPresentation*>(screen)->BlankLeaderboardRows(1, 10);
    PublishSortLabels(screen);
}
void OnlineLeaderboardScreen::StopStartupScript(OnlineLeaderboardScreen* incoming) {
    OnlineLeaderboardScreen* volatile screen = incoming;
    const char* const name = Package(screen);
    if (name == nullptr) return;
    void* const package = ScreenPackageStack::FindCurrentPackage(name);
    if (package == nullptr) return;
    void* const object = static_cast<FEPackage*>(package)->FindObjectByHash(0x9321399cu);
    if (object == nullptr) return;
    void* const script = static_cast<::nfs::frontend::FEObject*>(object)->FindScript(reinterpret_cast<const void*>(0x001b20c4u));
    if (script == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(object)->MakeScriptCurrent(script, 0);
    Field<unsigned>(script, 0x10) = 0;
}

void OnlineLeaderboardScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile OnlineLeaderboardScreen*>(screen)->base.table = NFS_AT(rdata_0089F044, 4);
    screen->sessionTable = NFS_AT(rdata_0089F044);
    void* const dialog = screen->dialog;
    // Arm base cleanup after reading the dialog.
    state.credits = 1;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        screen->dialog = nullptr;
    }
    DisarmCallback(reinterpret_cast<void*>(&OnlineRankingBoard::CompletePendingAction));
    DisarmCallback(CodeAddress<void*>(0x005246f0u));
    nfs::net::ClearBlock_78b7d0(nfs::sweep13::GetSingleton_799f50());
    nfs::sweep04::ResetTableUsingSingleton_795060(nfs::sweep13::GetSingleton_799f50());
    FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    state.credits = 0;
    screen->base.Destroy();
}
void NFS_THISCALL OnlineLeaderboardScreen::Destroy(OnlineLeaderboardScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &state);
}

// The following small kernels retain packets that remain pending across calls.
void OnlineLeaderboardScreen::BindScrollbars(OnlineLeaderboardScreen*) {
    asm volatile(BOARD_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("$0") BOARD_PUSH("$1") BOARD_PUSH("$1") BOARD_PUSH("%[vertical]") BOARD_PUSH("%%eax")
        "movl $0, 0x26c(%%esi)\n\tmovb $0, 0x270(%%esi)\n\tmovl $0, 0x280(%%esi)\n\t"
        "leal 0x284(%%esi), %%ecx\n\tcall " NFS_ASM_CODE(5722320) "\n\t.cfi_adjust_cfa_offset -20\n\t"
        "movl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("$0") BOARD_PUSH("$1") BOARD_PUSH("$0") BOARD_PUSH("%[horizontal]") BOARD_PUSH("%%eax")
        "leal 0x2e0(%%esi), %%ecx\n\tcall " NFS_ASM_CODE(5722320) "\n\t.cfi_adjust_cfa_offset -20\n\t"
        BOARD_RESTORE_ESI "ret"
        : : [vertical] "i"(NFS_AT(rdata_0089E8AC)), [horizontal] "i"(NFS_AT(rdata_0089F198)) : "memory");
}
void OnlineLeaderboardScreen::PublishSortLabels(OnlineLeaderboardScreen*) {
    asm volatile(BOARD_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("$0xb90429ea") BOARD_PUSH("$0x7326e44c") BOARD_PUSH("%%eax") "call %P[language]\n\t"
        "movl 0x350(%%esi), %%eax\n\tmovl %[keys], %%edx\n\tmovl (%%edx,%%eax,4), %%ecx\n\t"
        "movl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("%%ecx") BOARD_PUSH("$0x2caec5d0") BOARD_PUSH("%%eax") "call %P[language]\n\t"
        BOARD_ADD("24") BOARD_RESTORE_ESI "ret"
        : : [language] "i"(&::nfs::frontend::language::SetObjectTextKey), [keys] "i"(NFS_AT(data_008F33D8)) : "memory");
}
int OnlineLeaderboardScreen::RequestPage(OnlineLeaderboardScreen*) {
    asm volatile("movl 4(%%esp), %%eax\n\t" BOARD_PUSH("%%eax")
        BOARD_PUSH("$" NFS_ASM_CODE(5392112)) "addl $0x48, %%eax\n\t" BOARD_PUSH("%%eax")
        "call %P[singleton]\n\tmovl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7969808) "\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        : : [singleton] "i"(&nfs::sweep13::GetSingleton_796d30) : "memory");
}
void OnlineLeaderboardScreen::ShowFetchFailure(OnlineLeaderboardScreen*) {
    asm volatile(BOARD_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 16(%%esi), %%esi\n\t"
        BOARD_PUSH("$0x6cf6e689") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        BOARD_PUSH("%%eax") BOARD_PUSH("$0x911ab364") BOARD_PUSH("$0x911ab364")
        BOARD_PUSH("$0x417b2601") BOARD_PUSH("$1") BOARD_PUSH("%[empty]") BOARD_PUSH("%%esi")
        "call " NFS_ASM_CODE(5867888) "\n\t" BOARD_ADD("32") BOARD_RESTORE_ESI "ret"
        : : [empty] "i"(NFS_AT(sharedZeroSentinel)) : "memory");
}
void OnlineLeaderboardScreen::PublishFinalLabels(OnlineLeaderboardScreen*) {
    asm volatile(BOARD_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("$0xe9a7da00") BOARD_PUSH("$0x001450dd") BOARD_PUSH("%%eax") "call %P[language]\n\t"
        "movl 16(%%esi), %%eax\n\t"
        BOARD_PUSH("$0x034fa2c1") BOARD_PUSH("$0x116d2d5c") BOARD_PUSH("%%eax") "call %P[language]\n\t"
        BOARD_ADD("24") BOARD_RESTORE_ESI "ret"
        : : [language] "i"(&::nfs::frontend::language::SetObjectTextKey) : "memory");
}
void OnlineLeaderboardScreen::DisarmCallback(void*) {
    asm volatile(BOARD_PUSH("$1") BOARD_PUSH("8(%%esp)") "call %P[singleton]\n\t"
        "movl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7942512) "\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [singleton] "i"(&::nfs::net::LobbyCore::Global) : "memory");
}

void OnlineLeaderboardScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x360u);
    state.armed = true;
    void* const block = state.block;
    if (block != nullptr) state.result = Initialize(block, reinterpret_cast<void*>(*state.ownerCell));
    state.armed = false;
}
void OnlineLeaderboardScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
OnlineLeaderboardScreen* OnlineLeaderboardScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineLeaderboardScreen* OnlineLeaderboardScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" BOARD_PUSH("%%eax") "call %P[entry]\n\t"
        BOARD_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}
OnlineLeaderboardScreen* OnlineLeaderboardScreen::DeleteArguments(
    OnlineLeaderboardScreen* screen, const volatile unsigned char* cell) {
    OnlineLeaderboardScreen* volatile held = screen;
    Destroy(held);
    if ((*cell & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
OnlineLeaderboardScreen* NFS_THISCALL OnlineLeaderboardScreen::Delete(OnlineLeaderboardScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" BOARD_PUSH("%%eax") BOARD_PUSH("%%ecx")
        "call %P[entry]\n\t" BOARD_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

__attribute__((naked, noipa)) void* NFS_THISCALL ConstructLeaderboardScreen_562360(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&OnlineLeaderboardScreen::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Destroy_560150(void*) {
    asm volatile("jmp %P0" : : "i"(&OnlineLeaderboardScreen::Destroy) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00562360, nfs::frontend::ConstructLeaderboardScreen_562360);
NFS_DIAGNOSTIC_CODE(0x00562360, nfs::frontend::ConstructLeaderboardScreen_562360);
NFS_BIND_CODE(0x00560150, nfs::frontend::Destroy_560150);
NFS_DIAGNOSTIC_CODE(0x00560150, nfs::frontend::Destroy_560150);
NFS_BIND_CODE(0x005625a0, nfs::frontend::OnlineLeaderboardScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005625a0, nfs::frontend::OnlineLeaderboardScreen::Delete);
NFS_BIND_CODE(0x00563c50, nfs::frontend::OnlineLeaderboardScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00563c50, nfs::frontend::OnlineLeaderboardScreen::Create);

#undef BOARD_PUSH
#undef BOARD_ADD
#undef BOARD_SAVE_ESI
#undef BOARD_RESTORE_ESI
