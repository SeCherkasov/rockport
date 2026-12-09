#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/widgets/widget_construction_prefix.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/online_existing_screen.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
unsigned NFS_THISCALL AttachSample(void*, void*);
void* NFS_THISCALL ItemAt_588280(void*, unsigned);
void NFS_THISCALL SelectIndexAndUpdateArrows_5a5ea0(void*, unsigned);
void NFS_THISCALL StoreName_56e380(void*, const char*);
void NFS_THISCALL ChangeToNextScreen_533560(void*);
void NFS_THISCALL ChangeToPrevScreen_5335d0(void*);
void NFS_THISCALL VisitEntries_588d20(void*);
void* NFS_THISCALL MemberFor_56e320(void*);
void* NFS_THISCALL MemberFor_56e360(void*);
void* ShowOneButton_598970(unsigned, unsigned, unsigned, unsigned, unsigned,
                         unsigned, unsigned, ...);
}
namespace nfs::sweep22 { int NFS_THISCALL PushFrame_588350(void*, void*); }

namespace nfs::frontend {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned char* Bytes(void* object, unsigned offset) {
    return static_cast<unsigned char*>(object) + offset;
}
void* Settings() { return Bytes(Global<void*>(NFS_AT(bss_0091CF90)), 0x134); }
void* Package(OnlineExistingScreen* screen) {
    return const_cast<char*>(static_cast<volatile OnlineExistingScreen*>(screen)->base.packageName);
}
using TextGetter = const char* NFS_THISCALL(void*);
using PutText = void NFS_THISCALL(void*, const char*);
#define EXISTING_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define EXISTING_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define EXISTING_SAVE_ESI EXISTING_PUSH("%%esi") ".cfi_offset 6, -8\n\t"
#define EXISTING_RESTORE_ESI "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\t"
}

struct OnlineExistingScreen::Construction {
    OnlineExistingScreen* volatile screen;
    void* volatile setup;
    volatile bool armed = false;
};
struct OnlineExistingScreen::Rows {
    OnlineExistingScreen* volatile screen;
    void* volatile allocation = nullptr;
    volatile int credit = -1;
};
struct OnlineExistingScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile allocation = nullptr;
    OnlineExistingScreen* volatile result = nullptr;
    volatile bool armed = false;
};

void OnlineExistingScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (!state.armed) return;
    state.armed = false;
    reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy();
}
void OnlineExistingScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    Construct_593920(screen, state.setup);
    static_cast<volatile OnlineExistingScreen*>(screen)->base.table = NFS_AT(rdata_0089DC34);
    screen->nameIndex = 0;
    screen->passwordIndex = 0;
    screen->nameRow = nullptr;
    screen->passwordRow = nullptr;
    screen->confirming = 0;
    for (unsigned i = 0; i != 5; ++i) screen->nameWords[i] = 0;
    state.armed = true;
    for (unsigned i = 0; i != 5; ++i) screen->passwordWords[i] = 0;
    CopyInitialCredentials(screen);
    BuildRows(screen);
    state.armed = false;
}
OnlineExistingScreen* NFS_THISCALL OnlineExistingScreen::Initialize(OnlineExistingScreen* screen, void* setup) {
    Construction state{screen, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return state.screen;
}
void NFS_THISCALL OnlineExistingScreen::Destroy(OnlineExistingScreen*) {
    // Native destructor has no local EH and transfers its original return.
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089DC34)), [base] "i"(&UIWidgetMenu::DestroyStorage) : "memory");
}

void OnlineExistingScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<Rows*>(payload);
    const int credit = state.credit;
    if (credit < 0) return;
    state.credit = -1;
    ::nfs::memory::runtime::Release(state.allocation);
}
unsigned OnlineExistingScreen::BuildEditableRow(Rows& state, unsigned kind) {
    state.allocation = ::nfs::memory::runtime::Allocate(0x18c);
    state.credit = static_cast<int>(kind);
    void* const raw = state.allocation;
    void* const built = raw != nullptr ? ConstructEditableRow(raw, kind) : nullptr;
    return AttachBuiltRow(&state, built);
}
void OnlineExistingScreen::BuildFrame(Rows& state, unsigned kind) {
    state.allocation = ::nfs::memory::runtime::Allocate(0x38);
    state.credit = static_cast<int>(kind);
    void* const raw = state.allocation;
    if (raw != nullptr) {
        static_cast<WidgetConstructionPrefix*>(raw)->InitializeDerived(
            1u, kind == 2 ? NFS_AT(rdata_0089C6A4) : NFS_AT(rdata_0089C6A4, 0x38));
    }
    PushBuiltFrame(&state, raw);
}
void OnlineExistingScreen::BuildRowsStorage(void* payload) {
    auto& state = *static_cast<Rows*>(payload);
    auto* const screen = state.screen;
    screen->nameIndex = BuildEditableRow(state, 0);
    screen->passwordIndex = BuildEditableRow(state, 1);
    BuildFrame(state, 2);
    BuildFrame(state, 3);
    PublishCaption(screen, 0x154, screen->nameIndex, 0xb32f2b49u);
    PublishCaption(screen, 0x158, screen->passwordIndex, 0x332c0b6fu);
    SelectIndexAndUpdateArrows_5a5ea0(screen, 1);
}
void NFS_THISCALL OnlineExistingScreen::BuildRows(OnlineExistingScreen* screen) {
    Rows state{screen};
    platform::RunWithRuntimeCleanup(BuildRowsStorage, ReleaseRow, &state);
}

unsigned NFS_THISCALL OnlineExistingScreen::CheckLobbyLogin(OnlineExistingScreen* screen) {
    const char* const name = static_cast<const char*>(MemberFor_56e320(Settings()));
    if (*name != 0) {
        // The name callback can replace the registry. Native reloads it here.
        const char* const password = static_cast<const char*>(MemberFor_56e360(Settings()));
        if (*password != 0) {
            return (reinterpret_cast<unsigned>(password) & 0xffffff00u) | 1u;
        }
    }
    const char* const package =
        static_cast<volatile OnlineExistingScreen*>(screen)->base.packageName;
    return PostMissingCredentials(package);
}

unsigned OnlineExistingScreen::PostMissingCredentials(const char*) {
    // Lookup's key remains the eighth dialog word, while package is held in ESI.
    asm volatile(EXISTING_SAVE_ESI "movl 8(%%esp), %%esi\n\t"
        EXISTING_PUSH("$0x9da1f76d") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        EXISTING_PUSH("%%eax") EXISTING_PUSH("$-1") EXISTING_PUSH("$-1")
        EXISTING_PUSH("$0x417b2601") EXISTING_PUSH("$1")
        EXISTING_PUSH("$%c[empty]") EXISTING_PUSH("%%esi")
        "call %P[show]\n\t" EXISTING_ADD("32") "xorb %%al, %%al\n\t"
        EXISTING_RESTORE_ESI "ret"
        : : [empty] "i"(NFS_AT(sharedZeroSentinel)), [show] "i"(&ShowOneButton_598970)
        : "memory");
}

