#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/race/status/race_publication.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/frontend/screens/owned_dialog_session.h"
#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/race_mode_screen.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/database/frontend_database.h"
#include "game/race/parameters/custom_race.h"
#include "game/race/parameters/custom_race_settings.h"
#include "core/opaque.h"
#include "game/race/database/race_database.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::frontend {
void* NFS_THISCALL Construct_593920(void*, void*);
void* NFS_THISCALL RecordAt_56dbe0(void*, int);

void* NFS_THISCALL ItemAt_588280(void*, unsigned);
void* NFS_THISCALL Construct_7bf6c0(void*, void*);
}
namespace nfs::sweep51 {
void NFS_THISCALL Announce_7ac8b0(void*);
void NFS_THISCALL Announce_7acad0(void*);
void NFS_THISCALL Announce_7accb0(void*);
void NFS_THISCALL Announce_7ace50(void*);
void NFS_THISCALL Announce_7ad0f0(void*);
void NFS_THISCALL Announce_7ad310(void*);
}

namespace nfs::frontend {
namespace {

// Only fields used by this screen's observed opening/message operations are exposed.
struct __attribute__((may_alias)) SelectionState {
    unsigned char unk_0[0x18];
    volatile unsigned mode;
    unsigned char unk_1c[0x110];
    volatile unsigned flags;
    unsigned char unk_130[8];
    volatile unsigned char unk_138;
    unsigned char unk_139[8];
    volatile unsigned char unk_141;
    volatile unsigned char unk_142;
    volatile unsigned char unk_143;
    volatile unsigned char unk_144;
    char nameText[13];
    char comparedNameText[13];
    volatile unsigned char unk_15f;
    unsigned char unk_160[4];
    volatile unsigned selection;
    volatile unsigned alternativeMode;
    unsigned char unk_16c[0x24];
    volatile unsigned char unk_190;
    volatile unsigned char unk_191;
};
static_assert(offsetof(SelectionState, mode) == 0x18);
static_assert(offsetof(SelectionState, flags) == 0x12c);
static_assert(offsetof(SelectionState, selection) == 0x164);
static_assert(offsetof(SelectionState, alternativeMode) == 0x168);
static_assert(offsetof(SelectionState, unk_138) == 0x138);
static_assert(offsetof(SelectionState, unk_141) == 0x141);
static_assert(offsetof(SelectionState, unk_142) == 0x142);
static_assert(offsetof(SelectionState, unk_143) == 0x143);
static_assert(offsetof(SelectionState, unk_144) == 0x144);
static_assert(offsetof(SelectionState, nameText) == 0x145);
static_assert(offsetof(SelectionState, comparedNameText) == 0x152);
static_assert(offsetof(SelectionState, unk_15f) == 0x15f);
static_assert(offsetof(SelectionState, unk_190) == 0x190);
static_assert(offsetof(SelectionState, unk_191) == 0x191);

struct TitleResult { SelectionState* state; unsigned flags; };
static_assert(offsetof(TitleResult, flags) == 4);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
SelectionState* CurrentState() {
    return Global<SelectionState*>(NFS_AT(bss_0091CF90));
}
bool AlternativeSelection(unsigned flags) { return (flags & 0x48u) != 0; }

// The byte roles are not established beyond this publication sequence.
void PublishAlternativeState(SelectionState* initial) {
    initial->unk_191 = 0;
    CurrentState()->unk_142 = 1;
    CurrentState()->unk_143 = 1;
    CurrentState()->unk_15f = 1;
    auto* current = CurrentState();
    if (current->alternativeMode == 1) {
        current->unk_190 = 3;
        current = CurrentState();
    }
    current->unk_138 = 2;
}

using OptionChildAction = void NFS_THISCALL(void*);
OptionChildAction* ChildAction(void* child, unsigned slot) {
    // Each call reloads the child's table, including after action +0C.
    auto* const table = *static_cast<void* volatile*>(child);
    return *reinterpret_cast<OptionChildAction* volatile*>(
        static_cast<unsigned char*>(table) + slot);
}

using ModeCheck = unsigned char NFS_THISCALL(void*);
using ShortPrompt = void*(const char*, const char*, int, unsigned, ...);
using SelectionPrompt = void*(const char*, const char*, unsigned, unsigned,
                              unsigned, unsigned, const char*, ...);
using ResetPrompt = void*(const char*, const char*, unsigned, unsigned, unsigned,
                         unsigned, unsigned, unsigned, unsigned, const char*, ...);
const char* ModeDialogStyle() {
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

#define MODE_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define MODE_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"

// 7BA883..898: sample the replacement state while all three title words remain.
__attribute__((naked, noipa)) void PublishTitle(RaceModeScreen*, unsigned, TitleResult*) {
    asm volatile(
        MODE_PUSH("%%edi") ".cfi_offset 7,-8\n\t"
        "movl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "movl 16(%%esp), %%edi\n\tmovl 0x10(%%eax), %%ecx\n\t"
        MODE_PUSH("%%edx") MODE_PUSH("$0x42adb44c") MODE_PUSH("%%ecx")
        "call %P[publish]\n\tmovl " NFS_ASM_AT(bss_0091CF90, +0x0, 0x0091cf90) ", %%eax\n\t"
        "movl 0x12c(%%eax), %%ecx\n\t"
        "movl %%eax, (%%edi)\n\tmovl %%ecx, 4(%%edi)\n\t"
        MODE_ADD("12")
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [publish] "i"(&::nfs::frontend::language::SetObjectTextKey) : "memory");
}

// The localization key remains beneath the seven-word dialog packet (7BA962..989).
__attribute__((naked, noipa)) void* OpenSelectionDialog(const char*) {
    asm volatile(
        MODE_PUSH("%%edi") ".cfi_offset 7,-8\n\tmovl 8(%%esp), %%edi\n\t"
        MODE_PUSH("$0x59b40454") "call " NFS_ASM_LOCALIZATION_LOOKUP "\n\t"
        MODE_PUSH("%%eax") MODE_PUSH("$0x1fab5998") MODE_PUSH("$0x1fab5998")
        MODE_PUSH("$0x1a294dad") MODE_PUSH("$2")
        MODE_PUSH("$" NFS_ASM_AT(sharedZeroSentinel, +0x0, 0x00890978)) MODE_PUSH("%%edi")
        "call " NFS_ASM_CODE(5867888) "\n\t" MODE_ADD("32")
        "popl %%edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}

}  // namespace

struct RaceModeScreen::Lifetime {
    RaceModeScreen* volatile screen;
    void* record;
    volatile bool baseReady = false;
};
struct RaceModeScreen::Creation {
    const volatile unsigned* setupCell;
    void* volatile block = nullptr;
    void* volatile result = nullptr;
    volatile bool allocated = false;
};

void RaceModeScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (!state.baseReady) return;
    state.baseReady = false;
    // Own action 883960 uses option-menu cleanup, not the plain screen destructor.
    reinterpret_cast<UIWidgetMenu*>(state.screen)->Destroy();
}
void RaceModeScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    Construct_593920(screen, state.record);
    screen->table = NFS_AT(rdata_008B7FA0, 0xc);
    screen->refreshPending = 0;
    screen->repeatSelectionPrompt = 0;
    screen->selectionDialog = nullptr;
    screen->selectionLatched = 0;
    auto* const front = CurrentState();
    const unsigned index = front->mode;
    auto* const database = Global<::nfs::race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    state.baseReady = true;  // State 0 precedes RecordAt, after the database load.
    void* const entry = RecordAt_56dbe0(front, __builtin_bit_cast(int, index));
    const unsigned eventHash = *static_cast<volatile unsigned*>(entry);
    screen->race = database->FindByEventHash(eventHash);
    screen->openingPhase = 9;
    screen->Setup();
    state.baseReady = false;
}
RaceModeScreen* RaceModeScreen::InitializeArguments(
        RaceModeScreen* screen, const volatile unsigned* setupCell) {
    // 7BF6D9 holds the incoming record before the base call.
    Lifetime state{screen, reinterpret_cast<void*>(*setupCell)};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseBase, &state);
    return state.screen;
}

void RaceModeScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (!state.allocated) return;
    state.allocated = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RaceModeScreen::AllocateScreen(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = ::nfs::memory::runtime::Allocate(0x144);
    state.allocated = true;  // Native state 0 is armed even for a null answer.
    if (state.block != nullptr) {
        // Read the caller's actual word after allocation; the ctor gets its own word.
        void* const setup = reinterpret_cast<void*>(*state.setupCell);
        state.result = Construct_7bf6c0(state.block, setup);
    }
    state.allocated = false;
}
void* RaceModeScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseAllocation, &state);
    return state.result;
}

