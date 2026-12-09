#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/widgets/fe_toggle_widget.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_new_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void*, unsigned);
void NFS_THISCALL ChangeToNextScreen_533560(void*);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void*);
void NFS_THISCALL StoreName_56e380(void*, const char*);
void NFS_THISCALL VisitEntries_588d20(void*);

}
namespace nfs::sweep07 {
void* NFS_THISCALL InitFourNames(void*, const char*, const char*, const char*, unsigned, unsigned, unsigned,
    unsigned char, unsigned char, unsigned char, const char*);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
unsigned char* Bytes(void* object, unsigned offset) { return static_cast<unsigned char*>(object) + offset; }
const char* Package(OnlineNewScreen* screen) {
    return static_cast<volatile OnlineNewScreen*>(screen)->base.packageName;
}
#define ACCOUNT_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define ACCOUNT_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define ACCOUNT_SAVE_ESI ACCOUNT_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define ACCOUNT_RESTORE_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct OnlineNewScreen::Construction {
    OnlineNewScreen* volatile screen;
    void* volatile allocation = nullptr;
    volatile int rowCredit = -1;
    volatile bool baseCredit = false;
    void* volatile setup;
};
struct OnlineNewScreen::Lifetime { OnlineNewScreen* volatile screen; volatile bool baseCredit = true; };
struct OnlineNewScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile allocation = nullptr;
    OnlineNewScreen* volatile result = nullptr;
    volatile bool credit = false;
};
struct OnlineNewScreen::TailDispatch { void* engine; unsigned route; };

void OnlineNewScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    // Native row states 1 and 2 unwind to base state 0, even if release throws.
    if (state.rowCredit >= 0) {
        const unsigned label = state.rowCredit == 0 ? NFS_AT(rdata_0089E7EC) : NFS_AT(rdata_0089E7DC);
        state.rowCredit = -1;
        struct RowRelease { Construction* state; unsigned label; } release{&state, label};
        platform::RunWithRuntimeCleanup([](void* p) {
            auto& row = *static_cast<RowRelease*>(p);
            ::nfs::memory::runtime::Release(row.state->allocation);
        }, [](void* p) {
            auto& state = *static_cast<RowRelease*>(p)->state;
            if (state.baseCredit) { state.baseCredit = false; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
        }, &release);
    }
    if (state.baseCredit) { state.baseCredit = false; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
}
void OnlineNewScreen::BuildToggle(Construction& state, unsigned kind) {
    void* const raw = state.allocation;
    state.rowCredit = static_cast<int>(kind);
    if (raw != nullptr) {
        static_cast<FEToggleWidget*>(raw)->Initialize(1);
        Field<unsigned>(raw, 0) = kind == 0 ? NFS_AT(rdata_0089C520) : NFS_AT(rdata_0089C520, 0x3c);
        Field<unsigned>(raw, 0x1c) = 0xc3110000u;
        Field<unsigned>(raw, 0x20) = 0xc2820000u;
    }
    void* const attached = AttachToggle(&state, raw);
    if (kind == 0) state.screen->firstToggle = attached;
    else state.screen->secondToggle = attached;
}
void OnlineNewScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    Construct_593920(state.screen, state.setup);
    state.baseCredit = true;
    BeginRows(&state);
    BuildToggle(state, 0);
    state.allocation = ::nfs::memory::runtime::Allocate(0x5c);
    BuildToggle(state, 1);
    state.screen->creating = 0;
    state.screen->waitDialog = nullptr;
    SelectIndexAndUpdateArrows_5a5ea0(state.screen, 1);
    state.baseCredit = false;
}
OnlineNewScreen* NFS_THISCALL OnlineNewScreen::Initialize(OnlineNewScreen* screen, void* setup) {
    Construction state{screen, nullptr, -1, false, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return state.screen;
}
void OnlineNewScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredit) { state.baseCredit = false; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
}
void OnlineNewScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile OnlineNewScreen*>(screen)->base.table = NFS_AT(rdata_0089DBE8);
    void* const dialog = screen->waitDialog;
    if (dialog != nullptr) {
        ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        screen->waitDialog = nullptr;
    }
    state.baseCredit = false;
    reinterpret_cast<UIWidgetMenu*>(screen)->Destroy();
}
void NFS_THISCALL OnlineNewScreen::Destroy(OnlineNewScreen* screen) {
    Lifetime state{screen};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}