unsigned OnlineExistingScreen::AskAndPost(OnlineExistingScreen*) {
    // The consumer tests only AL and retains the complete reply on refusal.
    asm volatile(EXISTING_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl %%esi, %%ecx\n\t"
        "call %P[check]\n\ttestb %%al, %%al\n\tjz 1f\n\t"
        EXISTING_PUSH("%%esi") "call %P[post]\n\t" EXISTING_ADD("4")
        "1:\n\t" EXISTING_RESTORE_ESI "ret"
        : : [check] "i"(&CheckLobbyLogin), [post] "i"(&PostConfirmation) : "memory");
}
void OnlineExistingScreen::Cancel(OnlineExistingScreen* screen) {
    screen->confirming = 0;
    const char* const name = reinterpret_cast<const char*>(Bytes(Global<void*>(NFS_AT(bss_0091CA68)), 0x13));
    void* const firstSettings = Settings();
    StoreName_56e380(firstSettings, name);
    const char* const password = reinterpret_cast<const char*>(Bytes(Global<void*>(NFS_AT(bss_0091CA68)), 0x27));
    void* const secondSettings = Settings();
    CodeAt<PutText>(0x0056e400u)(secondSettings, password);
    ChangeToPrevScreen_5335d0(Global<void*>(NFS_AT(bss_0091CA68)));
}
void OnlineExistingScreen::CommitEditedValue(OnlineExistingScreen*, void* edited, bool password) {
    const char* const text = reinterpret_cast<const char*>(Bytes(edited, 0x4c));
    int length;
    void* const names = MeasureEditedText(text, &length);
    const char* const value = length != 0 ? text : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    if (password) CodeAt<PutText>(0x0056e400u)(names, value);
    else StoreName_56e380(names, value);
    if (length == 0) {
        const char* const placeholder = ::nfs::frontend::language::LookupText(0xbb298a80u);
        CodeAt<void NFS_THISCALL(void*, const char*)>(0x0050e6c0u)(edited, placeholder);
    }
}
void NFS_THISCALL OnlineExistingScreen::Notify(OnlineExistingScreen* screen, unsigned message,
    unsigned second, unsigned third, unsigned fourth) {
    // Native holds all four words before the unconditional base callback.
    struct Notification { volatile unsigned message, payload, third, fourth; } held{message, second, third, fourth};
    using Forward = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
    CodeAt<Forward>(0x005a96c0u)(screen, held.message, held.payload, held.third, held.fourth);
    const unsigned event = held.message;
    void* const payload = reinterpret_cast<void*>(held.payload);
    switch (event) {
        case 0x35f8620bu: {
            void* const package = Package(screen);
            void* const stack = Global<void*>(NFS_AT(publishedFrontendController));
            void* const found = ScreenPackageStack::FindPackage(
                static_cast<const ScreenPackageStack*>(stack), static_cast<const char*>(package));
            Field<unsigned>(found, 0x20) = 0xff;
            break;
        }
        case 0x0c407210u:
            if (payload != nullptr && Field<unsigned>(payload, 0x10) == 0xd79b07a0u) AskAndPost(screen);
            break;
        case 0x406415e3u:
            AskAndPost(screen);
            break;
        case 0x72619778u:
        case 0x911c0a4bu:
            ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
                static_cast<const char*>(Package(screen)), event == 0x72619778u ? 0x444969fdu : 0x444969feu, 0x0280164fu, 1);
            break;
        case 0x81017864u:
            if (screen->selectedWidget == screen->nameRow) {
                void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
                char* const destination = reinterpret_cast<char*>(Bytes(settings, 0x32c));
                const char* const name = CodeAt<TextGetter>(0x0056e320u)(Bytes(settings, 0x134));
                CodeAt<void(char*, const char*)>(0x00460c70u)(destination, name);
            }
            break;
        case 0x911ab364u:
            Cancel(screen);
            break;
        case 0xc9d30688u:
            VisitEntries_588d20(screen);
            break;
        case 0xda5b8712u: {
            void* const edited = screen->selectedWidget;
            if (edited == screen->nameRow) CommitEditedValue(screen, edited, false);
            else if (edited == screen->passwordRow) CommitEditedValue(screen, edited, true);
            VisitEntries_588d20(screen);
            break;
        }
        case 0xe1fde1d1u:
            if (screen->confirming == 0) AskAndPost(screen);
            else {
                Field<unsigned char>(Global<void*>(NFS_AT(bss_0091CA68)), 0x11) = 1;
                ChangeToNextScreen_533560(Global<void*>(NFS_AT(bss_0091CA68)));
                screen->confirming = 0;
            }
            break;
        default: break;
    }
}

