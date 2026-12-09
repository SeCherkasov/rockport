#include "game/frontend/original_data/pause_display_options_package.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/settings_main_screen.h"

#include "core/hook.h"
#include "game/frontend/portoptions.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
unsigned char ButtonByte_571e80(const char* package);

void* NFS_THISCALL LookupName(void* self, const char* name);
void* NFS_THISCALL FindByMatcher(void* self, const void* key);
bool CurrentChildHasKeyInRange_524aa0(
    const char* package, const void* key, const void* childKey);
void SelectChildByKey_524920(
    const char* package, const void* key, const void* childKey, char alsoClear);
}
namespace nfs::sweep52 {
void NFS_THISCALL Open_529230(void* self, const void* name);
}
namespace nfs::memory {
void* BumpAllocate(unsigned size);
void* AccountForBlock(void* event);
}

namespace nfs::frontend {
namespace {
template <class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
constexpr unsigned kGroup = 0x47ff4e7cu;
constexpr unsigned kEntry = 0xde6eff34u;
constexpr unsigned kPlainPageFlags = 0x48u;
#define SETTINGS_PUSH(word) "pushl " word "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define SETTINGS_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define SETTINGS_FRAME \
    volatile unsigned frameAnchor = 0; \
    asm volatile("" : : "m"(frameAnchor) : "memory")
#define SETTINGS_X87 \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

// These named cleanup providers have one semantic formal. Their original
// callers still leave the extra descriptor/size words pending at the CALL.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReleaseNativeAllocation(const volatile void* blockCell, const void* descriptor) {
    SETTINGS_FRAME;
    asm volatile("pushl $0\n\tpushl %%edi\n\tmovl (%%esi), %%eax\n\t"
        "pushl %%eax\n\tcall %P[release]\n\taddl $12, %%esp"
        : : "S"(blockCell), "D"(descriptor), [release] "i"(&::nfs::memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
ReleaseArenaAllocation(const volatile unsigned* arguments) {
    SETTINGS_FRAME;
    // Funclet86FF30 pushes size8 before reloading its original message cell.
    asm volatile("pushl $8\n\tmovl (%%esi), %%eax\n\tpushl %%eax\n\t"
        "call %P[account]\n\taddl $8, %%esp"
        : : "S"(arguments), [account] "i"(&memory::AccountForBlock)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void* Registry() { return Global<void*>(NFS_AT(bss_0091CF90)); }
unsigned RegistryFlags() { return Field<unsigned>(Registry(), 0x12c); }

// Ordinary opens reload the engine with the complete four-word packet pending.
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
OpenPage(unsigned name, unsigned first) {
    SETTINGS_FRAME;
    asm volatile("pushl $0\n\tpushl $0\n\tpushl %%edi\n\tpushl %%esi\n\t"
        "movl %c[engine], %%ecx\n\tcall %P[open]"
        : : "S"(name), "D"(first), [engine] "i"(NFS_AT(publishedFrontendController)),
            [open] "i"(&::nfs::frontend::screen_stack_entries::Switch)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
OpenNetworkPage(void* registry) {
    SETTINGS_FRAME;
    asm volatile("movl 300(%%esi), %%eax\n\tpushl $0\n\tpushl $0\n\t"
        "orl $0x800, %%eax\n\tpushl $0\n\tmovl %%eax, 300(%%esi)\n\t"
        "pushl %[name]\n\tmovl %c[engine], %%ecx\n\tcall %P[open]"
        : : "S"(registry), [name] "i"(NFS_AT(rdata_0089D1F0)),
            [engine] "i"(NFS_AT(publishedFrontendController)), [open] "i"(&::nfs::frontend::screen_stack_entries::Switch)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
OpenControllerPage(SettingsMainScreen* screen) {
    SETTINGS_FRAME;
    // This arm captures the engine before its two leading zero words.
    asm volatile("movzbl 328(%%esi), %%eax\n\ttestb %%al, %%al\n\t"
        "movl %c[engine], %%ecx\n\tpushl $0\n\tpushl $0\n\t"
        "jz 1f\n\tpushl %%eax\n\tpushl %[paused]\n\tjmp 2f\n\t"
        "1: pushl $0\n\tpushl %[plain]\n\t2: call %P[open]"
        : : "S"(screen), [engine] "i"(NFS_AT(publishedFrontendController)),
            [paused] "i"(NFS_AT(rdata_008971A8)), [plain] "i"(NFS_AT(rdata_0089E540)),
            [open] "i"(&::nfs::frontend::screen_stack_entries::Switch)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
}

struct SettingsMainScreen::Construction {
    SettingsMainScreen* screen;
    void* setup;
    volatile bool baseCredit = false;
};
struct SettingsMainScreen::Allocation {
    void* const& setup;
    SettingsMainScreen* volatile block = nullptr;
    SettingsMainScreen* result = nullptr;
    volatile bool allocationCredit = false;
};
struct SettingsMainScreen::Row {
    unsigned key;
    unsigned title;
    unsigned table;
    const void* cleanupDescriptor;
};
struct SettingsMainScreen::RowConstruction {
    const Row& row;
    void* volatile block = nullptr;
    volatile bool allocationCredit = false;
};
struct SettingsMainScreen::ArenaConstruction {
    volatile unsigned* arguments;
    volatile bool allocationCredit = false;
};

void SettingsMainScreen::ReleaseConstruction(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseCredit) {
        state.baseCredit = false;
        state.screen->menu.Destroy();
    }
}
void SettingsMainScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    void* setup = state.setup;
    // Native EDI retains the setup independently of the incoming cell.
    asm volatile("" : "+D"(setup) : : "memory");
    state.screen->menu.Initialize(setup);
    auto* const fields = static_cast<volatile SettingsMainScreen*>(state.screen);
    fields->menu.base.table = NFS_AT(rdata_0089E52C);
    asm volatile("" : "+D"(setup) : : "memory");
    const unsigned char present = Field<void*>(setup, 8) != nullptr;
    state.baseCredit = true;
    fields->inRace = present;
    fields->menu.scroller.targetColor = present ? 0xffffae40u : 0xffffffffu;
    fields->menu.scroller.sourceColor = present ? 0x00ffae40u : 0x00ffffffu;
    Populate(state.screen);
    state.baseCredit = false;
}
SettingsMainScreen* NFS_THISCALL SettingsMainScreen::Initialize(
    SettingsMainScreen* screen, void* setup) {
    Construction state{screen, setup};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseConstruction, &state);
    return screen;
}
void SettingsMainScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.allocationCredit) {
        state.allocationCredit = false;
        ReleaseNativeAllocation(
            &state.block, reinterpret_cast<const void*>(NFS_AT(rdata_008A07F0)));
    }
}
void SettingsMainScreen::AllocateStorage(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<SettingsMainScreen*>(memory::runtime::Allocate(0x14c));
    state.allocationCredit = true;
    SettingsMainScreen* const block = state.block;
    if (block != nullptr) {
        void* const setup = static_cast<void* const volatile&>(state.setup);
        Initialize(block, setup);
    }
    state.result = block;
    state.allocationCredit = false;
}
SettingsMainScreen* SettingsMainScreen::Create(void* const& setup) {
    Allocation state{setup};
    platform::RunWithRuntimeCleanup(AllocateStorage, ReleaseAllocation, &state);
    return state.result;
}
void NFS_THISCALL SettingsMainScreen::Destroy(SettingsMainScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_0089E52C)), [base] "i"(&IconScrollerMenu::DestroyStorage) : "memory");
}
SettingsMainScreen* SettingsMainScreen::DeleteArguments(
    SettingsMainScreen* screen, const volatile unsigned char* flags) {
    Destroy(screen);
    if ((*flags & 1u) != 0) {
        memory::runtime::Release(screen);
    }
    return screen;
}
SettingsMainScreen* NFS_THISCALL SettingsMainScreen::Delete(SettingsMainScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        SETTINGS_PUSH("%%eax") SETTINGS_PUSH("%%ecx")
        "call %P[body]\n\t" SETTINGS_ADD("8") "ret $4"
        : : [body] "i"(&DeleteArguments) : "memory");
}

void SettingsMainScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.allocationCredit) {
        state.allocationCredit = false;
        ReleaseNativeAllocation(&state.block, state.row.cleanupDescriptor);
    }
}
void SettingsMainScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    state.block = memory::runtime::Allocate(0x4c);
    state.allocationCredit = state.row.cleanupDescriptor != nullptr;
    void* const block = state.block;
    if (block != nullptr) {
        static_cast<::nfs::frontend::IconPanelItem*>(block)->Initialize(state.row.key,
                              reinterpret_cast<void*>(state.row.title), nullptr);
        Field<unsigned>(block, 0) = state.row.table;
    }
    state.allocationCredit = false;
}
void SettingsMainScreen::AddRow(const Row& row) {
    RowConstruction state{row};
    if (row.cleanupDescriptor != nullptr) {
        platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    } else {
        // The pre-existing port entry has no native row unwind descriptor.
        ConstructRow(&state);
    }
    // Native credit is gone before the append, including its null-item path.
    AppendThenSetField_573960(this, state.block);
}
void NFS_STDCALL SettingsMainScreen::SelectExtendedOptions(
    unsigned, unsigned key, unsigned, unsigned, unsigned) {
    if (key == static_cast<unsigned>(TransitionAction::Choose)) {
        void* const page = Field<void*>(Registry(), 0x10);
        Field<unsigned>(page, 0x24) = kExtendedOptionsPage;
    }
}
unsigned __attribute__((noipa, optimize("no-omit-frame-pointer")))
SettingsMainScreen::ReadVisibilityState() {
    SETTINGS_FRAME;
    unsigned result;
    asm volatile("pushl 16(%%esi)\n\tcall %P[query]\n\t"
        "movb 297(%%esi), %%cl\n\taddl $4, %%esp\n\t"
        "movzbl %%al, %%eax\n\tmovzbl %%cl, %%ecx\n\t"
        "shll $8, %%ecx\n\torl %%ecx, %%eax"
        : "=a"(result) : "S"(this), [query] "i"(&ButtonByte_571e80)
        : "ecx", "edx", "cc", "memory", SETTINGS_X87);
    return result;
}
void __attribute__((noipa, optimize("no-omit-frame-pointer")))
SettingsMainScreen::SetCaptionAndRefresh() {
    SETTINGS_FRAME;
    asm volatile("cmpb $0, 328(%%esi)\n\tmovl 16(%%esi), %%eax\n\tjne 1f\n\t"
        "pushl $0x4eca678c\n\tpushl $0xb71b576d\n\tjmp 2f\n\t"
        "1: pushl $0x1d7bb6c9\n\tpushl $0x863404b5\n\t"
        "2: pushl %%eax\n\tcall %P[caption]\n\tmovl (%%esi), %%edx\n\t"
        "addl $12, %%esp\n\tmovl %%esi, %%ecx\n\tcall *12(%%edx)"
        : : "S"(this), [caption] "i"(&::nfs::frontend::language::SetObjectTextKey)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void SettingsMainScreen::AppendSettingsRows() {
    const Row rows[] = {
        {0xf37af144u, 0xe76cd783u, NFS_AT(rdata_0089B890, 0x40),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF58))},
        {0x8a006328u, 0xe8e24508u, NFS_AT(rdata_0089B890, 0x48),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF50))},
        {0x4df98fb2u, 0xd0cf6ee1u, NFS_AT(rdata_0089B890, 0x50),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF44))},
        {0xd708efefu, 0xf760eabeu, NFS_AT(rdata_0089B890, 0x58),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF38))},
        {0xa04a7b26u, 0x04dc6db5u, NFS_AT(rdata_0089B890, 0x60),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF28))},
        {0x5a5e5137u, 0x7d347e05u, NFS_AT(rdata_0089B890, 0x70),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF1C))},
        {0xc52ccbf6u, 0xdcfb6b36u, NFS_AT(rdata_0089B890, 0x68),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF10))},
        {0x51009e20u, 0x0905101fu, NFS_AT(rdata_0089B890, 0x78),
         reinterpret_cast<const void*>(NFS_AT(rdata_0089CF04))}
    };
    // Preserve the stock menu rows and the port's separate Extended page.
    static void* extendedTable[2];
    extendedTable[0] = Field<void*>(reinterpret_cast<void*>(rows[0].table), 0);
    extendedTable[1] = reinterpret_cast<void*>(&SelectExtendedOptions);
    AddRow({rows[0].key, kExtendedOptionsTitle,
                    reinterpret_cast<unsigned>(extendedTable), nullptr});
    for (unsigned index = 0; index != 5; ++index) {
        AddRow(rows[index]);
    }
    if ((RegistryFlags() & 8u) != 0) {
        AddRow(rows[5]);
    }
    auto* const fields = static_cast<volatile SettingsMainScreen*>(this);
    if (fields->inRace == 0 && (RegistryFlags() & 8u) == 0) {
        AddRow(rows[6]);
        AddRow(rows[7]);
    }
}
void SettingsMainScreen::ApplyScrollerVisibility(VisibilityState visibility) {
    auto* const fields = static_cast<volatile SettingsMainScreen*>(this);
    if (visibility.RestoresSelection()) {
        fields->menu.scroller.suspended = 0;
        fields->menu.scroller.expanding = 1;
        fields->menu.scroller.collapsing = 0;
        fields->menu.selectionWord = 0;
    }
    using Show = void NFS_THISCALL(void*, unsigned);
    void* const scroller = &menu.scroller;
    void* const table = Field<void*>(scroller, 0);
    Field<Show*>(table, 0x40)(scroller, visibility.ButtonVisibility());
}
void NFS_THISCALL SettingsMainScreen::Populate(SettingsMainScreen* screen) {
    screen->AppendSettingsRows();
    const VisibilityState visibility{screen->ReadVisibilityState()};
    screen->ApplyScrollerVisibility(visibility);
    screen->SetCaptionAndRefresh();
}

