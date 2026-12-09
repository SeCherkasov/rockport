#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/fe_scroll_bar.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/overall_rankings_screen.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::net {
void* NFS_THISCALL Construct_51a2f0(void*);
unsigned NFS_THISCALL ClearBlock_78b7d0(void*);
int Slot_78b800(int, int, int);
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
const char* Package(OverallRankingsScreen* screen) {
    return static_cast<volatile OverallRankingsScreen*>(screen)->base.packageName;
}
void CopySelectedName(volatile char* destination, const char* source) {
    constexpr unsigned capacity = sizeof(::nfs::copy::Data_008F3300::text_prefix);
    for (unsigned i = 0; i + 1u < capacity; ++i) {
        const char value = source[i];
        destination[i] = value;
        if (value == '\0') { return; }
    }
    destination[capacity - 1u] = '\0';
}
#define OVERALL_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define OVERALL_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define OVERALL_SAVE_ESI OVERALL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define OVERALL_RESTORE_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct OverallRankingsScreen::Lifetime {
    OverallRankingsScreen* volatile screen;
    void* volatile owner;
    volatile unsigned credits = 0;
};
struct OverallRankingsScreen::Creation {
    const volatile unsigned* ownerCell;
    void* volatile allocation = nullptr;
    OverallRankingsScreen* volatile result = nullptr;
    volatile bool armed = false;
};
struct OverallRankingsScreen::TailDispatch {
    void* volatile stack;
    volatile unsigned route;
};