unsigned RaceModeScreen::TitleHash() {
    if (AlternativeSelection(CurrentState()->flags)) return 0x7dadee33u;
    switch (static_cast<unsigned>(race->RaceType())) {
        case 0: return 0xb80bfc8au;
        case 1: return 0xa6ed015du;
        case 2: return 0xec86e188u;
        case 3: return 0x0cc959b8u;
        case 4: return 0x141edfe1u;
        case 5: return 0xf2745852u;
        default: return 0;
    }
}

bool RaceModeScreen::AwaitSelection() {
    CodeAt<void NFS_THISCALL(void*)>(0x007a31d0u)(this);
    auto* const state = CurrentState();
    volatile unsigned answer = 0;
    state->selection = 6;
    if ((CurrentState()->flags & 0x40u) != 0) {
        selectionLatched = 1;
        return false;
    }
    if (selectionLatched != 0) return false;
    using AskFn = int NFS_THISCALL(void*, volatile unsigned*);
    if (CodeAt<AskFn>(0x007b4c50u)(this, &answer) == 0) {
        void* const dialog = selectionDialog;
        selectionLatched = 1;
        if (dialog != nullptr) ::nfs::frontend::OwnedDialogSession::Dismiss(dialog);
        auto* const target = CurrentState();
        const unsigned picked = CodeAt<unsigned(volatile unsigned*)>(0x00512e40u)(&answer);
        target->selection = picked;
        return false;
    }
    if (selectionDialog == nullptr) {
        const char* const package = packageName;
        selectionDialog = OpenSelectionDialog(package);
    }
    return true;
}

