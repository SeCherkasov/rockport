#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/session_search_screen.h"
#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL ConstructBaseScreen_586290(void*, void*);

void NFS_THISCALL ClearChoiceWidgets_535760(void*);
void* NFS_THISCALL SlotAt1c_78bcc0(void*);
}
namespace nfs::net {
int NFS_THISCALL Ask_535870(void*, int*);
int NFS_THISCALL Availability_78b260(void*);
}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }

namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
void* World() { return Global<void*>(NFS_AT(bss_0091CF90)); }
#define SEARCH_VOLATILES "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define SEARCH_ALL "eax", SEARCH_VOLATILES
#define SEARCH_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define SEARCH_PUSH(x) "pushl " x "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define SEARCH_ADD(x) "addl $" x ",%%esp\n\t.cfi_adjust_cfa_offset -" x "\n\t"

// Only these bounded outgoing intervals need assembly: native words remain
// pending across a getter/callback, publication, or another provider call.
void SEARCH_FRAME PublishCaption(SessionSearchScreen* screen) {
    asm volatile("movl %[screen],%%eax\n\tmovl 16(%%eax),%%esi\n\t"
        "pushl $0xde5ff65f\n\tcall " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "pushl %%eax\n\tpushl $0x1ab2b613\n\tpushl %%esi\n\t"
        "call " NFS_ASM_CODE(5395152) "\n\taddl $16,%%esp"
        : : [screen] "m"(screen) : "esi", SEARCH_ALL);
}
void SEARCH_FRAME SetSearchCallback(SessionSearchScreen* screen) {
    asm volatile("pushl $0\n\tpushl $0\n\tcall " NFS_ASM_CODE(7977664) "\n\t"
        "movl %%eax,%%ecx\n\tcall " NFS_ASM_CODE(7932272) "\n\t"
        "pushl %[screen]\n\tpushl $" NFS_ASM_CODE(5462656) "\n\t"
        "call " NFS_ASM_CODE(7977664) "\n\tmovl %%eax,%%ecx\n\t"
        "call " NFS_ASM_CODE(7932272)
        : : [screen] "m"(screen) : SEARCH_ALL);
}
void __attribute__((naked, noipa)) RemoveSearchCallback() {
    asm volatile(SEARCH_PUSH("$0") SEARCH_PUSH("$0") "call " NFS_ASM_CODE(7977664) "\n\t"
        "movl %%eax,%%ecx\n\tcall " NFS_ASM_CODE(7932272) "\n\t.cfi_adjust_cfa_offset -8\n\t"
        SEARCH_PUSH("$1") "pushl $" NFS_ASM_CODE(5320528) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7950208) "\n\tmovl %%eax,%%ecx\n\t"
        "call " NFS_ASM_CODE(7942512) "\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : : SEARCH_ALL);
}
void __attribute__((naked, noipa)) ArmSearchHandler() {
    asm volatile(SEARCH_PUSH("$1") "pushl $" NFS_ASM_CODE(5320528) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7950208) "\n\tmovl %%eax,%%ecx\n\t"
        "call " NFS_ASM_CODE(7942512) "\n\t.cfi_adjust_cfa_offset -8\n\tret" : : : SEARCH_ALL);
}
void SEARCH_FRAME PushSessionState(unsigned state) {
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%ecx\n\tpushl %[state]\n\t"
        "addl $308,%%ecx\n\tcall " NFS_ASM_CODE(5694208)
        : : [state] "m"(state) : SEARCH_ALL);
}
void SEARCH_FRAME PublishBucket(const int* bucket) {
    // 54a989..54a99c stores through the actual ECX returned by Bucket,
    // rather than a C++ copy of the world pointer captured before that call.
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%ecx\n\t"
        "testl $64,300(%%ecx)\n\tjnz 1f\n\tpushl %[bucket]\n\t"
        "call " NFS_ASM_CODE(5320256) "\n\taddl $4,%%esp\n\t"
        "movl %%eax,356(%%ecx)\n\tjmp 2f\n\t"
        "1: movl $6,356(%%ecx)\n\t2:"
        : : [bucket] "m"(bucket) : SEARCH_ALL);
}
void SEARCH_FRAME BuildRoomRequest(void* request) {
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%eax\n\t"
        "movl 356(%%eax),%%ecx\n\tpushl $1\n\tpushl %%ecx\n\t"
        "movb 321(%%eax),%%cl\n\tmovl 360(%%eax),%%eax\n\t"
        "xorl %%edx,%%edx\n\ttestb %%cl,%%cl\n\tsete %%dl\n\t"
        "pushl $0\n\tpushl $0\n\tmovl %[request],%%ecx\n\t"
        "pushl %%edx\n\tpushl %%eax\n\tpushl $100\n\t"
        "call " NFS_ASM_CODE(7912480)
        : : [request] "m"(request) : SEARCH_ALL);
}
int SEARCH_FRAME SendBuiltRequest(SessionSearchScreen* screen, void* request) {
    int result;
    asm volatile("pushl %[screen]\n\tpushl $" NFS_ASM_CODE(5320528) "\n\t"
        "pushl %[request]\n\tcall " NFS_ASM_CODE(7977664) "\n\t"
        "movl %%eax,%%ecx\n\tcall %P[send]"
        : "=a"(result) : [screen] "m"(screen), [request] "m"(request),
            [send] "i"(&net::RegistryRuntimePrefix::SendRoomSearch) : SEARCH_VOLATILES);
    return result;
}
int SEARCH_FRAME SendCachedRequest(SessionSearchScreen* screen) {
    int result;
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%edx\n\t"
        "movl 356(%%edx),%%eax\n\tpushl %[screen]\n\t"
        "pushl $" NFS_ASM_CODE(5320528) "\n\t"
        "movl %%eax," NFS_ASM_AT(bss_0091CBE0, +0x0, 0x0091cbe0) "+44\n\t"
        "pushl $" NFS_ASM_AT(bss_0091CBE0, +0x0, 0x0091cbe0) "\n\t"
        "call " NFS_ASM_CODE(7977664) "\n\tmovl %%eax,%%ecx\n\t"
        "call %P[send]"
        : "=a"(result) : [screen] "m"(screen),
            [send] "i"(&net::RegistryRuntimePrefix::SendRoomSearch) : SEARCH_VOLATILES);
    return result;
}
unsigned SEARCH_FRAME ChooseDetails(SessionSearchScreen* screen, void* block,
                                     unsigned* scratch, unsigned detail) {
    unsigned result;
    asm volatile("movl %[detail],%%eax\n\tcmpl $1,%%eax\n\tsete %%al\n\t"
        "movl %[scratch],%%ecx\n\tpushl %%ecx\n\tmovl %[screen],%%ecx\n\t"
        "movl %[block],%%esi\n\tmovb $0,93(%%esi)\n\t"
        "leal 1(%%eax,%%eax),%%eax\n\tmovb %%al,92(%%esi)\n\t"
        "call " NFS_ASM_CODE(5320592)
        : "=a"(result)
        : [screen] "m"(screen), [block] "m"(block), [scratch] "m"(scratch), [detail] "m"(detail)
        : "esi", SEARCH_VOLATILES);
    return result;
}
void __attribute__((naked, noipa)) ShowCreatedRoom() {
    asm volatile("movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ",%%edx\n\t"
        "movsbl 12(%%edx),%%eax\n\t" SEARCH_PUSH("%%eax")
        "call " NFS_ASM_CODE(5713952) "\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t" SEARCH_ADD("4")
        SEARCH_PUSH("$1") SEARCH_PUSH("%%eax") SEARCH_PUSH("$0")
        "pushl $" NFS_ASM_AT(rdata_0089AE20, +0x0, 0x0089ae20) "\n\t.cfi_adjust_cfa_offset 4\n\tcall " "nfs_screen_stack_switch" "\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : : SEARCH_ALL);
}
void SEARCH_FRAME ShowScreen(const char* name) {
    asm volatile("movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $0\n\tpushl $0\n\tpushl $0\n\tpushl %[name]\n\t"
        "call " "nfs_screen_stack_switch" : : [name] "m"(name) : SEARCH_ALL);
}
void __attribute__((naked, noipa)) ShowReadyRoom() {
    asm volatile("movl " NFS_ASM_AT(bss_0091CAE0, +0x0, 0x0091cae0) ",%%eax\n\t"
        SEARCH_PUSH("$0") SEARCH_PUSH("$0") SEARCH_PUSH("$0") "movb $1,1(%%eax)\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089AE20, +0x0, 0x0089ae20) "\n\t.cfi_adjust_cfa_offset 4\n\tcall " "nfs_screen_stack_switch" "\n\t.cfi_adjust_cfa_offset -16\n\tret"
        : : : SEARCH_ALL);
}
void SEARCH_FRAME ClearAndShowMain(SessionSearchScreen* screen) {
    asm volatile("pushl $0\n\tpushl $0\n\tpushl $0\n\t"
        "movl %[screen],%%eax\n\tmovl $0,60(%%eax)\n\t"
        "movb $0,46(%%eax)\n\tmovb $0,47(%%eax)\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $" NFS_ASM_AT(rdata_0089B044, +0x0, 0x0089b044) "\n\tcall " "nfs_screen_stack_switch"
        : : [screen] "m"(screen) : SEARCH_ALL);
}
void SEARCH_FRAME QueueExit(SessionSearchScreen* screen) {
    asm volatile("movl %[screen],%%eax\n\tmovl 16(%%eax),%%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ",%%ecx\n\t"
        "pushl $255\n\tpushl $-4\n\tpushl %%eax\n\tpushl $0x587c018b\n\t"
        "call " NFS_ASM_CODE(5336032)
        : : [screen] "m"(screen) : SEARCH_ALL);
    screen->advanced = 1;
}
void SEARCH_FRAME ResetChoice(SessionSearchScreen* screen) {
    asm volatile("pushl %[screen]\n\tpushl $" NFS_ASM_CODE(5320368) "\n\t"
        "call " NFS_ASM_CODE(7977664) "\n\tmovl %%eax,%%ecx\n\t"
        "call " NFS_ASM_CODE(7987008) : : [screen] "m"(screen) : SEARCH_ALL);
}
void SEARCH_FRAME PostSearchKey(SessionSearchScreen* screen) {
    asm volatile("movl %[screen],%%eax\n\tmovl 16(%%eax),%%eax\n\t"
        "pushl $0xb8a7c6cc\n\tpushl %%eax\n\tcall " NFS_ASM_CODE(5332624) "\n\taddl $8,%%esp"
        : : [screen] "m"(screen) : SEARCH_ALL);
}
void* SEARCH_FRAME ShowTimeout(SessionSearchScreen* screen) {
    void* result;
    asm volatile("movl %[screen],%%eax\n\tmovl 16(%%eax),%%eax\n\t"
        "pushl $0xe7c1621a\n\tpushl $0\n\tpushl $1\n\tpushl $1\n\t"
        "pushl $3\n\tpushl $2\n\tpushl $0x1a294dad\n\tpushl $0x5e112210\n\t"
        "pushl $0x96d7d398\n\tpushl $3\n\tpushl $" NFS_ASM_AT(rdata_0089EC24, +0x0, 0x0089ec24) "\n\t"
        "pushl %%eax\n\tcall " NFS_ASM_CODE(5869472) "\n\taddl $48,%%esp"
        : "=a"(result) : [screen] "m"(screen) : SEARCH_VOLATILES);
    return result;
}
void* SEARCH_FRAME ShowRetryError(SessionSearchScreen* screen) {
    void* result;
    asm volatile("movl %[screen],%%eax\n\tmovl 16(%%eax),%%esi\n\t"
        "pushl $0xf77b0d99\n\tcall " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "pushl %%eax\n\tpushl $1\n\tpushl $1\n\tpushl $0x417b2601\n\t"
        "pushl $1\n\tpushl $" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978) "\n\tpushl %%esi\n\t"
        "call " NFS_ASM_CODE(5867888) "\n\taddl $32,%%esp"
        : "=a"(result) : [screen] "m"(screen) : "esi", SEARCH_VOLATILES);
    return result;
}
void DismissDialog(SessionSearchScreen* screen) {
    void* const dialog = screen->dialog;
    if (dialog) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
    }
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}  // namespace