void NFS_THISCALL OnlineNewScreen::SetTexts(OnlineNewScreen*) {
    asm volatile(ACCOUNT_SAVE_ESI "movl %%ecx, %%esi\n\tmovl 16(%%esi), %%eax\n\t"
        ACCOUNT_PUSH("$0xe33dc0e1") ACCOUNT_PUSH("$0x42adb44c") ACCOUNT_PUSH("%%eax")
        "call %P[hash]\n\tmovl 16(%%esi), %%eax\n\t"
        ACCOUNT_PUSH("$0x8e7f3eee") ACCOUNT_PUSH("$0x03312a84") ACCOUNT_PUSH("%%eax")
        "call %P[hash]\n\t" ACCOUNT_ADD("24") ACCOUNT_RESTORE_ESI "ret"
        : : [hash] "i"(&::nfs::frontend::language::SetObjectTextKey) : "memory");
}
void NFS_THISCALL OnlineNewScreen::RequestCreate(OnlineNewScreen* screen) {
    unsigned char* const record = Bytes(Global<void*>(NFS_AT(bss_0091CA68)), 0x3c);
    alignas(4) unsigned char request[0xa0];
    nfs::sweep07::InitFourNames(request, reinterpret_cast<const char*>(record),
        reinterpret_cast<const char*>(record + 0x40), reinterpret_cast<const char*>(record + 0x80),
        Field<unsigned>(record, 0x104), Field<unsigned>(record, 0x108), Field<unsigned>(record, 0x10c),
        Field<unsigned char>(record, 0x110) == 0, Field<unsigned char>(record, 0x112),
        Field<unsigned char>(record, 0x111), reinterpret_cast<const char*>(record + 0xc0));
    const int answer = SubmitRequest(screen, request);
    PublishRequestResult(screen, answer);
}
void OnlineNewScreen::Settle() {
    void* const manager = Global<void*>(NFS_AT(bss_0091CA68));
    Global<unsigned char>(NFS_AT(bss_0091CA6D)) = 1;
    ChangeToPrevScreen_5335d0(manager);
}
void OnlineNewScreen::StoreCredentials() {
    unsigned char* const record = Bytes(Global<void*>(NFS_AT(bss_0091CA68)), 0x3c);
    StoreName_56e380(Bytes(Global<void*>(NFS_AT(bss_0091CF90)), 0x134), reinterpret_cast<const char*>(record));
    CodeAt<void NFS_THISCALL(void*, const char*)>(0x0056e400u)(
        Bytes(Global<void*>(NFS_AT(bss_0091CF90)), 0x134), reinterpret_cast<const char*>(record + 0x40));
}
void OnlineNewScreen::RouteMessage(OnlineNewScreen* screen, volatile unsigned* arguments, TailDispatch* tail) {
    // Native captures all four incoming words before the base callback.
    struct Notification { volatile unsigned message, second, third, fourth; } held{
        arguments[0], arguments[1], arguments[2], arguments[3]};
    tail->route = 0;
    CodeAt<void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned)>(0x005a96c0u)(
        screen, held.message, held.second, held.third, held.fourth);
    switch (held.message) {
        case 0x11f8be10u:
            Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CA68)), 0x12) = 1;
            arguments[3] = 0; arguments[2] = 0; arguments[1] = 0;
            arguments[0] = Global<unsigned>(NFS_AT(data_008F3278));
            tail->engine = Global<void*>(NFS_AT(publishedFrontendController)); tail->route = 1;
            return;
        case 0x24c7be5cu:
            arguments[3] = 0; arguments[2] = 0; arguments[1] = 0;
            arguments[0] = Global<unsigned>(NFS_AT(data_008F3254));
            tail->engine = Global<void*>(NFS_AT(publishedFrontendController)); tail->route = 1;
            return;
        case 0x0c407210u:
            if (Field<unsigned>(reinterpret_cast<void*>(held.second), 0x10) == 0xd79b07a0u)
                CodeAt<void(const char*, const char*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned)>(0x00598c00u)(
                    Package(screen), reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u,
                    0x1a294dadu, 0xa365b3d5u, 0xb4623f67u, 0xb4623f67u, 1, 0x7e630facu);
            return;
        case 0x3098bf25u: screen->creating = 0; Settle(); return;
        case 0x904aca43u: case 0x911ab364u: Settle(); return;
        case 0xb34a760fu: {
            StoreCredentials();
            void* const manager = Global<void*>(NFS_AT(bss_0091CA68));
            const unsigned kind = Field<unsigned>(manager, 0x13c);
            if (kind == 9 || kind == 0xe4) { ChangeToNextScreen_533560(manager); return; }
            Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CF90)), 0x177) = 1;
            arguments[3] = 0; arguments[2] = 0; arguments[1] = 0;
            arguments[0] = NFS_AT(rdata_0089E808);
            tail->engine = Global<void*>(NFS_AT(publishedFrontendController)); tail->route = 2;
            return;
        }
        case 0xa365b3d5u: RequestCreate(screen); return;
        case 0xb4623f67u: {
            void* widget = const_cast<char*>(Package(screen));
            if (widget != nullptr) {
                widget = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(widget));
                if (widget != nullptr) widget = static_cast<FEPackage*>(widget)->FindObjectByHash(0xd79b07a0u);
            }
            const char* const package = Package(screen);
            void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(engine), 0xabc08912u, package,
                static_cast<int>(widget != nullptr ? reinterpret_cast<unsigned>(widget) : 0xfffffffcu), 0xff);
            return;
        }
        case 0xc9d30688u: VisitEntries_588d20(screen); return;
        case 0xc98356bau:
            if (Global<unsigned char>(NFS_AT(bss_0091CA6C)) == 1) {
                RequestCreate(screen); Global<unsigned char>(NFS_AT(bss_0091CA6C)) = 0; return;
            }
            if (screen->advancePending != 1) return;
            if (Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CA68)), 0x12) != 0) {
                CodeAt<void(const char*, const char*, unsigned, unsigned, unsigned, unsigned)>(0x00598a60u)(Package(screen),
                    reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1, 0x417b2601u, 0x11f8be10u, 0x34d83742u);
            } else {
                const char* const package = Package(screen);
                void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
                ScreenEventQueue::QueueForName(
                    reinterpret_cast<const ScreenPackageStack*>(engine), 0x11f8be10u, package, -1, 0xff);
            }
            screen->advancePending = 0;
            return;
        default: return;
    }
}