void RaceModeScreen::DispatchMode(unsigned mode) {
    switch (mode) {
        case 0: sweep51::Announce_7acad0(this); break;
        case 2: sweep51::Announce_7accb0(this); break;
        case 3: sweep51::Announce_7ace50(this); break;
        case 4: sweep51::Announce_7ad310(this); break;
        case 5: sweep51::Announce_7ad0f0(this); break;
        default: sweep51::Announce_7ac8b0(this); break;
    }
}
void RaceModeScreen::RefreshAlternativeChildren(int last, bool pairedActions) {
    for (int index = 2; index <= last; ++index) {
        void* const child = ItemAt_588280(this, static_cast<unsigned>(index));
        if (child == nullptr) continue;
        if (pairedActions) {
            ChildAction(child, 0x0c)(child);
            ChildAction(child, 0x20)(child);
        } else {
            ChildAction(child, 0x1c)(child);
        }
    }
}

// 7A3260: ECX is the established option-menu screen; no stack arguments.
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
RaceModeScreen::RefreshAlternativeOptions(RaceModeScreen* screen) {
    auto* const state = CurrentState();
    const unsigned flags = state->flags;
    if (!AlternativeSelection(flags)) return;

    int last = state->alternativeMode == 1 ? 6 : 5;
    const bool pairedActions = state->unk_141 != 0;
    if (pairedActions) {
        PublishAlternativeState(state);
    } else if ((flags & 8u) != 0) {
        last += 2;
    }
    screen->RefreshAlternativeChildren(last, pairedActions);
}

void RaceModeScreen::FinishOpening() {
    if (AlternativeSelection(CurrentState()->flags)) RefreshAlternativeOptions(this);
    CodeAt<void NFS_THISCALL(void*, int)>(0x005a5ea0u)(this, 0);
}
void RaceModeScreen::Setup() {
    const unsigned title = TitleHash();
    TitleResult selection;
    PublishTitle(this, title, &selection);
    const bool alternative = AlternativeSelection(selection.flags);
    const unsigned mode = alternative ? selection.state->alternativeMode : selection.state->mode;
    if (alternative && AwaitSelection()) return;
    DispatchMode(mode);
    FinishOpening();
}