struct SessionSearchScreen::Lifetime {
    SessionSearchScreen* screen;
    const volatile unsigned* args;
    void* setup;
    volatile bool credit = false;
};
struct SessionSearchScreen::Creation {
    const volatile unsigned* args;
    void* volatile allocation = nullptr;
    SessionSearchScreen* volatile result = nullptr;
    volatile bool credit = false;
};
void SessionSearchScreen::ReleaseLifetime(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    if (life.credit) {
        life.credit = false;
        reinterpret_cast<::nfs::frontend::BaseScreen*>(life.screen)->Destroy();
    }
}
void SessionSearchScreen::ConstructStorage(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto* const screen = life.screen;
    ConstructBaseScreen_586290(screen, life.setup);
    auto* const source = reinterpret_cast<const volatile unsigned*>(life.args[1]);
    screen->advanced = 0;
    screen->creatingSession = 0;
    screen->searchSent = 0;
    screen->searchFailed = 0;
    Field<unsigned>(screen, 0) = NFS_AT(rdata_0089C9EC);
    screen->deadline = 0;
    screen->unk_34 = 0;
    screen->unk_35 = 0;
    screen->choiceReady = 0;
    screen->resultCount = 0;
    screen->dialog = nullptr;
    const unsigned mode = *source;
    screen->retryResult = 0;
    Field<unsigned char>(screen, 12) = 0;
    screen->mode = mode;
    void* const world = World();
    life.credit = true;
    Field<unsigned char>(world, 0x16c) = mode == 2;
    PublishCaption(screen);
    StartSearch(screen);
}
SessionSearchScreen* SessionSearchScreen::ConstructArguments(SessionSearchScreen* screen,
                                                              const volatile unsigned* args) {
    void* const setup = reinterpret_cast<void*>(args[0]);
    Lifetime life{screen, args, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &life);
    return screen;
}
SessionSearchScreen* NFS_THISCALL SessionSearchScreen::Initialize(SessionSearchScreen*, void*, const unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\t" SEARCH_PUSH("%%eax") SEARCH_PUSH("%%ecx")
        "call %P[body]\n\t" SEARCH_ADD("8") "ret $8"
        : : [body] "i"(&ConstructArguments) : "memory");
}
void SessionSearchScreen::DestroyStorage(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    Field<unsigned>(life.screen, 0) = NFS_AT(rdata_0089C9EC);
    const int profiles = Field<int>(World(), 0x19c);
    life.credit = true;
    if (profiles >= 2) {
        RemoveSearchCallback();
        PushSessionState(2);
    }
    life.credit = false;
    reinterpret_cast<::nfs::frontend::BaseScreen*>(life.screen)->Destroy();
}
void NFS_THISCALL SessionSearchScreen::Destroy(SessionSearchScreen* screen) {
    Lifetime life{screen, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &life);
}
SessionSearchScreen* SessionSearchScreen::DeleteArguments(SessionSearchScreen* screen,
                                                           const volatile unsigned char* flags) {
    SessionSearchScreen* volatile held = screen;
    Destroy(held);
    if (*flags & 1) {
        CodeAt<void*(void*)>(0x652b00)(held);
    }
    return held;
}
SessionSearchScreen* NFS_THISCALL SessionSearchScreen::Delete(SessionSearchScreen*, unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\t" SEARCH_PUSH("%%eax") SEARCH_PUSH("%%ecx")
        "call %P[body]\n\t" SEARCH_ADD("8") "ret $4"
        : : [body] "i"(&DeleteArguments) : "memory");
}
void SessionSearchScreen::CreateStorage(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    creation.allocation = memory::runtime::Allocate(0x48);
    creation.credit = true;
    if (creation.allocation) {
        const unsigned second = creation.args[1];
        const unsigned first = creation.args[0];
        creation.result = Initialize(static_cast<SessionSearchScreen*>(creation.allocation),
            reinterpret_cast<void*>(first), reinterpret_cast<const unsigned*>(second));
    }
    creation.credit = false;
}
void SessionSearchScreen::ReleaseCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    if (creation.credit) {
        creation.credit = false;
        ::nfs::memory::runtime::Release(creation.allocation);
    }
}
SessionSearchScreen* SessionSearchScreen::CreateArguments(const volatile unsigned* args) {
    Creation creation{args};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &creation);
    return creation.result;
}
SessionSearchScreen* SessionSearchScreen::Create(void*, const unsigned*) {
    asm volatile("leal 4(%%esp),%%eax\n\t" SEARCH_PUSH("%%eax")
        "call %P[body]\n\t" SEARCH_ADD("4") "ret"
        : : [body] "i"(&CreateArguments) : "memory");
}

