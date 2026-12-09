#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/packages/package_manager.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_email_screen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void*, unsigned);
void NFS_THISCALL UIWidgetMenu_NotificationMessage(void*, unsigned, void*, unsigned, unsigned);
void NFS_THISCALL VisitEntries_588d20(void*);

bool CheckAtAndDot_512ae0(const char*);
}
namespace nfs::str { char* CopyN(char*, const char*, unsigned); }
namespace nfs::frontend {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
#define EMAIL_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define EMAIL_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define EMAIL_SAVE_ESI EMAIL_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define EMAIL_POP_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
#define EMAIL_SAVE_EDI EMAIL_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
#define EMAIL_POP_EDI "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
}
struct OnlineEmailScreen::Construction {
    OnlineEmailScreen* volatile screen;
    volatile unsigned* argumentCell;
    void* setup;
    void* volatile allocation = nullptr;
    volatile unsigned baseCredit = 0;
    volatile unsigned fieldCredit = 0;
};
struct OnlineEmailScreen::Lifetime { OnlineEmailScreen* volatile screen; volatile bool baseCredit = true; };
struct OnlineEmailScreen::Creation {
    const volatile unsigned* argumentCell;
    void* volatile allocation = nullptr;
    OnlineEmailScreen* volatile result = nullptr;
    volatile bool credit = false;
};

void OnlineEmailScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    // State 1 reads the constructor's overwritten incoming word; its predecessor is state 0.
    if (state.fieldCredit) {
        state.fieldCredit = 0;
        platform::RunWithRuntimeCleanup([](void* p) {
            auto& state = *static_cast<Construction*>(p);
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(*state.argumentCell));
        }, [](void* p) {
            auto& state = *static_cast<Construction*>(p);
            if (state.baseCredit) { state.baseCredit = 0; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
        }, &state);
    }
    if (state.baseCredit) { state.baseCredit = 0; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
}
void OnlineEmailScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    Construct_593920(screen, state.setup);
    static_cast<volatile OnlineEmailScreen*>(screen)->base.table = NFS_AT(rdata_0089DB64);
    screen->waitDialog = nullptr;
    screen->fieldHandle = nullptr;
    screen->accepted = 0;
    screen->notice = 0;
    FillWords(screen->email, 0, 12);
    AllocateField(&state);
    void* const raw = state.allocation;
    if (raw != nullptr) {
        CodeAt<void* NFS_THISCALL(void*, unsigned, void*, unsigned, unsigned)>(0x00589600u)(
            raw, 0x32, screen->email, 4, 1);
        Field<unsigned>(raw, 0) = NFS_AT(rdata_0089C480);
        Field<void*>(raw, 0x18c) = screen->email;
    }
    void* const handle = AttachField(&state, raw);
    screen->fieldHandle = handle;
    screen->fieldItem = CodeAt<void* NFS_THISCALL(void*, void*)>(0x00588280u)(screen, handle);
    const char* const text = ::nfs::frontend::language::LookupText(0xbedf2b09u);
    CodeAt<void NFS_THISCALL(void*, const char*)>(0x00574e30u)(screen->fieldItem, text);
    SelectIndexAndUpdateArrows_5a5ea0(screen, 1);
    state.baseCredit = 0;
}
OnlineEmailScreen* OnlineEmailScreen::ConstructArguments(OnlineEmailScreen* screen, volatile unsigned* cell) {
    Construction state{screen, cell, reinterpret_cast<void*>(*cell)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return state.screen;
}
OnlineEmailScreen* NFS_THISCALL OnlineEmailScreen::Initialize(OnlineEmailScreen*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EMAIL_PUSH("%%eax") EMAIL_PUSH("%%ecx")
        "call %P[body]\n\t" EMAIL_ADD("8") "ret $4"
        : : [body] "i"(&ConstructArguments) : "memory");
}
void OnlineEmailScreen::AllocateField(Construction*) {
    static_assert(offsetof(Construction, allocation) == 12 && offsetof(Construction, baseCredit) == 16 &&
                  offsetof(Construction, fieldCredit) == 20);
    asm volatile(EMAIL_SAVE_ESI EMAIL_SAVE_EDI
        "movl 12(%%esp), %%esi\n\tmovl (%%esi), %%edi\n\t" EMAIL_PUSH("$0x190")
        "movl $1, 16(%%esi)\n\tmovw $0, 352(%%edi)\n\tcall " NFS_ASM_CODE(6630096) "\n\t"
        EMAIL_ADD("4") "movl %%eax, 12(%%esi)\n\tmovl 4(%%esi), %%edx\n\tmovl %%eax, (%%edx)\n\t"
        "movl $1, 20(%%esi)\n\t" EMAIL_POP_EDI EMAIL_POP_ESI "ret" : : : "memory");
}
void* OnlineEmailScreen::AttachField(Construction*, void*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%ecx\n\t"
        EMAIL_PUSH("8(%%esp)") "movl $0, 20(%%edx)\n\tcall " NFS_ASM_CODE(5802480) "\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
void OnlineEmailScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.baseCredit) { state.baseCredit = false; reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy(); }
}
void OnlineEmailScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile OnlineEmailScreen*>(screen)->base.table = NFS_AT(rdata_0089DB64);
    void* const dialog = screen->waitDialog;
    if (dialog != nullptr) { ::nfs::frontend::OwnedDialogSession::Dismiss(dialog); screen->waitDialog = nullptr; }
    state.baseCredit = false;
    reinterpret_cast<UIWidgetMenu*>(screen)->Destroy();
}
void NFS_THISCALL OnlineEmailScreen::Destroy(OnlineEmailScreen* screen) {
    Lifetime state{screen};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}
