#include "core/original_data/shared/online_mixed_operands.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/language/package_text.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/widgets/option_scroll_screen.h"
#include "game/frontend/widgets/option_rows.h"

#include "core/fill.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void MarkSubtree(void*);
void NFS_THISCALL BuildScrollEntries_55c450(void*);
void NFS_THISCALL Refill_554ad0(void*);
void SelectAttachedByKey_515e90(const char*, const void*);
void* NFS_THISCALL ConstructSliderRow_592170(void*, const char*, const char*, const char*, unsigned char, unsigned char, unsigned char, unsigned char);
void NFS_THISCALL Destroy_52c450(void*);
}
namespace nfs::str { unsigned HashUpperUnsigned(const char*); }
namespace nfs::sweep13 {
void* GetSingleton_79bac0();
void* NFS_THISCALL SetCallbacks_790970(void*, void*, void*);
}

namespace nfs::frontend {
namespace {
using SetText = int(const char*, unsigned, const char*, ...);
using Text = unsigned(unsigned);
using Publish = void NFS_THISCALL(void*, unsigned, unsigned);

// Borrowed profile prefix at the live 0091cf90 caller cell.
struct __attribute__((may_alias)) OptionProfile {
    unsigned char unk_00[0x12c];
    unsigned flags;
    unsigned char unk_130[0x34];
    unsigned rowCount;
    unsigned char unk_168[4];
    unsigned char restoreSelection;
    unsigned char unk_16d[8];
    unsigned char inputMode;
};
static_assert(offsetof(OptionProfile, flags) == 0x12c);
static_assert(offsetof(OptionProfile, rowCount) == 0x164);
static_assert(offsetof(OptionProfile, restoreSelection) == 0x16c);
static_assert(offsetof(OptionProfile, inputMode) == 0x175);
volatile OptionProfile* Profile() {
    return *reinterpret_cast<OptionProfile* volatile*>(NFS_AT(bss_0091CF90));
}
const char* ImageText(unsigned address) { return reinterpret_cast<const char*>(address); }
}

void* OptionScrollScreen::FindWidget(unsigned key) {
    const char* name = static_cast<volatile BaseScreen*>(&base)->packageName;
    if (name == nullptr) return nullptr;
    void* owner = ScreenPackageStack::FindCurrentPackage(name);
    return owner != nullptr ? static_cast<FEPackage*>(owner)->FindObjectByHash(key) : nullptr;
}

void* OptionScrollScreen::FindWidget(const char* name) {
    // The screen cell is read before hashing, as at 00561863.
    const char* screen = static_cast<volatile BaseScreen*>(&base)->packageName;
    unsigned key = str::HashUpperUnsigned(name);
    if (screen == nullptr) return nullptr;
    void* owner = ScreenPackageStack::FindCurrentPackage(screen);
    return owner != nullptr ? static_cast<FEPackage*>(owner)->FindObjectByHash(key) : nullptr;
}

struct OptionScrollScreen::Construction {
    OptionScrollScreen* owner;
    void* setup;
    volatile int stage;
};

void OptionScrollScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) Destroy_52c450(&state.owner->optionButtons);
    else if (stage == 1) Destroy_52c450(&state.owner->scrollRegion);
    else state.owner->base.Destroy();
}

void OptionScrollScreen::Unwind(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.stage >= 0) platform::RunWithRuntimeCleanup(ReleaseStage, Unwind, payload);
}

void OptionScrollScreen::Construct(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* owner = state.owner;
    owner->base.Initialize(state.setup);
    const char* screen = static_cast<volatile BaseScreen*>(&owner->base)->packageName;
    state.stage = 0;
    static_cast<volatile BaseScreen*>(&owner->base)->table = NFS_AT(rdata_0089DCAC, 4);
    ConstructSliderRow_592170(&owner->scrollRegion, screen,
        ImageText(NFS_AT(rdata_0089EE24)), ImageText(NFS_AT(rdata_0089E490)), 1, 0, 0, 1);
    screen = static_cast<volatile BaseScreen*>(&owner->base)->packageName;
    state.stage = 1;
    ConstructSliderRow_592170(&owner->optionButtons, screen,
        ImageText(NFS_AT(rdata_0089F124)), ImageText(NFS_AT(sharedZeroSentinel)), 0, 0, 0, 1);
    // FuncInfo 008d30e4: states 2 -> 1 -> 0 -> -1, actions at 00871173,
    // 00871168, 00871160. The scrollbar has no independent unwind action.
    state.stage = 2;
    owner->InitializeState();
    owner->ConnectSettings();
    owner->BindWidgets();
    owner->FinishConstruction();
    state.stage = -1;
}

void OptionScrollScreen::Initialize(void* setup) {
    Construction state{this, setup, -1};
    platform::RunWithRuntimeCleanup(Construct, Unwind, &state);
}