void NFS_THISCALL SessionSearchScreen::StartSearch(SessionSearchScreen* screen) {
    screen->deadline = Global<unsigned>(NFS_AT(publishedWallClockTicks)) + 0x4e20u;
    void* const initialWorld = World();
    const unsigned flags = Field<unsigned>(initialWorld, 0x12c);
    int bucket = 0;
    if (!(flags & 64) && nfs::net::Ask_535870(screen, &bucket)) {
        return;
    }
    SetSearchCallback(screen);
    PublishBucket(&bucket);
    int result;
    if (screen->mode == 2) {
        unsigned char request[0x34];
        BuildRoomRequest(request);
        result = SendBuiltRequest(screen, request);
    }
    else {
        result = SendCachedRequest(screen);
    }
    if (result < 0) {
        screen->searchFailed = 1;
        return;
    }
    screen->searchSent = 1;
    PushSessionState(3);
}
void NFS_THISCALL SessionSearchScreen::CreateSession(SessionSearchScreen* screen) {
    const bool room = screen->mode == 2;
    screen->creatingSession = 1;
    void* const world = World();
    auto* const block = static_cast<unsigned char*>(world) + 0x134;
    unsigned scratch;
    unsigned detail;
    if (room) {
        detail = Field<unsigned>(world, 0x168);
        const unsigned flags = Field<unsigned>(world, 0x12c);
        scratch = detail;
        if (!(flags & 64)) {
            Field<unsigned char>(block, 0x0d) = 1;
        }
        Field<unsigned char>(block, 0x0f) = 1;
        Field<unsigned char>(block, 0x2b) = 1;
    }
    else {
        const unsigned first = Global<unsigned>(NFS_AT(bss_0091CBE0, 8));
        detail = Global<unsigned>(NFS_AT(bss_0091CBE0, 4));
        scratch = detail;
        Field<unsigned char>(block, 0x0d) = first != 1;
        const unsigned second = Global<unsigned>(NFS_AT(bss_0091CBE0, 12));
        Field<unsigned char>(block, 0x0f) = second != 1;
        const unsigned third = Global<unsigned>(NFS_AT(bss_0091CBE0, 16));
        Field<unsigned char>(block, 0x2b) = third != 1;
    }
    const unsigned answer = ChooseDetails(screen, block, &scratch, detail);
    const unsigned adjusted = *static_cast<volatile unsigned*>(&scratch);
    Field<unsigned>(block, 0x58) = answer;
    Field<unsigned>(block, 0x34) = adjusted;
    const bool wide = Field<int>(block, 0x30) > 5;
    Field<unsigned char>(block, 0x0e) = 1;
    Field<unsigned char>(block, 0x0c) = 1;
    Field<unsigned char>(block, 0x04) = 2;
    Field<unsigned char>(block, 0x10) = 0;
    Field<unsigned char>(block, 0x3f) = 0;
    Field<unsigned>(block, 0x08) = 0;
    Field<unsigned>(block, 0x2c) = 5u + wide;
    Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CAE0)), 1) = 1;
    ShowCreatedRoom();
    screen->advanced = 1;
}
bool SessionSearchScreen::TryAdvanceToResults(SessionSearchScreen* screen) {
    if (!screen->searchFailed) {
        if (screen->mode == 2) {
            bool ready;
            if (screen->creatingSession && screen->resultCount > 0) {
                ready = screen->choiceReady != 0;
                if (!ready) {
                    ClearChoiceWidgets_535760(screen);
                    ready = screen->choiceReady != 0;
                }
            }
            else {
                ready = screen->choiceReady != 0;
            }
            if (ready && screen->resultCount > 0) {
                ShowReadyRoom();
                screen->advanced = 1;
                return true;
            }
        }
        else if (screen->resultCount > 0) {
            ShowScreen(Text(NFS_AT(rdata_0089AE0C)));
            screen->advanced = 1;
            return true;
        }
    }
    return false;
}
void SessionSearchScreen::ShowTimeoutIfDue(SessionSearchScreen* screen) {
    if (__builtin_bit_cast(int, static_cast<unsigned>(screen->deadline)) >=
        Global<int>(NFS_AT(publishedWallClockTicks))) {
        return;
    }
    if ((!screen->searchSent && !screen->searchFailed) || screen->dialog) {
        return;
    }
    if (screen->choiceReady) {
        ResetChoice(screen);
        screen->choiceReady = 0;
    }
    screen->dialog = ShowTimeout(screen);
}
void SessionSearchScreen::Tick(SessionSearchScreen* screen) {
    if (screen->advanced || static_cast<void* const volatile&>(::nfs::frontend::ActiveInGameDialogSlot()) != nullptr ||
        nfs::net::Availability_78b260(reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()))) {
        return;
    }
    if (screen->unk_34) {
        if (!screen->unk_35) {
            QueueExit(screen);
        }
        return;
    }
    if (TryAdvanceToResults(screen)) {
        return;
    }
    ShowTimeoutIfDue(screen);
}
void SessionSearchScreen::HandleSearchAgain(SessionSearchScreen* screen) {
    DismissDialog(screen);
    const unsigned mode = screen->mode;
    screen->dialog = nullptr;
    screen->searchSent = 0;
    screen->searchFailed = 0;
    if (mode != 2) {
        ShowScreen(Text(NFS_AT(rdata_0089DEEC)));
        return;
    }
    PostSearchKey(screen);
    ArmSearchHandler();
    StartSearch(screen);
}
void SessionSearchScreen::HandleRetryResult(SessionSearchScreen* screen) {
    if (void* const dialog = screen->dialog) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        screen->dialog = nullptr;
    }
    if (!screen->retryResult) {
        StartSearch(screen);
        return;
    }
    screen->dialog = ShowRetryError(screen);
}
void SessionSearchScreen::Route(SessionSearchScreen* screen, unsigned message) {
    switch (message) {
    case 0x35f8620b:
        PostSearchKey(screen);
        return;
    case 0xe1fde1d1:
        ShowScreen(Text(NFS_AT(rdata_0089B044)));
        DismissDialog(screen);
        screen->dialog = nullptr;
        screen->advanced = 1;
        return;
    case 0x87f32b2a:
    case 0x0c407210:
    case 0x911ab364:
        if (screen->unk_35 || screen->creatingSession || screen->advanced) {
            return;
        }
        if (!SlotAt1c_78bcc0(nfs::sweep13::GetSingleton_79bac0())) {
            QueueExit(screen);
        }
        return;
    case 0xc98356ba:
        Tick(screen);
        return;
    case static_cast<unsigned>(DialogChoice::ReturnToMain):
        DismissDialog(screen);
        ClearAndShowMain(screen);
        return;
    case static_cast<unsigned>(DialogChoice::CreateSession):
        DismissDialog(screen);
        screen->dialog = nullptr;
        screen->searchSent = 0;
        screen->searchFailed = 0;
        CreateSession(screen);
        return;
    case static_cast<unsigned>(DialogChoice::SearchAgain):
        HandleSearchAgain(screen);
        return;
    case 0x4ebed0a1:
        HandleRetryResult(screen);
        return;
    default:
        return;
    }
}
void NFS_THISCALL SessionSearchScreen::Notify(SessionSearchScreen*, unsigned, unsigned, unsigned, unsigned) {
    // Native snapshots the first actual message at entry, before any callbacks.
    asm volatile("movl 4(%%esp),%%eax\n\t" SEARCH_PUSH("%%eax") SEARCH_PUSH("%%ecx")
        "call %P[body]\n\t" SEARCH_ADD("8") "ret $16"
        : : [body] "i"(&Route) : "memory");
}

NFS_BIND_CODE(0x005546a0, SessionSearchScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x005546a0, SessionSearchScreen::Initialize);
NFS_BIND_CODE(0x00521b50, SessionSearchScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00521b50, SessionSearchScreen::Destroy);
NFS_BIND_CODE(0x00535740, SessionSearchScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00535740, SessionSearchScreen::Delete);
NFS_BIND_CODE(0x0055bf70, SessionSearchScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0055bf70, SessionSearchScreen::Create);
NFS_BIND_CODE(0x00535970, SessionSearchScreen::CreateSession);
NFS_DIAGNOSTIC_CODE(0x00535970, SessionSearchScreen::CreateSession);
NFS_BIND_CODE(0x0054a910, SessionSearchScreen::StartSearch);
NFS_DIAGNOSTIC_CODE(0x0054a910, SessionSearchScreen::StartSearch);
NFS_BIND_CODE(0x00554750, SessionSearchScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x00554750, SessionSearchScreen::Notify);

}  // namespace nfs::frontend