void RaceModeScreen::CreateSelectedCustomRace() {
    auto* const source = race;
    auto* const database = Global<::nfs::race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    auto* const created = ::nfs::race::RaceDatabase::CreateCustomRace(database, source);
    ::nfs::race::CustomRace::SetCopsEnabled(
        reinterpret_cast<::nfs::race::CustomRace*>(created), 0u);
    auto* const currentSource = race;
    const unsigned type = static_cast<unsigned>(currentSource->RaceType());
    void* const record = RecordAt_56dbe0(CurrentState(), __builtin_bit_cast(int, type));
    // Preserve the existing volatile state read; the settings operation itself
    // does not consume the former incoming ECX receiver.
    (void)CurrentState();
    ::nfs::race::CustomRace::ApplySavedSettings(
        reinterpret_cast<::nfs::race::CustomRace*>(created),
        static_cast<const volatile ::nfs::race::CustomRaceSettings*>(record));
    if (CodeAt<ModeCheck>(0x00469120u)(CurrentState()) != 0)
        reinterpret_cast<::nfs::race::CustomRace*>(created)->SetOpponentCount(1);
    Global<::nfs::race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address())->SelectCurrentRace(created, 0);
    ::nfs::race::RaceDatabase::RetireCustomRace(
        Global<::nfs::race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address()), created);
}

bool RaceModeScreen::ValidateAlternativeName() {
    using Length = int(const char*);
    auto* const length = CodeAt<Length>(0x00460c50u);
    bool invalid = length(CurrentState()->nameText) < 3;
    if (!invalid) invalid = length(CurrentState()->nameText) > 12;
    // The validation-byte branch and Compare share this same state pointer.
    auto* const state = CurrentState();
    if (invalid && state->unk_144 == 1) {
        CodeAt<ShortPrompt>(0x00598700u)(packageName, ModeDialogStyle(), 1,
                                      0xd29a1a18u, 3, 12);
        return false;
    }
    if (str::Compare(state->comparedNameText, state->nameText) != 0 &&
        CurrentState()->unk_144 == 1) {
        CodeAt<ShortPrompt>(0x00598700u)(packageName, ModeDialogStyle(), 1,
                                      0xff99d845u);
        return false;
    }
    return true;
}

void RaceModeScreen::SwitchMessagePackage(unsigned package, volatile unsigned* cells) {
    // Native switch tails overwrite the four original public argument words.
    cells[3] = 0;
    cells[2] = 0;
    cells[1] = 0;
    cells[0] = package;
    auto* const controller = Global<ScreenPackageStack*>(NFS_AT(publishedFrontendController));
    static_cast<void>(controller->OpenBorrowed(ScreenPackageStack::OpenKind::Switch, {cells}));
}

void RaceModeScreen::AcceptRaceMode(volatile unsigned* cells) {
    auto* state = CurrentState();
    if (!AlternativeSelection(state->flags)) {
        CreateSelectedCustomRace();
        state = CurrentState();
    }
    const unsigned flags = state->flags;
    if (!AlternativeSelection(flags)) {
        const bool first = CodeAt<ModeCheck>(0x00469120u)(state) != 0;
        SwitchMessagePackage(first ? NFS_AT(rdata_0089FC14) : NFS_AT(rdata_0089D998), cells);
        return;
    }
    auto* const menu = static_cast<volatile UIWidgetMenu*>(reinterpret_cast<UIWidgetMenu*>(this));
    const unsigned nameIndex = nameEntryIndex;
    void* const firstChosen = menu->selectedItem;
    if (firstChosen == ItemAt_588280(this, nameIndex)) return;
    const unsigned otherIndex = otherTextEntryIndex;
    void* const secondChosen = menu->selectedItem;
    if (secondChosen == ItemAt_588280(this, otherIndex)) return;
    if (ValidateAlternativeName()) SwitchMessagePackage(NFS_AT(rdata_0089AE20), cells);
}

void RaceModeScreen::CompleteSelectionDialog() {
    void* const dialog = selectionDialog;
    if (dialog != nullptr) OwnedDialogSession::Dismiss(dialog);
    void* const table = *reinterpret_cast<void* volatile*>(this);
    selectionLatched = 1;
    auto* const action = *reinterpret_cast<OptionChildAction* volatile*>(
        static_cast<unsigned char*>(table) + 0x0c);
    action(this);
}