unsigned OnlineEmailScreen::CaptureEmail(OnlineEmailScreen*) {
    // CopyN's three words remain pending while validation consumes its own fourth word.
    asm volatile(EMAIL_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl 52(%%esi), %%eax\n\t"
        "addl $76, %%eax\n\taddl $304, %%esi\n\t" EMAIL_PUSH("$0x32") EMAIL_PUSH("%%eax") EMAIL_PUSH("%%esi")
        "call %P[copy]\n\t" EMAIL_PUSH("%%esi") "call %P[check]\n\t" EMAIL_ADD("16")
        "testb %%al, %%al\n\tsetne %%al\n\tmovzbl %%al, %%eax\n\tincl %%eax\n\t" EMAIL_POP_ESI "ret"
        : : [copy] "i"(&nfs::str::CopyN), [check] "i"(&CheckAtAndDot_512ae0) : "memory");
}
void OnlineEmailScreen::SubmitEmail(const char*) {
    asm volatile(EMAIL_PUSH("$0") EMAIL_PUSH("$0") EMAIL_PUSH("12(%%esp)")
        "call " NFS_ASM_CODE(7944608) "\n\tmovl %%eax, %%ecx\n\tcall " NFS_ASM_CODE(7956928) "\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret" : : : "memory");
}
void OnlineEmailScreen::ShowNotice(OnlineEmailScreen*, unsigned, unsigned) {
    asm volatile(EMAIL_SAVE_ESI EMAIL_SAVE_EDI "movl 12(%%esp), %%eax\n\tmovl 16(%%eax), %%esi\n\t"
        "movl 20(%%esp), %%edi\n\t" EMAIL_PUSH("16(%%esp)")
        "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t" EMAIL_PUSH("%%eax") EMAIL_PUSH("%%edi") EMAIL_PUSH("%%edi")
        EMAIL_PUSH("$0x417b2601") EMAIL_PUSH("$1") EMAIL_PUSH("$" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978)) EMAIL_PUSH("%%esi")
        "call " NFS_ASM_CODE(5867888) "\n\t" EMAIL_ADD("32") EMAIL_POP_EDI EMAIL_POP_ESI "ret" : : : "memory");
}
void* OnlineEmailScreen::ReturnScreen() {
    asm volatile(EMAIL_PUSH("$" NFS_ASM_AT(rdata_0089AE64, +0x0, 0x0089ae64)) "call %P[table]\n\tmovl %%eax, %%ecx\n\t"
        "call " NFS_ASM_CODE(5840272) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [table] "i"(&FEPackageManager::Current) : "memory");
}
void OnlineEmailScreen::Finish() {
    ::nfs::frontend::ScreenPackageStack::Pop(NFS_OBJ(publishedFrontendController), 1);
    void* const owner = ReturnScreen();
    if (owner == nullptr) return;
    void* const collection = Field<void*>(owner, 0x8c);
    if (collection == nullptr || Field<unsigned>(collection, 0x10) != 0xb2980babu) return;
    void* const entry = static_cast<::nfs::frontend::FEObject*>(collection)->FindScript(reinterpret_cast<const void*>(0x249db7b7u));
    if (entry == nullptr) return;
    static_cast<::nfs::frontend::FEObject*>(collection)->MakeScriptCurrent(entry, 0);
    Field<unsigned>(entry, 0x10) = 0;
}
void OnlineEmailScreen::RouteMessage(OnlineEmailScreen* screen, const volatile unsigned* arguments) {
    struct Notification { volatile unsigned message, payload, third, fourth; } held{
        arguments[0], arguments[1], arguments[2], arguments[3]};
    UIWidgetMenu_NotificationMessage(screen, held.message, reinterpret_cast<void*>(held.payload), held.third, held.fourth);
    switch (held.message) {
    case 0xda5b8712u: screen->notice = CaptureEmail(screen); return;
    case 0xc9d30688u: VisitEntries_588d20(screen); return;
    case 0x34dc1becu: screen->accepted = 1; return;
    case 0x0c407210u:
    case 0x406415e3u:
        if (Field<unsigned>(reinterpret_cast<void*>(held.payload), 0x10) == 0xd79b07a0u) screen->accepted = 1;
        return;
    case 0x2c0e485au:
        CodeAt<void(void*)>(0x00533460u)(const_cast<char*>(static_cast<volatile OnlineEmailScreen*>(screen)->base.packageName));
        return;
    case 0xc98356bau:
        if (screen->accepted == 0) {
            const unsigned notice = screen->notice;
            if (notice == 1) { ShowNotice(screen, 0x7e77208cu, 0xffffffffu); screen->notice = 0; }
            else if (notice == 2) {
                SubmitEmail(screen->email);
                ShowNotice(screen, 0xd4966f2cu, 0x34dc1becu);
                VisitEntries_588d20(screen);
                screen->notice = 0;
            }
            return;
        }
        [[fallthrough]];
    case 0x911ab364u: Finish(); return;
    default: return;
    }
}
void NFS_THISCALL OnlineEmailScreen::Notify(OnlineEmailScreen*, unsigned, void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EMAIL_PUSH("%%eax") EMAIL_PUSH("%%ecx")
        "call %P[body]\n\t" EMAIL_ADD("8") "ret $16" : : [body] "i"(&RouteMessage) : "memory");
}
OnlineEmailScreen* OnlineEmailScreen::DeleteArguments(OnlineEmailScreen* screen, const volatile unsigned char* flags) {
    OnlineEmailScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) CodeAt<void*(void*)>(0x00652b00u)(held);
    return held;
}
OnlineEmailScreen* NFS_THISCALL OnlineEmailScreen::Delete(OnlineEmailScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EMAIL_PUSH("%%eax") EMAIL_PUSH("%%ecx")
        "call %P[body]\n\t" EMAIL_ADD("8") "ret $4" : : [body] "i"(&DeleteArguments) : "memory");
}
void OnlineEmailScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x168);
    state.credit = true;
    if (state.allocation != nullptr) state.result = Initialize(static_cast<OnlineEmailScreen*>(state.allocation),
        reinterpret_cast<void*>(*state.argumentCell));
    state.credit = false;
}
void OnlineEmailScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.credit) {
        state.credit = false;
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
OnlineEmailScreen* OnlineEmailScreen::CreateArguments(const volatile unsigned* cell) {
    Creation state{cell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineEmailScreen* OnlineEmailScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EMAIL_PUSH("%%eax") "call %P[body]\n\t" EMAIL_ADD("4") "ret"
        : : [body] "i"(&CreateArguments) : "memory");
}
#undef EMAIL_PUSH
#undef EMAIL_ADD
#undef EMAIL_SAVE_ESI
#undef EMAIL_POP_ESI
#undef EMAIL_SAVE_EDI
#undef EMAIL_POP_EDI
}  // namespace nfs::frontend

