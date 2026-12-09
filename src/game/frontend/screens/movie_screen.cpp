#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/memory/runtime_memory.h"
#include "game/text/game_language.h"
#include "game/frontend/screens/movie_screen.h"
#include "game/frontend/manager/manager.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::str { char* CopyN(char*, const char*, unsigned); }
namespace nfs::frontend {
void NFS_THISCALL MarkTutorial_517b30(void*, const char*);
void NFS_THISCALL Clear_526050(void*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
volatile FEManager* Manager() {
    return *reinterpret_cast<FEManager* volatile*>(NFS_AT(bss_0091CAE0));
}
void* Engine() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}
const char* MovieName() { return reinterpret_cast<const char*>(NFS_AT(data_008F3750)); }
void NotifyGarage(void* garage, unsigned message) {
    using Notify = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);
    void* const table = Field<void*>(garage, 0);
    auto* const notify = Field<Notify*>(table, 4);
    notify(garage, message, 0, 0, 0);
}

#define MOVIE_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define MOVIE_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"

// 54EE3C..5A: the fresh object flags are read with CopyN's three words
// still pending. The object is held across the copy callback.
__attribute__((naked, noipa)) void CopyCaption(void*) {
    asm volatile(
        MOVIE_PUSH("%%esi") ".cfi_offset 6,-8\n\t"
        "movl 8(%%esp), %%esi\n\tmovl 0x24(%%esi), %%eax\n\t"
        MOVIE_PUSH("$0x100") MOVIE_PUSH("$" NFS_ASM_AT(data_008F3750, +0x0, 0x008f3750)) MOVIE_PUSH("%%eax")
        "call %P[copy]\n\tmovl 0x1c(%%esi), %%eax\n\t" MOVIE_ADD("12")
        "orl $0x400000, %%eax\n\tmovl %%eax, 0x1c(%%esi)\n\t"
        "popl %%esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [copy] "i"(&nfs::str::CopyN) : "memory");
}
}  // namespace

struct FEAnyMovieScreen::Lifetime {
    FEAnyMovieScreen* volatile screen;
    volatile unsigned* setupCell;
    volatile int stage = -1;
};
struct FEAnyMovieScreen::Creation {
    const volatile unsigned* setupCell;
    FEAnyMovieScreen* volatile block = nullptr;
    FEAnyMovieScreen* result = nullptr;
    volatile bool armed = false;
};

void FEAnyMovieScreen::ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 2) {
        // Action8706A3 reloads the overwritten incoming setup cell.
        CodeAt<void(void*, unsigned)>(0x00627420u)(
            reinterpret_cast<void*>(*state.setupCell), 0xc);
    } else if (stage == 1) {
        Clear_526050(&state.screen->subtitles);
    } else if (stage == 0) {
        state.screen->base.Destroy();
    }
}
void FEAnyMovieScreen::ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}

void FEAnyMovieScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile FEAnyMovieScreen*>(screen);
    // Only this first read is the setup value passed to the base.
    screen->base.Initialize(reinterpret_cast<void*>(*state.setupCell));
    fields->base.table = NFS_AT(rdata_0089E3C4);
    fields->subtitles.field_0 = 0;
    fields->subtitles.field_4 = nullptr;
    fields->subtitles.field_8 = nullptr;
    fields->subtitles.field_c = nullptr;
    fields->subtitles.field_10 = nullptr;
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB1C)) = &screen->subtitles;
    state.stage = 0;
    fields->subtitles.field_14 = 0;
    fields->subtitles.field_18 = 0;
    Field<unsigned char>(&screen->subtitles, 0x1d) = 0;
    fields->garageNotified = 0;
    fields->savedControllerPrompts = Manager()->allowControllerPromptsDuringSimulation;
    Manager()->allowControllerPromptsDuringSimulation = 0;
    const char* const packageName = fields->base.packageName;
    state.stage = 1;
    if (packageName != nullptr) {
        void* const package = ScreenPackageStack::FindCurrentPackage(packageName);
        if (package != nullptr) {
            void* const object = static_cast<FEPackage*>(package)->FindObjectByHash(0x0348ff9fu);
            if (object != nullptr) CopyCaption(object);
        }
    }
    // Native holds this package across MarkTutorial and the language lookup.
    const char* const heldPackage = fields->base.packageName;
    MarkTutorial_517b30(&screen->subtitles, MovieName());
    if (::nfs::text::GameLanguage::Current() != 0 || fields->subtitles.field_1c != 0)
        screen->subtitles.Load(MovieName(), heldPackage);
    CodeAt<void()>(0x00569cc0u)();
    void* const event = CodeAt<void*(unsigned)>(0x00627400u)(0xc);
    *state.setupCell = reinterpret_cast<unsigned>(event);
    state.stage = 2;
    if (event != nullptr)
        CodeAt<void* NFS_THISCALL(void*, unsigned)>(0x00621e80u)(event, 0x014035fbu);
    state.stage = 1;
    void* const garage = CodeAt<void*()>(0x007a1fa0u)();
    if (garage != nullptr && Field<unsigned>(garage, 0x6c) == 0) {
        NotifyGarage(garage, 0x0ad4bbdcu);
        fields->garageNotified = 1;
    }
    state.stage = -1;
}
FEAnyMovieScreen* FEAnyMovieScreen::InitializeArguments(
        FEAnyMovieScreen* screen, volatile unsigned* setupCell) {
    Lifetime state{screen, setupCell};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseRemaining, &state);
    return state.screen;
}
FEAnyMovieScreen* NFS_THISCALL FEAnyMovieScreen::Initialize(void*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\t" MOVIE_PUSH("%%eax") MOVIE_PUSH("%%ecx")
        "call %P[entry]\n\t" MOVIE_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}

void FEAnyMovieScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile FEAnyMovieScreen*>(screen);
    fields->base.table = NFS_AT(rdata_0089E3C4);
    const unsigned char notified = fields->garageNotified;
    state.stage = 1;
    if (notified != 0) {
        void* const garage = CodeAt<void*()>(0x007a1fa0u)();
        if (garage != nullptr) NotifyGarage(garage, 0x18883f75u);
    }
    FEManager::RefreshMusicButton();
    const unsigned char prompts = fields->savedControllerPrompts;
    Manager()->allowControllerPromptsDuringSimulation = prompts;
    void* const buffer = fields->subtitles.field_4;
    // The normal buffer release has already consumed the subtitle credit.
    state.stage = 0;
    if (buffer != nullptr) {
        CodeAt<void(void*)>(0x004655f0u)(buffer);
        fields->subtitles.field_4 = nullptr;
    }
    *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CB1C)) = nullptr;
    state.stage = -1;
    screen->base.Destroy();
}
void NFS_THISCALL FEAnyMovieScreen::Destroy(FEAnyMovieScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseRemaining, &state);
}

void FEAnyMovieScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void FEAnyMovieScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = static_cast<FEAnyMovieScreen*>(::nfs::memory::runtime::Allocate(0x50));
    FEAnyMovieScreen* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        // Initialize borrows its own outgoing cell, not the factory input cell.
        const unsigned setup = *state.setupCell;
        state.result = Initialize(block, reinterpret_cast<void*>(setup));
    }
    state.armed = false;
}
FEAnyMovieScreen* FEAnyMovieScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
FEAnyMovieScreen* FEAnyMovieScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" MOVIE_PUSH("%%eax")
        "call %P[entry]\n\t" MOVIE_ADD("4") "ret"
        : : [entry] "i"(&CreateArguments) : "memory");
}
FEAnyMovieScreen* FEAnyMovieScreen::DeleteArguments(
        FEAnyMovieScreen* screen, const volatile unsigned char* flagsCell) {
    FEAnyMovieScreen* volatile heldScreen = screen;
    Destroy(heldScreen);
    if ((*flagsCell & 1u) != 0) CodeAt<void(void*)>(0x00652b00u)(heldScreen);
    return heldScreen;
}
FEAnyMovieScreen* NFS_THISCALL FEAnyMovieScreen::Delete(FEAnyMovieScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" MOVIE_PUSH("%%eax") MOVIE_PUSH("%%ecx")
        "call %P[entry]\n\t" MOVIE_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

unsigned FEAnyMovieScreen::ShowMoviePackage() {
    const char* const package = widescreen::UseRetailWidescreenAssets()
        ? reinterpret_cast<const char*>(NFS_AT(rdata_00897318))
        : reinterpret_cast<const char*>(NFS_AT(rdata_0089732C));
    // Launch's public void signature does not interpret the raw Show result.
    return ::nfs::frontend::ScreenPackageStack::SwitchAs<unsigned NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned)>(
        Engine(), package, 0, 0, 0);
}
void FEAnyMovieScreen::LaunchMovie(const char*, const char*) {
    // The second name is the actual incoming word, read after the first copy.
    // Both three-word packets remain live until the single native cleanup.
    asm volatile(
        "movl 4(%%esp), %%eax\n\t"
        MOVIE_PUSH("$0x40") MOVIE_PUSH("%%eax") MOVIE_PUSH("$" NFS_ASM_AT(bss_0091C270, +0x0, 0x0091c270))
        "call %P[copy]\n\tmovl 20(%%esp), %%ecx\n\t"
        MOVIE_PUSH("$0x40") MOVIE_PUSH("%%ecx") MOVIE_PUSH("$" NFS_ASM_AT(data_008F3750, +0x0, 0x008f3750))
        "call %P[copy]\n\t" MOVIE_ADD("24") "jmp %P[show]"
        : : [copy] "i"(&nfs::str::CopyN), [show] "i"(&ShowMoviePackage) : "memory");
}
void FEAnyMovieScreen::PrepareSafehouseIntro() {
    asm volatile(
        MOVIE_PUSH("$0x40") MOVIE_PUSH("$" NFS_ASM_AT(rdata_0089CC40, +0x0, 0x0089cc40))
        MOVIE_PUSH("$" NFS_ASM_AT(data_008F3750, +0x0, 0x008f3750)) "call %P[copy]\n\t"
        MOVIE_PUSH("$0x40") MOVIE_PUSH("$" NFS_ASM_AT(rdata_0089AFA4, +0x0, 0x0089afa4))
        MOVIE_PUSH("$" NFS_ASM_AT(bss_0091C270, +0x0, 0x0091c270)) "call %P[copy]\n\t"
        MOVIE_ADD("24") "ret" : : [copy] "i"(&nfs::str::CopyN) : "memory");
}

#undef MOVIE_ADD
#undef MOVIE_PUSH

__attribute__((naked, noipa)) void* NFS_THISCALL Construct_54eda0(void*, void*) {
    asm volatile("jmp %P0" : : "i"(&FEAnyMovieScreen::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Destroy_542890(void*) {
    asm volatile("jmp %P0" : : "i"(&FEAnyMovieScreen::Destroy) : "memory");
}
__attribute__((naked, noipa)) void PlaySafehouseIntroMovie_525d20() {
    asm volatile("jmp %P0" : : "i"(&FEAnyMovieScreen::PrepareSafehouseIntro) : "memory");
}
}  // namespace nfs::frontend

namespace nfs::sweep52 {
__attribute__((naked, noipa)) void FEAnyMovieScreen_LaunchMovie(const char*, const char*) {
    asm volatile("jmp %P0" : : "i"(&nfs::frontend::FEAnyMovieScreen::LaunchMovie) : "memory");
}
}
NFS_BIND_CODE(0x0054eda0, nfs::frontend::Construct_54eda0);
NFS_DIAGNOSTIC_CODE(0x0054eda0, nfs::frontend::Construct_54eda0);
NFS_BIND_CODE(0x00542890, nfs::frontend::Destroy_542890);
NFS_DIAGNOSTIC_CODE(0x00542890, nfs::frontend::Destroy_542890);
NFS_BIND_CODE(0x00525cd0, nfs::sweep52::FEAnyMovieScreen_LaunchMovie);
NFS_DIAGNOSTIC_CODE(0x00525cd0, nfs::sweep52::FEAnyMovieScreen_LaunchMovie);
NFS_BIND_CODE(0x00525d20, nfs::frontend::PlaySafehouseIntroMovie_525d20);
NFS_DIAGNOSTIC_CODE(0x00525d20, nfs::frontend::PlaySafehouseIntroMovie_525d20);
NFS_BIND_CODE(0x0054eef0, nfs::frontend::FEAnyMovieScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0054eef0, nfs::frontend::FEAnyMovieScreen::Delete);
NFS_BIND_CODE(0x0054ef10, nfs::frontend::FEAnyMovieScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054ef10, nfs::frontend::FEAnyMovieScreen::Create);