void RaceModeScreen::RepeatSelectionDialog() {
    void* const dialog = selectionDialog;
    if (dialog != nullptr) {
        OwnedDialogSession::Dismiss(dialog);
        selectionDialog = nullptr;
    }
    if (repeatSelectionPrompt != 0) {
        const char* const package = packageName;
        const char* const text = ::nfs::frontend::language::LookupText(0xf77b0d99u);
        selectionDialog = CodeAt<SelectionPrompt>(0x00598970u)(package, ModeDialogStyle(),
            1, 0x417b2601u, 0x1fab5998u, 0x1fab5998u, text);
        return;
    }
    ChildAction(this, 0x0c)(this);
}

void RaceModeScreen::RefreshChangedOption() {
    const unsigned flags = CurrentState()->flags;
    if ((flags & 8u) == 0 || (flags & 0x40u) != 0) return;
    auto* const menu = static_cast<volatile UIWidgetMenu*>(reinterpret_cast<UIWidgetMenu*>(this));
    if (menu->selectedItem == nullptr) return;
    void* const entry = ItemAt_588280(this, 1);
    if (menu->selectedItem == entry) RefreshAlternativeOptions(this);
}

void RaceModeScreen::AskToResetOptions() {
    const char* const package = packageName;
    const char* const text = ::nfs::frontend::language::LookupText(0x8aef5ae8u);
    CodeAt<ResetPrompt>(0x00598bb0u)(package, ModeDialogStyle(), 1,
        0x70e01038u, 0x417b25e4u, 0xd05fc3a3u, 0x34dc1bcfu, 0x34dc1bcfu, 1, text);
}

void RaceModeScreen::ResetModeOptions() {
    cFrontendDatabase::DefaultRaceSettings(reinterpret_cast<cFrontendDatabase*>(CurrentState()));
    if (AlternativeSelection(CurrentState()->flags)) {
        CodeAt<void NFS_THISCALL(void*)>(0x007a31d0u)(this);
        reinterpret_cast<UIWidgetMenu*>(this)->ResetSelection();
        refreshPending = 1;
    }
    using Count = int NFS_THISCALL(void*, int);
    using Node = void* NFS_THISCALL(void*, int);
    void* const list = reinterpret_cast<void*>(reinterpret_cast<unsigned>(this) + 0x2cu);
    auto* const count = CodeAt<Count>(0x0045d3a0u);
    if (count(list, 0) <= 0) return;
    unsigned index = 0;
    do {
        void* const node = CodeAt<Node>(0x0045d380u)(list, __builtin_bit_cast(int, index));
        void* const item = Opaque(node != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) - 4u) : nullptr);
        // Native still dispatches through a null item if RingNodeAt returned null.
        ChildAction(item, 0x0c)(item);
        ++index;
    } while (__builtin_bit_cast(int, index) < count(list, 0));
}

void RaceModeScreen::PublishEditedOption() {
    auto* const menu = static_cast<volatile UIWidgetMenu*>(reinterpret_cast<UIWidgetMenu*>(this));
    const unsigned nameIndex = nameEntryIndex;
    void* const chosen = menu->selectedItem;
    void* const nameEntry = ItemAt_588280(this, nameIndex);
    const unsigned otherIndex = otherTextEntryIndex;
    void* const otherEntry = ItemAt_588280(this, otherIndex);
    if (chosen == nameEntry) {
        char* const destination = CurrentState()->nameText;
        const char* const text = reinterpret_cast<const char*>(reinterpret_cast<unsigned>(chosen) + 0x4cu);
        CodeAt<void(char*, const char*, int)>(0x00460ca0u)(destination, text, 12);
        return;
    }
    if (chosen == otherEntry) {
        auto* const state = CurrentState();
        const char* const text = reinterpret_cast<const char*>(reinterpret_cast<unsigned>(chosen) + 0x4cu);
        CodeAt<void NFS_THISCALL(void*, const void*)>(0x007a1920u)(
            reinterpret_cast<void*>(reinterpret_cast<unsigned>(state) + 0x134u), text);
    }
}