// Only native pending packets and the original incoming tail cells need kernels.
void OnlineNewScreen::BeginRows(Construction*) {
    static_assert(offsetof(Construction, allocation) == 4);
    asm volatile(ACCOUNT_SAVE_ESI ACCOUNT_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl (%%esi), %%edi\n\tmovl 16(%%edi), %%eax\n\t"
        ACCOUNT_PUSH("$0xe33dc0e1") ACCOUNT_PUSH("$0x42adb44c") ACCOUNT_PUSH("%%eax")
        "movl %[table], (%%edi)\n\tmovb $0, 0x124(%%edi)\n\tcall %P[hash]\n\t"
        "movl 16(%%edi), %%eax\n\t" ACCOUNT_PUSH("$0x8e7f3eee") ACCOUNT_PUSH("$0x03312a84") ACCOUNT_PUSH("%%eax")
        "call %P[hash]\n\t" ACCOUNT_PUSH("$0x5c") "movb $0, " NFS_ASM_AT(bss_0091CA6D, +0x0, 0x0091ca6d) "\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\t" ACCOUNT_ADD("28") "movl %%eax, 4(%%esi)\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" ACCOUNT_RESTORE_ESI "ret"
        : : [table] "i"(NFS_AT(rdata_0089DBE8)), [hash] "i"(&::nfs::frontend::language::SetObjectTextKey) : "memory");
}
void* OnlineNewScreen::AttachToggle(Construction*, void*) {
    static_assert(offsetof(Construction, rowCredit) == 8);
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%ecx\n\t"
        ACCOUNT_PUSH("$1") ACCOUNT_PUSH("12(%%esp)") "movl $-1, 8(%%edx)\n\tcall " NFS_ASM_CODE(5801328)
        "\n\t.cfi_adjust_cfa_offset -8\n\tret" : : : "memory");
}
int OnlineNewScreen::SubmitRequest(OnlineNewScreen*, void*) {
    asm volatile(ACCOUNT_PUSH("4(%%esp)") ACCOUNT_PUSH("$" NFS_ASM_CODE(5375968)) ACCOUNT_PUSH("16(%%esp)")
        "call " NFS_ASM_CODE(7944608) "\n\tmovl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7956096)
        "\n\t.cfi_adjust_cfa_offset -12\n\tret" : : : "memory");
}
void OnlineNewScreen::PublishRequestResult(OnlineNewScreen*, int) {
    asm volatile(ACCOUNT_SAVE_ESI ACCOUNT_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esi), %%edi\n\tcmpl $0, 16(%%esp)\n\tjge 1f\n\t.cfi_remember_state\n\t"
        ACCOUNT_PUSH("$0x906b132a") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" ACCOUNT_PUSH("%%eax")
        ACCOUNT_PUSH("$-1") ACCOUNT_PUSH("$-1") ACCOUNT_PUSH("$0x417b2601") ACCOUNT_PUSH("$1")
        ACCOUNT_PUSH("$%c[style]") ACCOUNT_PUSH("%%edi") "call " NFS_ASM_CODE(5867888) "\n\t" ACCOUNT_ADD("32")
        "jmp 2f\n\t.cfi_restore_state\n\t1: " ACCOUNT_PUSH("$0x44345f7f") "movb $1, 0x130(%%esi)\n\t"
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" ACCOUNT_PUSH("%%eax") ACCOUNT_PUSH("$1") ACCOUNT_PUSH("$%c[style]")
        ACCOUNT_PUSH("%%edi") "call " NFS_ASM_CODE(5866896) "\n\t" ACCOUNT_ADD("20") "movl %%eax, 0x134(%%esi)\n\t"
        "movl " NFS_ASM_AT(bss_0091CA68, +0x0, 0x0091ca68) ", %%eax\n\tmovb $1, 17(%%eax)\n\t2: popl %%edi\n\t"
        ".cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" ACCOUNT_RESTORE_ESI "ret"
        : : [style] "i"(NFS_AT(sharedZeroSentinel)) : "memory");
}
void NFS_THISCALL OnlineNewScreen::Notify(OnlineNewScreen*, unsigned, unsigned, unsigned, unsigned) {
    static_assert(sizeof(TailDispatch) == 8);
    asm volatile("subl $8, %%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "leal 12(%%esp), %%eax\n\tleal (%%esp), %%edx\n\t"
        ACCOUNT_PUSH("%%edx") ACCOUNT_PUSH("%%eax") ACCOUNT_PUSH("%%ecx") "call %P[route]\n\t"
        "movl 12(%%esp), %%ecx\n\tmovl 16(%%esp), %%eax\n\t" ACCOUNT_ADD("20")
        "cmpl $1, %%eax\n\tje 1f\n\tcmpl $2, %%eax\n\tje 2f\n\tret $16\n\t"
        "1: jmp " "nfs_screen_stack_switch" "\n\t2: jmp " "nfs_screen_stack_push"
        : : [route] "i"(&RouteMessage) : "memory");
}
OnlineNewScreen* OnlineNewScreen::DeleteArguments(OnlineNewScreen* screen, const volatile unsigned char* flags) {
    OnlineNewScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
OnlineNewScreen* NFS_THISCALL OnlineNewScreen::Delete(OnlineNewScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ACCOUNT_PUSH("%%eax") ACCOUNT_PUSH("%%ecx")
        "call %P[entry]\n\t" ACCOUNT_ADD("8") "ret $4" : : [entry] "i"(&DeleteArguments) : "memory");
}
void OnlineNewScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x138);
    state.credit = true;
    void* const raw = state.allocation;
    if (raw != nullptr) state.result = Initialize(static_cast<OnlineNewScreen*>(raw), reinterpret_cast<void*>(*state.setupCell));
    state.credit = false;
}
void OnlineNewScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.credit) return;
    state.credit = false;
    ::nfs::memory::runtime::Release(state.allocation);
}
OnlineNewScreen* OnlineNewScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineNewScreen* OnlineNewScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" ACCOUNT_PUSH("%%eax") "call %P[entry]\n\t"
        ACCOUNT_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}