void OverallRankingsScreen::ReleaseLifetime(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credits == 0) return;
    state.credits = 0;
    state.screen->base.Destroy();
}
void OverallRankingsScreen::InitializeStorage(Lifetime& state) {
    auto* const screen = state.screen;
    ConstructBaseScreen_586290(screen, state.owner);
    state.credits = 1;
    static_cast<volatile OverallRankingsScreen*>(screen)->base.table = NFS_AT(rdata_0089ECAC, 0x10);
    screen->column = 0;
    screen->page = 0;
    screen->sessionSlot = -1;
    screen->sessionResult = -1;
    nfs::net::Construct_51a2f0(screen->record);
    ConstructSlider(&state);
    screen->selectedRow = 1;
    screen->flag2D8 = 0;
    screen->selectedEntry = nullptr;
    screen->firstRow = 1;
    screen->mode = 0;
    screen->selectedName = nullptr;
    // +2DC/+2E0 and queryContext at +2EC are not written by this constructor.
}
void OverallRankingsScreen::ResetServices() {
    nfs::net::ClearBlock_78b7d0(nfs::sweep13::GetSingleton_799f50());
    nfs::sweep04::ResetTableUsingSingleton_795060(nfs::sweep13::GetSingleton_799f50());
}
void OverallRankingsScreen::ConfigureLabels(OverallRankingsScreen* screen) {
    PublishInitialLabels(screen);
    ClearRows(screen, 1, 15);
    PublishSummary(screen);
}
void OverallRankingsScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    InitializeStorage(state);
    auto* const screen = state.screen;
    RegisterInitial(FEManager::Current());
    ResetServices();
    ConfigureLabels(screen);
    const int answer = RequestRankings(screen, CodeAddress<void*>(0x00523c40u), screen);
    if (answer < 0) {
        const char* const package = Package(screen);
        PublishBanner(package, 0x6cf6e689u, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
            0x417b2601u, 0x911ab364u);
    } else if (answer == 0) {
        OpenSession(screen);
    }
    state.credits = 0;
}
OverallRankingsScreen* NFS_THISCALL OverallRankingsScreen::Initialize(OverallRankingsScreen* screen, void* owner) {
    Lifetime state{screen, owner};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseLifetime, &state);
    return state.screen;
}
void OverallRankingsScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile OverallRankingsScreen*>(screen)->base.table = NFS_AT(rdata_0089ECAC, 0x10);
    void* const dialog = screen->dialog;
    state.credits = 2;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        screen->dialog = nullptr;
    }
    RegisterCallback();
    ResetServices();
    FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    state.credits = 0;
    screen->base.Destroy();
}
void NFS_THISCALL OverallRankingsScreen::Destroy(OverallRankingsScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseLifetime, &state);
}
void NFS_THISCALL OverallRankingsScreen::OpenSession(OverallRankingsScreen* screen) {
    void* const sessions = nfs::sweep13::GetSingleton_799f50();
    const unsigned column = SelectSessionSlot(screen);
    unsigned announce;
    if (column == 0) announce = 0xe9638d3eu;
    else if (column == 1) announce = 0x2521e5ebu;
    else if (column == 2) announce = 0xaaab31e9u;
    else announce = 0;
    if (column <= 2) {
        CodeAt<void(const char*, unsigned, unsigned)>(0x00527ee0u)(Package(screen), 0x1166c783u, announce);
    }
    RegisterCallback();
    using StartFn = int NFS_THISCALL(void*, int, void*, void*);
    const int result = CodeAt<StartFn>(0x007976f0u)(sessions, screen->sessionSlot,
        reinterpret_cast<void*>(&OverallRankingsScreen::CompleteSlotRequest), screen);
    screen->sessionResult = result;
    if (result < 0) {
        const char* const package = Package(screen);
        PublishBanner(package, 0x6cf6e689u, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
            0x417b2601u, 0x911ab364u);
    } else if (result == 0) {
        static_cast<void>(RefreshSlotRows(screen, 0));
        FEManager::Current()->allowControllerPromptsDuringSimulation = 1;
    } else {
        const char* const package = Package(screen);
        screen->dialog = reinterpret_cast<void*>(PublishBanner(package, 0x12df9f4fu,
            reinterpret_cast<const char*>(NFS_AT(animatingFlagName)), 0x1a294dadu, 0x00ca4ce1u));
    }
}
void OverallRankingsScreen::ReopenSession(OverallRankingsScreen* screen) {
    screen->dirty = 0;
    OpenSession(screen);
}
void OverallRankingsScreen::PublishBoardWidget(OverallRankingsScreen* screen) {
    void* const dialog = screen->dialog;
    if (dialog != nullptr) ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
    void* widget = nullptr;
    const char* const package = Package(screen);
    if (package != nullptr) {
        void* const owner = ScreenPackageStack::FindCurrentPackage(package);
        if (owner != nullptr) widget = static_cast<FEPackage*>(owner)->FindObjectByHash(0xf015108au);
    }
    const char* const freshPackage = Package(screen);
    void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
    const unsigned subject = widget != nullptr ? reinterpret_cast<unsigned>(widget) : 0xfffffffcu;
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(stack), 0x587c018bu, freshPackage,
        static_cast<int>(subject), 0xff);
}
void OverallRankingsScreen::RouteMessage(OverallRankingsScreen* screen,
    volatile unsigned* arguments, TailDispatch* tail) {
    tail->route = 0;
    const unsigned message = arguments[0];
    switch (message) {
        case 0x5073ef13u: {
            const unsigned previous = screen->column - 1u;
            screen->column = previous;
            if (static_cast<int>(previous) < 0) screen->column = 2;
            ReopenSession(screen);
            break;
        }
        case 0x406415e3u: {
            if (screen->selectedEntry == nullptr) break;
            CopySelectedName(&NFS_OBJ(data_008F3300, .text_prefix[0]), screen->selectedName);
            NFS_OBJ(bss_0091CA87) = 1;
            arguments[3] = 0;
            arguments[2] = 0;
            arguments[1] = 0;
            arguments[0] = NFS_AT(rdata_0089E008);
            tail->stack = Global<void*>(NFS_AT(publishedFrontendController));
            tail->route = 1;
            break;
        }
        case 0x6b7baa6fu:
            if (screen->queryContext != nullptr) {
                const char* const package = Package(screen);
                PublishBanner(package, 0x6cf6e689u, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
                    0x417b2601u, 0x911ab364u);
            } else {
                RequestRankings(screen, nullptr, nullptr);
                OpenSession(screen);
                PublishRows(screen);
            }
            break;
        case 0x00ca4ce1u:
        case 0x911ab364u:
            PublishBoardWidget(screen);
            break;
        case 0x72619778u:
            ScrollRows(screen, -1);
            break;
        case 0x7eabca56u:
            if (FindPickedRow(screen, arguments) != 0) {
                const unsigned first = screen->firstRow;
                const unsigned index = arguments[0];
                screen->selectedRow = first + index;
                PublishRows(screen);
            }
            break;
        case 0x9803f6e2u: {
            reinterpret_cast<::nfs::frontend::FEScrollBar*>(&screen->slider)->UpdatePointer();
            const int delta = screen->slider.dragDelta;
            if (delta != 0x2711) ScrollRows(screen, delta);
            break;
        }
        case 0x911c0a4bu:
            ScrollRows(screen, 1);
            break;
        case 0xc519bfc3u: {
            ClearRows(screen, 1, 15);
            const unsigned mode = screen->mode;
            using EventFn = void(const char*, unsigned, unsigned);
            if (mode == 0) {
                CodeAt<EventFn>(0x00525220u)(Package(screen), 0x1450ddu, 0xb90429eau);
                screen->mode = 1;
            } else if (mode == 1) {
                CodeAt<EventFn>(0x00525220u)(Package(screen), 0x1450ddu, 0xe9a7da00u);
                screen->mode = 0;
            }
            screen->firstRow = 1;
            ReopenSession(screen);
            break;
        }
        case 0xd9feec59u: {
            const unsigned next = screen->column + 1u;
            screen->column = next;
            if (static_cast<int>(next) >= 3) screen->column = 0;
            ReopenSession(screen);
            break;
        }
        case 0xe1fde1d1u:
            NFS_OBJ(bss_0091CA86) = 1;
            arguments[3] = 0;
            arguments[2] = 0;
            arguments[1] = 0;
            arguments[0] = NFS_AT(rdata_0089B044);
            tail->stack = Global<void*>(NFS_AT(publishedFrontendController));
            tail->route = 2;
            break;
        default:
            break;
    }
}