void __attribute__((noipa, force_align_arg_pointer)) RaceModeScreen::HandleMessageArguments(
        RaceModeScreen* screen, volatile unsigned* cells) {
    // Native captures these public words in this order before the base callback.
    const unsigned third = cells[3];
    const unsigned first = cells[1];
    const unsigned message = cells[0];
    const unsigned second = cells[2];
    reinterpret_cast<UIWidgetMenu*>(screen)->HandleMessage(
        message, reinterpret_cast<void*>(first), second, third);
    switch (message) {
        case 0x406415e3u: screen->AcceptRaceMode(cells); return;
        case 0x1fab5998u: screen->CompleteSelectionDialog(); return;
        case 0x4ebed0a1u: screen->RepeatSelectionDialog(); return;
        case 0x911ab364u: screen->SwitchMessagePackage(NFS_AT(rdata_0089FC38), cells); return;
        case 0x9120409eu:
        case 0xb5971bf1u: screen->RefreshChangedOption(); return;
        case 0xc98356bau:
            if (screen->refreshPending != 0) {
                screen->refreshPending = 0;
                RefreshAlternativeOptions(screen);
            }
            return;
        case 0xc519bfc4u: screen->AskToResetOptions(); return;
        case 0xd05fc3a3u: screen->ResetModeOptions(); return;
        case 0xda5b8712u: screen->PublishEditedOption(); return;
        default: return;
    }
}

void NFS_THISCALL RaceModeScreen::HandleMessage(RaceModeScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" MODE_PUSH("%%eax") MODE_PUSH("%%ecx")
        "call %P[dispatch]\n\t" MODE_ADD("8") "ret $16"
        : : [dispatch] "i"(&RaceModeScreen::HandleMessageArguments) : "memory");
}

void NFS_THISCALL Setup_7ba7c0(void* self) {
    static_cast<RaceModeScreen*>(self)->Setup();
}
__attribute__((naked, noipa)) void* NFS_THISCALL Construct_7bf6c0(void*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t" MODE_PUSH("%%eax") MODE_PUSH("%%ecx")
        "call %P[initialize]\n\t" MODE_ADD("8") "ret $4"
        : : [initialize] "i"(&RaceModeScreen::InitializeArguments) : "memory");
}


namespace {

__attribute__((naked, noipa, no_icf))
void NFS_THISCALL DestroyRaceModeScreen(RaceModeScreen*) {
    asm volatile("movl %[table], (%%ecx)\n\tjmp %P[base]"
        : : [table] "i"(NFS_AT(rdata_008B7FA0, 0xc)),
            [base] "i"(&UIWidgetMenu::DestroyStorage) : "memory");
}

__attribute__((naked, noipa, no_icf))
RaceModeScreen* NFS_THISCALL DeleteRaceModeScreen(RaceModeScreen*, unsigned) {
    NFS_DELETE_AFTER_OWNED_DESTRUCTION(&DestroyRaceModeScreen, &memory::runtime::Release);
}

}  // namespace
}  // namespace nfs::frontend

namespace nfs::frontend {
void* RaceModeScreen::Create(void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t" MODE_PUSH("%%eax")
        "call %P[create]\n\t" MODE_ADD("4") "ret"
        : : [create] "i"(&CreateArguments) : "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007BA7C0, nfs::frontend::Setup_7ba7c0);
NFS_DIAGNOSTIC_CODE(0x007BA7C0, nfs::frontend::Setup_7ba7c0);
NFS_BIND_CODE(0x007BF6C0, nfs::frontend::Construct_7bf6c0);
NFS_DIAGNOSTIC_CODE(0x007BF6C0, nfs::frontend::Construct_7bf6c0);
NFS_BIND_CODE(0x00570BA0, nfs::frontend::RaceModeScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570BA0, nfs::frontend::RaceModeScreen::Create);

NFS_BIND_CODE(0x007a3260, nfs::frontend::RaceModeScreen::RefreshAlternativeOptions);
NFS_DIAGNOSTIC_CODE(0x007a3260, nfs::frontend::RaceModeScreen::RefreshAlternativeOptions);

NFS_BIND_CODE(0x007ab430, nfs::frontend::RaceModeScreen::HandleMessage);
NFS_DIAGNOSTIC_CODE(0x007ab430, nfs::frontend::RaceModeScreen::HandleMessage);

NFS_BIND_CODE(0x007bf780, nfs::frontend::DestroyRaceModeScreen);
NFS_DIAGNOSTIC_CODE(0x007bf780, nfs::frontend::DestroyRaceModeScreen);
NFS_BIND_CODE(0x007bf760, nfs::frontend::DeleteRaceModeScreen);
NFS_DIAGNOSTIC_CODE(0x007bf760, nfs::frontend::DeleteRaceModeScreen);
