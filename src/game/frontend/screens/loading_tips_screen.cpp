#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/init/build_identity.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/frontend/screens/loading_tips_screen.h"
#include "game/frontend/manager/manager.h"
#include "game/message/events/arena.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::str { unsigned Hash(const char* text); }
namespace nfs::audio {
void* NFS_THISCALL Construct_6253d0(void* event, void* payload, unsigned flag);
}
namespace nfs::frontend {
void ClearSubtree(void* node);
void SelectChildByKey_524920(const char* screen, const void* key,
                           const void* childKey, char alsoClear);
void* SelectByName(const char* name, const void* key);
unsigned char NFS_THISCALL NameMatches_516b90(void* engine, const char* name);
void* NFS_THISCALL Emit_516c90(void* engine, void* key, const char* name, int value);

namespace {
struct Lifetime {
    LoadingTipsScreen* screen;
    volatile unsigned* eventCell;
    volatile int stage = -1;
};
static_assert(offsetof(Lifetime, stage) == 8);

void* Engine() {
    return *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
}

// A referenced local forces a real frame for packets that survive calls.
#define TIPS_FRAME __attribute__((noipa, optimize("no-omit-frame-pointer")))
#define TIPS_CLOBBERS "eax", "ecx", "edx", "cc", "memory", \
    "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"

TIPS_FRAME void ClearLoadingPanel(const char* package) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl $0x06d91704\n\tpushl %%esi\n\tcall %P[select]\n\t"
        "pushl %%eax\n\tcall %P[clear]\n\taddl $12, %%esp"
        : : "S"(package), [select] "i"(&SelectByName),
            [clear] "i"(&ClearSubtree), [frame] "m"(frame)
        : TIPS_CLOBBERS);
}

TIPS_FRAME void BroadcastWidescreen(const char* package, void* engine) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl $0\n\tpushl %%esi\n\tpushl %[text]\n\t"
        "call %P[hash]\n\taddl $4, %%esp\n\tpushl %%eax\n\t"
        "movl %%edi, %%ecx\n\tcall %P[emit]"
        : : "S"(package), "D"(engine),
            [text] "i"(&::nfs::copy::raw::rdata_008A17E0[0]),
            [hash] "i"(&::nfs::str::Hash), [emit] "i"(&Emit_516c90),
            [frame] "m"(frame)
        : TIPS_CLOBBERS);
}

// The event credit ends while all three channel arguments are pending.
TIPS_FRAME void SetLoadingSound(Lifetime* state, unsigned enable) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl %[tag]\n\tpushl $0\n\tpushl %%edi\n\t"
        "movl $0, 8(%%esi)\n\tcall %P[channel]\n\taddl $12, %%esp"
        : : "S"(state), "D"(enable),
            [tag] "i"(&::nfs::copy::raw::rdata_008A0F90[0]),
            [channel] "i"(&::nfs::audio::SoundChannelFlags::Apply),
            [frame] "m"(frame)
        : TIPS_CLOBBERS);
}