// Kernels are restricted to native packets that stay exposed across callbacks.
void OverallRankingsScreen::ConstructSlider(Lifetime*) {
    static_assert(offsetof(Lifetime, credits) == 8);
    asm volatile(OVERALL_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl (%%esi), %%edx\n\tmovl 16(%%edx), %%eax\n\t"
        OVERALL_PUSH("$0") OVERALL_PUSH("$0") OVERALL_PUSH("$1") OVERALL_PUSH("%[name]") OVERALL_PUSH("%%eax")
        "movl $2, 8(%%esi)\n\tmovl $0, 0x260(%%edx)\n\tmovb $0, 0x264(%%edx)\n\tmovl $0, 0x274(%%edx)\n\t"
        "leal 0x278(%%edx), %%ecx\n\tcall " NFS_ASM_CODE(5722320) "\n\t.cfi_adjust_cfa_offset -20\n\t"
        OVERALL_RESTORE_ESI "ret"
        : : [name] "i"(NFS_AT(rdata_0089E8AC)) : "memory");
}
void OverallRankingsScreen::RegisterInitial(void*) {
    asm volatile("movl 4(%%esp), %%eax\n\t" OVERALL_PUSH("$1") OVERALL_PUSH("$" NFS_ASM_CODE(5552784))
        "movb $0, 1(%%eax)\n\tcall %P[singleton]\n\tmovl %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(7942512) "\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [singleton] "i"(&::nfs::net::LobbyCore::Global) : "memory");
}
void OverallRankingsScreen::RegisterCallback() {
    asm volatile(OVERALL_PUSH("$1") OVERALL_PUSH("$" NFS_ASM_CODE(5552784))
        "call %P[singleton]\n\tmovl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7942512)
        "\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [singleton] "i"(&::nfs::net::LobbyCore::Global) : "memory");
}
void OverallRankingsScreen::PublishInitialLabels(OverallRankingsScreen*) {
    asm volatile(OVERALL_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        OVERALL_PUSH("$0xce678ad3") OVERALL_PUSH("$0xca5bcc10") OVERALL_PUSH("%%eax")
        "movl $0x034fa2c1, 0x268(%%esi)\n\tmovl $0xb94fd70e, 0x26c(%%esi)\n\tmovl $0x6f547e4c, 0x270(%%esi)\n\t"
        "call " NFS_ASM_CODE(5394976) "\n\tmovl 16(%%esi), %%eax\n\t"
        OVERALL_PUSH("$0xe9a7da00") OVERALL_PUSH("$0x001450dd") OVERALL_PUSH("%%eax")
        "call " NFS_ASM_CODE(5394976) "\n\t" OVERALL_ADD("24") OVERALL_RESTORE_ESI "ret"
        : : : "memory");
}
void OverallRankingsScreen::PublishSummary(OverallRankingsScreen*) {
    asm volatile(OVERALL_SAVE_ESI OVERALL_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        OVERALL_PUSH("$0xb90429ea") OVERALL_PUSH("$0x7326e44c") OVERALL_PUSH("%%eax")
        "call " NFS_ASM_CODE(5394976) "\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\tmovl 16(%%esi), %%edi\n\t"
        OVERALL_ADD("12") "addl $0x134, %%ecx\n\tcall %P[identity]\n\t"
        OVERALL_PUSH("%%eax") OVERALL_PUSH("$0x92d8775b") OVERALL_PUSH("%%edi")
        "call " NFS_ASM_CODE(5395152) "\n\t" OVERALL_ADD("12")
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" OVERALL_RESTORE_ESI "ret"
        : : [identity] "i"(&::nfs::frontend::SelectedIdentityStorage) : "memory");
}
int OverallRankingsScreen::RequestRankings(OverallRankingsScreen*, void*, void*) {
    asm volatile("movl 4(%%esp), %%eax\n\t" OVERALL_PUSH("12(%%esp)") OVERALL_PUSH("12(%%esp)")
        "addl $0x3c, %%eax\n\t" OVERALL_PUSH("%%eax")
        "call %P[singleton]\n\tmovl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7969808)
        "\n\t.cfi_adjust_cfa_offset -12\n\tret"
        : : [singleton] "i"(&nfs::sweep13::GetSingleton_796d30) : "memory");
}
unsigned OverallRankingsScreen::SelectSessionSlot(OverallRankingsScreen*) {
    asm volatile(OVERALL_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 0x30(%%esi), %%ecx\n\tmovl 0x2c(%%esi), %%edx\n\t"
        "movl 0x2f0(%%esi), %%eax\n\t" OVERALL_PUSH("%%eax") OVERALL_PUSH("%%ecx") OVERALL_PUSH("%%edx")
        "call %P[slot]\n\tmovl 16(%%esi), %%edx\n\tmovl %%eax, 0x34(%%esi)\n\tmovl 0x2c(%%esi), %%eax\n\t"
        "movl 0x268(%%esi,%%eax,4), %%ecx\n\t" OVERALL_PUSH("%%ecx") OVERALL_PUSH("$0x3d2937d5") OVERALL_PUSH("%%edx")
        "call " NFS_ASM_CODE(5394976) "\n\tmovl 0x2c(%%esi), %%eax\n\t" OVERALL_ADD("24") OVERALL_RESTORE_ESI "ret"
        : : [slot] "i"(&nfs::net::Slot_78b800) : "memory");
}
unsigned OverallRankingsScreen::PublishBanner(const char*, unsigned, const char*, unsigned, unsigned) {
    asm volatile(OVERALL_SAVE_ESI "leal 8(%%esp), %%esi\n\t" OVERALL_PUSH("4(%%esi)")
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" OVERALL_PUSH("%%eax") OVERALL_PUSH("16(%%esi)") OVERALL_PUSH("16(%%esi)")
        OVERALL_PUSH("12(%%esi)") OVERALL_PUSH("$1") OVERALL_PUSH("8(%%esi)") OVERALL_PUSH("(%%esi)")
        "call " NFS_ASM_CODE(5867888) "\n\t" OVERALL_ADD("32") OVERALL_RESTORE_ESI "ret"
        : : : "memory");
}
unsigned char OverallRankingsScreen::FindPickedRow(OverallRankingsScreen*, volatile unsigned*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\tmovl 4(%%edx), %%eax\n\tmovl 16(%%eax), %%eax\n\t"
        OVERALL_PUSH("%%edx") OVERALL_PUSH("%%eax") "call " NFS_ASM_CODE(5323312)
        "\n\t.cfi_adjust_cfa_offset -8\n\tret" : : : "memory");
}
void NFS_THISCALL OverallRankingsScreen::Notify(OverallRankingsScreen*, unsigned, void*, unsigned, unsigned) {
    static_assert(sizeof(TailDispatch) == 8);
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\tleal (%%esp), %%edx\n\t"
        OVERALL_PUSH("%%edx") OVERALL_PUSH("%%eax") OVERALL_PUSH("%%ecx")
        "call %P[route]\n\tmovl 12(%%esp), %%ecx\n\tmovl 16(%%esp), %%eax\n\t"
        OVERALL_ADD("20") "cmpl $1, %%eax\n\tje 1f\n\tcmpl $2, %%eax\n\tje 2f\n\tret $16\n\t"
        "1: jmp " "nfs_screen_stack_push" "\n\t2: jmp " "nfs_screen_stack_switch"
        : : [route] "i"(&RouteMessage) : "memory");
}
OverallRankingsScreen* OverallRankingsScreen::DeleteArguments(OverallRankingsScreen* screen,
    const volatile unsigned char* flags) {
    OverallRankingsScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
OverallRankingsScreen* NFS_THISCALL OverallRankingsScreen::Delete(OverallRankingsScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" OVERALL_PUSH("%%eax") OVERALL_PUSH("%%ecx")
        "call %P[entry]\n\t" OVERALL_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}
void OverallRankingsScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x2f8);
    state.armed = true;
    void* const raw = state.allocation;
    if (raw != nullptr) state.result = Initialize(static_cast<OverallRankingsScreen*>(raw),
        reinterpret_cast<void*>(*state.ownerCell));
    state.armed = false;
}
void OverallRankingsScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.allocation);
}
OverallRankingsScreen* OverallRankingsScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OverallRankingsScreen* OverallRankingsScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" OVERALL_PUSH("%%eax") "call %P[entry]\n\t"
        OVERALL_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}