// These kernels retain only the packets exposed across native callbacks.
void OnlineExistingScreen::CopyInitialCredentials(OnlineExistingScreen*) {
    asm volatile(EXISTING_SAVE_ESI "movl 8(%%esp), %%esi\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t"
        EXISTING_PUSH("$16") "addl $0x134, %%ecx\n\tcall " NFS_ASM_CODE(5694240) "\n\t"
        EXISTING_PUSH("%%eax") "leal 0x12c(%%esi), %%eax\n\t" EXISTING_PUSH("%%eax")
        "call " NFS_ASM_CODE(4590752) "\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t"
        EXISTING_ADD("12") EXISTING_PUSH("$16") "addl $0x134, %%ecx\n\tcall " NFS_ASM_CODE(5694304) "\n\t"
        EXISTING_PUSH("%%eax") "leal 0x140(%%esi), %%eax\n\t" EXISTING_PUSH("%%eax")
        "call " NFS_ASM_CODE(4590752) "\n\t" EXISTING_ADD("12") EXISTING_RESTORE_ESI "ret"
        : : : "memory");
}
void* OnlineExistingScreen::ConstructEditableRow(void*, unsigned) {
    asm volatile(EXISTING_SAVE_ESI "movl 8(%%esp), %%esi\n\tcmpl $0, 12(%%esp)\n\tjne 1f\n\t"
        "movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t" EXISTING_PUSH("$1") EXISTING_PUSH("$2")
        "addl $0x134, %%ecx\n\tcall " NFS_ASM_CODE(5694240) "\n\t" EXISTING_PUSH("%%eax")
        "movl %%esi, %%ecx\n\tcall " NFS_ASM_CODE(5376752) "\n\t.cfi_adjust_cfa_offset -12\n\tjmp 2f\n\t"
        "1: movl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t" EXISTING_PUSH("$1") EXISTING_PUSH("$5")
        "addl $0x134, %%ecx\n\tcall " NFS_ASM_CODE(5694304) "\n\t" EXISTING_PUSH("%%eax")
        "movl %%esi, %%ecx\n\tcall " NFS_ASM_CODE(5377056) "\n\t.cfi_adjust_cfa_offset -12\n\t"
        "2: " EXISTING_RESTORE_ESI "ret" : : : "memory");
}
unsigned OnlineExistingScreen::AttachBuiltRow(Rows*, void*) {
    static_assert(offsetof(Rows, credit) == 8);
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%ecx\n\t"
        EXISTING_PUSH("8(%%esp)") "movl $-1, 8(%%edx)\n\tcall %P[attach]\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [attach] "i"(&AttachSample) : "memory");
}
void OnlineExistingScreen::PushBuiltFrame(Rows*, void*) {
    asm volatile("movl 4(%%esp), %%edx\n\tmovl (%%edx), %%ecx\n\t"
        EXISTING_PUSH("8(%%esp)") "movl $-1, 8(%%edx)\n\tcall %P[push]\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [push] "i"(&nfs::sweep22::PushFrame_588350) : "memory");
}
void OnlineExistingScreen::PublishCaption(OnlineExistingScreen*, unsigned, unsigned, unsigned) {
    asm volatile(EXISTING_SAVE_ESI EXISTING_PUSH("%%edi") ".cfi_offset 7, -12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esp), %%edi\n\tmovl %%esi, %%ecx\n\t"
        EXISTING_PUSH("20(%%esp)") "call %P[item]\n\t.cfi_adjust_cfa_offset -4\n\t"
        EXISTING_PUSH("24(%%esp)") "movl %%eax, (%%esi,%%edi)\n\tcall " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        "movl (%%esi,%%edi), %%ecx\n\t" EXISTING_ADD("4") EXISTING_PUSH("%%eax")
        "call " NFS_ASM_CODE(5721648) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t" EXISTING_RESTORE_ESI "ret"
        : : [item] "i"(&ItemAt_588280) : "memory");
}
void OnlineExistingScreen::PostConfirmation(OnlineExistingScreen*) {
    asm volatile("movl 4(%%esp), %%eax\n\t" EXISTING_PUSH("$255")
        "movb $1, 0x15c(%%eax)\n\tmovl 16(%%eax), %%edx\n\tmovl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%ecx\n\t"
        EXISTING_PUSH("$-4") EXISTING_PUSH("%%edx") EXISTING_PUSH("$0x587c018b")
        "call " NFS_ASM_CODE(5336032) "\n\t.cfi_adjust_cfa_offset -16\n\tret" : : : "memory");
}
void* OnlineExistingScreen::MeasureEditedText(const char*, int*) {
    asm volatile(EXISTING_SAVE_ESI "movl 12(%%esp), %%esi\n\t" EXISTING_PUSH("8(%%esp)")
        "call " NFS_ASM_CODE(4590672) "\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%ecx\n\t" EXISTING_ADD("4")
        "movl %%eax, (%%esi)\n\tleal 0x134(%%ecx), %%eax\n\t" EXISTING_RESTORE_ESI "ret" : : : "memory");
}

OnlineExistingScreen* OnlineExistingScreen::DeleteArguments(OnlineExistingScreen* screen, const volatile unsigned char* flags) {
    OnlineExistingScreen* volatile held = screen;
    Destroy(held);
    if ((*flags & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(held);
    return held;
}
OnlineExistingScreen* NFS_THISCALL OnlineExistingScreen::Delete(OnlineExistingScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EXISTING_PUSH("%%eax") EXISTING_PUSH("%%ecx")
        "call %P[entry]\n\t" EXISTING_ADD("8") "ret $4" : : [entry] "i"(&DeleteArguments) : "memory");
}
void OnlineExistingScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.allocation = ::nfs::memory::runtime::Allocate(0x160);
    state.armed = true;
    void* const raw = state.allocation;
    if (raw != nullptr) state.result = Initialize(static_cast<OnlineExistingScreen*>(raw),
        reinterpret_cast<void*>(*state.setupCell));
    state.armed = false;
}
void OnlineExistingScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.allocation);
}
OnlineExistingScreen* OnlineExistingScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
OnlineExistingScreen* OnlineExistingScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" EXISTING_PUSH("%%eax") "call %P[entry]\n\t"
        EXISTING_ADD("4") "ret" : : [entry] "i"(&CreateArguments) : "memory");
}