void* NFS_THISCALL Construct_54a1c0(void* self, void* setup) { return OnlineNewScreen::Initialize(static_cast<OnlineNewScreen*>(self), setup); }
void NFS_THISCALL SetTexts_5345a0(void* self) { OnlineNewScreen::SetTexts(static_cast<OnlineNewScreen*>(self)); }
void NFS_THISCALL RequestCreate_534ab0(void* self) { OnlineNewScreen::RequestCreate(static_cast<OnlineNewScreen*>(self)); }
__attribute__((naked, noipa)) void NFS_THISCALL HandleMessage_54a420(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&OnlineNewScreen::Notify) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0054a1c0, nfs::frontend::Construct_54a1c0);
NFS_DIAGNOSTIC_CODE(0x0054a1c0, nfs::frontend::Construct_54a1c0);
NFS_BIND_CODE(0x005345a0, nfs::frontend::SetTexts_5345a0);
NFS_DIAGNOSTIC_CODE(0x005345a0, nfs::frontend::SetTexts_5345a0);
NFS_BIND_CODE(0x00534ab0, nfs::frontend::RequestCreate_534ab0);
NFS_DIAGNOSTIC_CODE(0x00534ab0, nfs::frontend::RequestCreate_534ab0);
NFS_BIND_CODE(0x0054a420, nfs::frontend::HandleMessage_54a420);
NFS_DIAGNOSTIC_CODE(0x0054a420, nfs::frontend::HandleMessage_54a420);
NFS_BIND_CODE(0x00534a40, nfs::frontend::OnlineNewScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00534a40, nfs::frontend::OnlineNewScreen::Destroy);
NFS_BIND_CODE(0x0054a2f0, nfs::frontend::OnlineNewScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054a2f0, nfs::frontend::OnlineNewScreen::Delete);
NFS_BIND_CODE(0x0054a850, nfs::frontend::OnlineNewScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054a850, nfs::frontend::OnlineNewScreen::Create);