namespace nfs::frontend {
void* __attribute__((naked, noipa)) NFS_THISCALL Construct_533790(void*, void*) {
    asm volatile("jmp %P[body]" : : [body] "i"(&OnlineEmailScreen::Initialize));
}
void __attribute__((naked, noipa)) NFS_THISCALL HandleUseExisting_533900(void*, unsigned, void*, unsigned, unsigned) {
    asm volatile("jmp %P[body]" : : [body] "i"(&OnlineEmailScreen::Notify));
}
}
NFS_BIND_CODE(0x00533790, nfs::frontend::Construct_533790);
NFS_DIAGNOSTIC_CODE(0x00533790, nfs::frontend::Construct_533790);
NFS_BIND_CODE(0x00533900, nfs::frontend::HandleUseExisting_533900);
NFS_DIAGNOSTIC_CODE(0x00533900, nfs::frontend::HandleUseExisting_533900);
NFS_BIND_CODE(0x00533890, nfs::frontend::OnlineEmailScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00533890, nfs::frontend::OnlineEmailScreen::Destroy);
NFS_BIND_CODE(0x00549a40, nfs::frontend::OnlineEmailScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x00549a40, nfs::frontend::OnlineEmailScreen::Delete);
NFS_BIND_CODE(0x005499e0, nfs::frontend::OnlineEmailScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005499e0, nfs::frontend::OnlineEmailScreen::Create);