TIPS_FRAME unsigned char MatchTipsWithBaseCredit(Lifetime* state, void* engine) {
    volatile unsigned frame = 0;
    unsigned result;
    asm volatile(
        "movl %%edi, %%ecx\n\tpushl %[name]\n\tmovl $0, 8(%%esi)\n\t"
        "call %P[match]"
        : "=a"(result)
        : "S"(state), "D"(engine),
          [name] "i"(&::nfs::copy::raw::rdata_0089F814[0]),
          [match] "i"(&NameMatches_516b90), [frame] "m"(frame)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(result);
}

// The EH thunk supplies a size word even though Account consumes only the
// event pointer. It samples the possibly overwritten cell after pushing size.
TIPS_FRAME void AccountEvent(volatile unsigned* eventCell) {
    volatile unsigned frame = 0;
    asm volatile(
        "pushl $16\n\tpushl (%%esi)\n\tcall %P[account]\n\taddl $8, %%esp"
        : : "S"(eventCell), [account] "i"(&::nfs::message::EventArena::Account),
            [frame] "m"(frame)
        : TIPS_CLOBBERS);
}
#undef TIPS_CLOBBERS
#undef TIPS_FRAME

void ReleaseRemaining(void* payload);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1)
        AccountEvent(state.eventCell);
    else if (stage == 0)
        state.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0) {
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, &state);
        ReleaseRemaining(&state);
    }
}
void PostSoundEvent(Lifetime& state, unsigned enable) {
    void* const event = message::EventArena::Allocate(16);
    *state.eventCell = reinterpret_cast<unsigned>(event);
    state.stage = 1;
    if (event != nullptr)
        audio::Construct_6253d0(event, reinterpret_cast<void*>(0xau), enable);
    SetLoadingSound(&state, enable);
}
__attribute__((noipa)) LoadingTipsScreen* ConstructBorrowed(
        LoadingTipsScreen* screen, volatile unsigned* setupCell) {
    return screen->Initialize(*setupCell);
}
}  // namespace

LoadingTipsScreen* LoadingTipsScreen::Initialize(volatile unsigned& setupCell) {
    Lifetime state{this, &setupCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile LoadingTipsScreen*>(screen);
        screen->base.Initialize(reinterpret_cast<void*>(*state.eventCell));
        state.stage = 0;
        fields->base.table = NFS_AT(rdata_008A0F98);
        const auto* const manager = static_cast<volatile FEManager*>(FEManager::Current());
        if (manager->unk_24 != 0 && init::BuildIdentity::ShowLanguageSelection()) {
            SelectChildByKey_524920(fields->base.packageName,
                reinterpret_cast<const void*>(0xcf281d29u),
                reinterpret_cast<const void*>(0x5d7c6a21u), 1);
        }
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_00988E1D)) = 1;
        ClearLoadingPanel(fields->base.packageName);
        if (widescreen::UseRetailWidescreenAssets()) {
            const char* const package = fields->base.packageName;
            void* const engine = Engine();
            BroadcastWidescreen(package, engine);
        }
        PostSoundEvent(state, 1);
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}

void LoadingTipsScreen::Destroy() {
    volatile unsigned eventCell;
    Lifetime state{this, &eventCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const fields = static_cast<volatile LoadingTipsScreen*>(state.screen);
        fields->base.table = NFS_AT(rdata_008A0F98);
        if (MatchTipsWithBaseCredit(&state, Engine()) != 0)
            ::nfs::frontend::ScreenPackageStack::Pop(Engine(), 1);
        PostSoundEvent(state, 0);
        state.stage = -1;
        state.screen->base.Destroy();
    }, ReleaseRemaining, &state);
}

LoadingTipsScreen* NFS_THISCALL LoadingTipsScreen::DestroyAndReturn(
        LoadingTipsScreen* screen, unsigned) {
    screen->Destroy();
    return screen;
}

__attribute__((naked, noipa)) LoadingTipsScreen* NFS_THISCALL
ConstructLoadingTipsScreen(LoadingTipsScreen*, void*) {
    asm volatile(
        "leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [entry] "i"(&ConstructBorrowed) : "memory");
}
void NFS_THISCALL DestroyLoadingTipsScreen(LoadingTipsScreen* screen) {
    screen->Destroy();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0058ef50, nfs::frontend::ConstructLoadingTipsScreen);
NFS_DIAGNOSTIC_CODE(0x0058ef50, nfs::frontend::ConstructLoadingTipsScreen);
NFS_BIND_CODE(0x0057e050, nfs::frontend::DestroyLoadingTipsScreen);
NFS_DIAGNOSTIC_CODE(0x0057e050, nfs::frontend::DestroyLoadingTipsScreen);
NFS_BIND_CODE(0x0058f050, nfs::frontend::LoadingTipsScreen::DestroyAndReturn);
NFS_DIAGNOSTIC_CODE(0x0058f050, nfs::frontend::LoadingTipsScreen::DestroyAndReturn);