void* NFS_THISCALL ConstructRankingsScreen_55eb40(void* self, void* owner) {
    return OverallRankingsScreen::Initialize(static_cast<OverallRankingsScreen*>(self), owner);
}
void NFS_THISCALL Destroy_557030(void* self) { OverallRankingsScreen::Destroy(static_cast<OverallRankingsScreen*>(self)); }
__attribute__((naked, noipa)) void NFS_THISCALL HandleRankingsMessage_55ed30(void*, unsigned, void*, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&OverallRankingsScreen::Notify) : "memory");
}
}  // namespace nfs::frontend
namespace nfs::sweep48 {
void NFS_THISCALL OpenSession_5570e0(void* self) {
    nfs::frontend::OverallRankingsScreen::OpenSession(static_cast<nfs::frontend::OverallRankingsScreen*>(self));
}
}  // namespace nfs::sweep48
NFS_BIND_CODE(0x0055eb40, nfs::frontend::ConstructRankingsScreen_55eb40);
NFS_DIAGNOSTIC_CODE(0x0055eb40, nfs::frontend::ConstructRankingsScreen_55eb40);
NFS_BIND_CODE(0x00557030, nfs::frontend::Destroy_557030);
NFS_DIAGNOSTIC_CODE(0x00557030, nfs::frontend::Destroy_557030);
NFS_BIND_CODE(0x005570e0, nfs::sweep48::OpenSession_5570e0);
NFS_DIAGNOSTIC_CODE(0x005570e0, nfs::sweep48::OpenSession_5570e0);
NFS_BIND_CODE(0x0055ed30, nfs::frontend::HandleRankingsMessage_55ed30);
NFS_DIAGNOSTIC_CODE(0x0055ed30, nfs::frontend::HandleRankingsMessage_55ed30);
NFS_BIND_CODE(0x0055ed10, nfs::frontend::OverallRankingsScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0055ed10, nfs::frontend::OverallRankingsScreen::Delete);
NFS_BIND_CODE(0x00561d40, nfs::frontend::OverallRankingsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00561d40, nfs::frontend::OverallRankingsScreen::Create);

#undef OVERALL_PUSH
#undef OVERALL_ADD
#undef OVERALL_SAVE_ESI
#undef OVERALL_RESTORE_ESI