void __attribute__((noipa, optimize("no-omit-frame-pointer")))
SettingsMainScreen::ClearTransitionAndRemember(const unsigned* payload) {
    SETTINGS_FRAME;
    // The bit publication occurs with third/second/first already pending.
    asm volatile("movl %c[registry], %%eax\n\tmovl 300(%%eax), %%ecx\n\t"
        "movl (%%edi), %%edx\n\t"
        "pushl 12(%%edi)\n\tpushl 8(%%edi)\n\tandl $-17, %%ecx\n\t"
        "pushl 4(%%edi)\n\tmovl %%ecx, 300(%%eax)\n\tpushl %%edx\n\t"
        "movl %%esi, %%ecx\n\tcall %P[remember]"
        : : "S"(this), "D"(payload), [registry] "i"(NFS_AT(bss_0091CF90)),
            [remember] "i"(&IconScrollerMenu_RememberMessage_573840)
        : "eax", "ecx", "edx", "cc", "memory", SETTINGS_X87);
}
void SettingsMainScreen::ResetCurrentEntry() {
    const char* const package =
        static_cast<volatile SettingsMainScreen*>(this)->menu.base.packageName;
    if (package == nullptr) {
        return;
    }
    void* const owner = LookupName(
        Global<void*>(NFS_AT(publishedFrontendController)), package);
    if (owner == nullptr) {
        return;
    }
    void* const group = FindByMatcher(owner, reinterpret_cast<const void*>(kGroup));
    if (group == nullptr) {
        return;
    }
    void* const entry = static_cast<::nfs::frontend::FEObject*>(group)->FindScript(reinterpret_cast<const void*>(kEntry));
    if (entry == nullptr) {
        return;
    }
    static_cast<::nfs::frontend::FEObject*>(group)->MakeScriptCurrent(entry, 0);
    Field<unsigned>(entry, 0x10) = 0;
}
void SettingsMainScreen::ReleaseArenaHead(void* payload) {
    auto& state = *static_cast<ArenaConstruction*>(payload);
    if (state.allocationCredit) {
        state.allocationCredit = false;
        // Native funclet 86FF30 rereads the original incoming message cell.
        ReleaseArenaAllocation(state.arguments);
    }
}
void SettingsMainScreen::ConstructArenaHead(void* payload) {
    auto& state = *static_cast<ArenaConstruction*>(payload);
    void* const block = memory::BumpAllocate(8);
    state.arguments[0] = reinterpret_cast<unsigned>(block);
    state.allocationCredit = true;
    if (block != nullptr) {
        ::nfs::frontend::UnpauseEvent::ConstructEntry(block);
    }
    state.allocationCredit = false;
}
void SettingsMainScreen::OpenSelectedPage(void* registry, unsigned page) {
    const auto pausedPage = [this, registry](unsigned paused, unsigned plain) {
        if (static_cast<volatile SettingsMainScreen*>(this)->inRace != 0 &&
            (Field<unsigned>(registry, 0x12c) & kPlainPageFlags) == 0) {
            OpenPage(paused, 1);
        } else {
            OpenPage(plain, 0);
        }
    };
    switch (page) {
        case 1:
            pausedPage(NFS_AT(pausePcDisplayOptionsPackageName), NFS_AT(rdata_0089E568));
            break;
        case 0:
        case 3:
        case 4:
        case 9:
        case kExtendedOptionsPage:
            pausedPage(NFS_AT(rdata_00897450), NFS_AT(rdata_0089E55C));
            break;
        case 5:
            OpenControllerPage(this);
            break;
        case 6:
            OpenPage(NFS_AT(rdata_0089B5C4), 0);
            break;
        case 7:
            OpenNetworkPage(registry);
            break;
        case 8:
            OpenPage(NFS_AT(rdata_0089DAE0), 0);
            break;
        default:
            break;
    }
}
void SettingsMainScreen::FinishTransition(volatile unsigned* arguments) {
    const auto pending = static_cast<TransitionAction>(
        static_cast<volatile SettingsMainScreen*>(this)->menu.pendingMessage);
    if (pending == TransitionAction::Reset) {
        ArenaConstruction state{arguments};
        platform::RunWithRuntimeCleanup(ConstructArenaHead, ReleaseArenaHead, &state);
        return;
    }
    if (pending == TransitionAction::Remember) {
        if (static_cast<volatile SettingsMainScreen*>(this)->inRace != 0) {
            OpenPage(NFS_AT(rdata_00897464), 0);
            return;
        }
        const unsigned flags = RegistryFlags();
        const char* const name = (flags & kPlainPageFlags) != 0
            ? Global<const char*>(NFS_AT(data_008F3220))
            : reinterpret_cast<const char*>(NFS_AT(rdata_0089AE54));
        sweep52::Open_529230(this, name);
        return;
    }
    if (pending == TransitionAction::Choose) {
        void* const registry = Registry();
        void* const child = Field<void*>(registry, 0x10);
        const unsigned page = Field<unsigned>(child, 0x24);
        if (page <= 9u || page == kExtendedOptionsPage) {
            OpenSelectedPage(registry, page);
        }
    }
}
void SettingsMainScreen::HandleRemember(const unsigned* payload) {
    ClearTransitionAndRemember(payload);
    if (static_cast<volatile SettingsMainScreen*>(this)->inRace != 0) {
        const char* const package =
            static_cast<volatile SettingsMainScreen*>(this)->menu.base.packageName;
        SelectChildByKey_524920(package, reinterpret_cast<const void*>(kGroup),
                               reinterpret_cast<const void*>(kEntry), 1);
    } else if ((RegistryFlags() & kPlainPageFlags) != 0) {
        const char* const package =
            static_cast<volatile SettingsMainScreen*>(this)->menu.base.packageName;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x587c018bu, package, -4, 0xff);
    }
}
void SettingsMainScreen::HandleChoose(unsigned first, unsigned second, unsigned third) {
    const char* const package =
        static_cast<volatile SettingsMainScreen*>(this)->menu.base.packageName;
    if (!CurrentChildHasKeyInRange_524aa0(
            package, reinterpret_cast<const void*>(kGroup),
            reinterpret_cast<const void*>(kEntry))) {
        IconScrollerMenu_RememberMessage_573840(
            this, static_cast<unsigned>(TransitionAction::Choose), first, second, third);
        const char* const freshPackage =
            static_cast<volatile SettingsMainScreen*>(this)->menu.base.packageName;
        SelectChildByKey_524920(
            freshPackage, reinterpret_cast<const void*>(kGroup),
            reinterpret_cast<const void*>(kEntry), 1);
    }
}
void SettingsMainScreen::Route(SettingsMainScreen* screen, volatile unsigned* arguments) {
    // The payload is held across the base call; only the message cell is reread.
    const unsigned message = arguments[0];
    const unsigned first = arguments[1];
    const unsigned second = arguments[2];
    const unsigned third = arguments[3];
    HandleListPageMessage_587d30(screen, message, reinterpret_cast<void*>(first), second, third);
    const unsigned routedMessage = arguments[0];
    const unsigned payload[] = {routedMessage, first, second, third};
    switch (static_cast<TransitionAction>(routedMessage)) {
        case TransitionAction::Remember:
            screen->HandleRemember(payload);
            break;
        case TransitionAction::Choose:
            screen->HandleChoose(first, second, third);
            break;
        case TransitionAction::Reset:
            screen->ClearTransitionAndRemember(payload);
            screen->ResetCurrentEntry();
            break;
        case TransitionAction::Finished:
            screen->FinishTransition(arguments);
            break;
        default:
            break;
    }
}
void NFS_THISCALL SettingsMainScreen::Notify(SettingsMainScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
        SETTINGS_PUSH("%%eax") SETTINGS_PUSH("%%ecx")
        "call %P[body]\n\t" SETTINGS_ADD("8") "ret $16"
        : : [body] "i"(&Route) : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00545250, nfs::frontend::SettingsMainScreen::Initialize);
NFS_DIAGNOSTIC_CODE(0x00545250, nfs::frontend::SettingsMainScreen::Initialize);
NFS_BIND_CODE(0x005452E0, nfs::frontend::SettingsMainScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x005452E0, nfs::frontend::SettingsMainScreen::Delete);
NFS_BIND_CODE(0x00545300, nfs::frontend::SettingsMainScreen::Destroy);
NFS_DIAGNOSTIC_CODE(0x00545300, nfs::frontend::SettingsMainScreen::Destroy);
NFS_BIND_CODE(0x00545310, nfs::frontend::SettingsMainScreen::Notify);
NFS_DIAGNOSTIC_CODE(0x00545310, nfs::frontend::SettingsMainScreen::Notify);
NFS_BIND_CODE(0x00528F30, nfs::frontend::SettingsMainScreen::Populate);
NFS_DIAGNOSTIC_CODE(0x00528F30, nfs::frontend::SettingsMainScreen::Populate);