void OptionScrollScreen::InitializeState() {
    auto* fields = static_cast<volatile OptionScrollScreen*>(this);
    const char* screen = static_cast<volatile BaseScreen*>(&base)->packageName;
    fields->field_194 = 1;
    fields->field_195 = 0;
    fields->field_198 = 0;
    fields->field_19c = nullptr;
    fields->field_1a4 = 0;
    fields->field_1a8 = Profile()->inputMode;
    fields->field_1aa = 0;
    fields->field_1ab = 0;
    fields->transientFlag = 0;
    FillBytes(&field_1c4, 1, 5);
    ZeroWordsBlock(reinterpret_cast<unsigned*>(&smallButton0), 12);
    scrollbar.Initialize(const_cast<char*>(screen), ImageText(NFS_AT(rdata_0089E960)), 1, 0, 0);
    fields->field_258 = 0;
    fields->field_25c = 0;
    fields->field_260 = 0;
    fields->field_264 = 3;
    fields->field_268 = 6;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_0091CA74)) = 0;
}

void OptionScrollScreen::ConnectSettings() {
    auto* fields = static_cast<volatile OptionScrollScreen*>(this);
    if ((Profile()->flags & 0x40u) != 0) {
        ::nfs::frontend::FormatPackageText(static_cast<volatile BaseScreen*>(&base)->packageName,
            0x42adb44cu, ImageText(CodeAt<Text>(0x0056bc60u)(0xe50258b1u)));
    }
    fields->field_268 = Profile()->rowCount;
    sweep13::SetCallbacks_790970(sweep13::GetSingleton_79bac0(), CodeAddress<void*>(0x00513100u), this);
    void* node = FindWidget(0x9321399cu);
    if (node != nullptr) {
        auto* entry = static_cast<OptionWidgetEntry*>(static_cast<::nfs::frontend::FEObject*>(node)->FindScript(reinterpret_cast<const void*>(0x001b20c4u)));
        if (entry != nullptr) {
            static_cast<::nfs::frontend::FEObject*>(node)->MakeScriptCurrent(entry, 0);
            static_cast<volatile OptionWidgetEntry*>(entry)->elapsed = 0;
        }
    }
    SelectAttachedByKey_515e90(static_cast<volatile BaseScreen*>(&base)->packageName, reinterpret_cast<const void*>(0x626eb826u));
    fields->field_d4 = 0x0c407210u;
    fields->field_d8 = 1;
    ::nfs::frontend::FormatPackageText(static_cast<volatile BaseScreen*>(&base)->packageName, 0x04059a9cu, ImageText(NFS_AT(zeroDigitToken)));
    ::nfs::frontend::FormatPackageText(static_cast<volatile BaseScreen*>(&base)->packageName, 0x154d771cu, ImageText(NFS_AT(zeroDigitToken)));
    fields->field_1a9 = Profile()->restoreSelection;
    Profile()->restoreSelection = 0;
    BuildScrollEntries_55c450(this);
}

void OptionScrollScreen::BindWidgets() {
    auto* fields = static_cast<volatile OptionScrollScreen*>(this);
    fields->smallButton0 = FindWidget(ImageText(NFS_AT(rdata_0089F108)));
    fields->field_1d0 = FindWidget(ImageText(NFS_AT(rdata_0089F0EC)));
    fields->field_1d4 = FindWidget(ImageText(NFS_AT(rdata_0089F0D0)));
    fields->field_1d8 = FindWidget(ImageText(NFS_AT(rdata_0089F0B4)));
    fields->field_1dc = FindWidget(0x626eb826u);
    fields->field_1e0 = FindWidget(0xd4d9d042u);
    fields->field_1e4 = FindWidget(0x14b76941u);
    fields->field_1e8 = FindWidget(0x68cf7b18u);
    void* held = FindWidget(0x444969fdu);
    fields->field_1f4 = held != nullptr && static_cast<volatile OptionWidget*>(held)->kind == 1 ? held : nullptr;
    held = FindWidget(0x444969feu);
    fields->field_1f8 = held != nullptr && static_cast<volatile OptionWidget*>(held)->kind == 1 ? held : nullptr;
    fields->field_1a4 = 1;
    RetargetPane();
    MarkSubtree(FindWidget(0x444969fdu));
    MarkSubtree(FindWidget(0x444969feu));
    MarkSubtree(FindWidget(0x3fbb7a4eu));
    MarkSubtree(FindWidget(0x688a1551u));
    if ((Profile()->flags & 0x40u) != 0) MarkSubtree(FindWidget(0x1e617415u));
}

void OptionScrollScreen::FinishConstruction() {
    Refill_554ad0(this);
    ZeroWordsBlock(counters, 5);
    CodeAt<Publish>(0x0079c7d0u)(sweep13::GetSingleton_79bac0(), 0,
        static_cast<volatile OptionScrollScreen*>(this)->field_1c4);
}

void* NFS_THISCALL ConstructOptionScrollScreen_5615f0(void* self, void* first) {
    static_cast<OptionScrollScreen*>(self)->Initialize(first);
    return self;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005615f0, nfs::frontend::ConstructOptionScrollScreen_5615f0);
NFS_DIAGNOSTIC_CODE(0x005615f0, nfs::frontend::ConstructOptionScrollScreen_5615f0);