void* NFS_THISCALL Construct_534f90(void* self, void* setup) {
    return OnlineExistingScreen::Initialize(static_cast<OnlineExistingScreen*>(self), setup);
}
void NFS_THISCALL BuildOptionRows_520e90(void* self) {
    OnlineExistingScreen::BuildRows(static_cast<OnlineExistingScreen*>(self));
}
void NFS_THISCALL HandleMessage_5350a0(void* self, unsigned message, unsigned second, unsigned third, unsigned fourth) {
    OnlineExistingScreen::Notify(static_cast<OnlineExistingScreen*>(self), message, second, third, fourth);
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x00512bc0, nfs::frontend::OnlineExistingScreen::CheckLobbyLogin);
NFS_DIAGNOSTIC_CODE(0x00512bc0, nfs::frontend::OnlineExistingScreen::CheckLobbyLogin);
NFS_BIND_CODE(0x00534f90, nfs::frontend::Construct_534f90);
NFS_DIAGNOSTIC_CODE(0x00534f90, nfs::frontend::Construct_534f90);
NFS_BIND_CODE(0x00520e90, nfs::frontend::BuildOptionRows_520e90);
NFS_DIAGNOSTIC_CODE(0x00520e90, nfs::frontend::BuildOptionRows_520e90);
NFS_BIND_CODE(0x005350a0, nfs::frontend::HandleMessage_5350a0);
NFS_DIAGNOSTIC_CODE(0x005350a0, nfs::frontend::HandleMessage_5350a0);
NFS_BIND_CODE(0x00535070, nfs::frontend::OnlineExistingScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00535070, nfs::frontend::OnlineExistingScreen::Destroy);
NFS_BIND_CODE(0x0054a810, nfs::frontend::OnlineExistingScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054a810, nfs::frontend::OnlineExistingScreen::Delete);
NFS_BIND_CODE(0x0054a7b0, nfs::frontend::OnlineExistingScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054a7b0, nfs::frontend::OnlineExistingScreen::Create);
