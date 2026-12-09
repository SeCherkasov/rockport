#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/screens/online_player_options_screen.h"
#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/slider_row_list.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str {
unsigned HashFormatted(const char* format, ...);
}
namespace nfs::frontend {
void NFS_THISCALL CloseDialog_53f560(void*, unsigned char);
void NFS_THISCALL BuildOptionRows_5577d0(void*);
void* SingletonAt9b4c08();
int Printf_5252d0(void*, unsigned, const char*, ...);

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template <class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
BaseScreen& Base(OnlinePlayerOptionsScreen* screen) {
    return *reinterpret_cast<BaseScreen*>(screen);
}
SliderRowList& OptionList(OnlinePlayerOptionsScreen* screen) {
    return *reinterpret_cast<SliderRowList*>(reinterpret_cast<unsigned char*>(screen) + 0x34);
}

// HashFormatted receives the retained format/name words as physical tail cells.
// Its return becomes Printf's hash; any writes to those cells remain visible.
void __attribute__((naked, noipa)) PublishPlayerName(void*) {
    asm volatile(
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3, -8\n\t"
        "movl 8(%%esp), %%ebx\n\t"
        "pushl $%c0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $%c1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $%c2\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P3\n\t"
        "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P4\n\t"
        "addl $16, %%esp\n\t.cfi_adjust_cfa_offset -16\n\t"
        "popl %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        : : "i"(NFS_AT(bss_0091C39C)), "i"(NFS_AT(singleStringFormat)),
            "i"(NFS_AT(rdata_0089F008)), "i"(&::nfs::str::HashFormatted),
            "i"(&Printf_5252d0));
}
}  // namespace

struct OnlinePlayerOptionsScreen::Lifetime {
    OnlinePlayerOptionsScreen* self;
    void* setup;
    volatile int stage;
};

void OnlinePlayerOptionsScreen::ReleaseLifetimeStage(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int stage = lifetime.stage;
    lifetime.stage = stage - 1;
    if (stage == 1) {
        OptionList(lifetime.self).Destroy();
    } else {
        Base(lifetime.self).Destroy();
    }
}

void OnlinePlayerOptionsScreen::UnwindLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    // A throwing member cleanup still leaves the base credit armed.
    while (lifetime.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseLifetimeStage, UnwindLifetime, payload);
    }
}

void OnlinePlayerOptionsScreen::ConstructLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const screen = lifetime.self;
    Base(screen).Initialize(lifetime.setup);
    lifetime.stage = 0;
    const auto* package = static_cast<const char*>(Field<Pointer>(screen, 0x10));
    Field<Word>(screen, 0) = NFS_AT(rdata_0089E914, 0x10);
    Field<Word>(screen, 0x2c) = 0;
    Field<unsigned char>(screen, 0x30) = 0;
    OptionList(screen).Initialize(package, nullptr, nullptr, 1, 1, 0, 0);
    lifetime.stage = 1;
    screen->InitializeOptionState();
    BuildOptionRows_5577d0(screen);
    void* const target = Field<Pointer>(screen, 0x10);
    PublishPlayerName(target);
    OptionList(screen).RefreshLayout(1);
    Field<unsigned char>(screen, 0xe0) = 1;
    lifetime.stage = -1;
}

void OnlinePlayerOptionsScreen::InitializeOptionState() {
    Field<unsigned char>(this, 0xe8) = 0;
    Field<Word>(this, 0xec) = 0;
    Field<unsigned char>(this, 0xf4) = 0;
    Field<unsigned char>(this, 0xf5) = 0;
    Field<unsigned char>(this, 0xf6) = 0;
    Field<unsigned char>(this, 0xf7) = 0;
    Field<unsigned char>(this, 0xf8) = 0;
    Field<unsigned char>(this, 0xf9) = 0;
    Field<unsigned char>(this, 0xfa) = 0;
    Field<Pointer>(this, 0xf0) = Field<Pointer>(SingletonAt9b4c08(), 0xf8);
}

OnlinePlayerOptionsScreen* OnlinePlayerOptionsScreen::InitializeBody(
    OnlinePlayerOptionsScreen* screen, void* setup) {
    Lifetime lifetime{screen, setup, -1};
    platform::RunWithRuntimeCleanup(ConstructLifetime, UnwindLifetime, &lifetime);
    return screen;
}

void OnlinePlayerOptionsScreen::DestroyLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    auto* const screen = lifetime.self;
    Field<Word>(screen, 0) = NFS_AT(rdata_0089E914, 0x10);
    lifetime.stage = 1;
    Field<unsigned char>(screen, 0xf6) = 1;
    CloseDialog_53f560(screen, 1);
    lifetime.stage = 0;
    OptionList(screen).Destroy();
    lifetime.stage = -1;
    Base(screen).Destroy();
}

void OnlinePlayerOptionsScreen::Destroy() {
    Lifetime lifetime{this, nullptr, -1};
    platform::RunWithRuntimeCleanup(DestroyLifetime, UnwindLifetime, &lifetime);
}
}  // namespace nfs::frontend
