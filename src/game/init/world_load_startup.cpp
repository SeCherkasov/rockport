#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/frontend/loading/package_names.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/race/session/session_race_settings.h"
#include "game/world/legacy/simple_model_animation_axes.h"
#include "game/math/original_data/objects.h"
#include "game/world/scenery/scenery_group_registry.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/init/world_load_startup.h"
#include "game/init/world_load_names.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/audio/effects/world_audio_update_gate.h"

#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/game_load_completion.h"
#include "game/memory/runtime_memory.h"
#include "game/render/lighting/sun_resources.h"
#include "game/runtime/flow/manager.h"
#include "game/runtime/original_data/objects.h"
#include "game/sim/world.h"
#include "game/world/collision/world_connection_server.h"
#include "game/world/world.h"
#include "platform/runtime_cleanup.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned char NFS_THISCALL NameMatches_516b90(void*, const char*);
}
namespace nfs::render {
void FixUpTables_4facb0();
unsigned NFS_THISCALL ResetSixSubobjects(void*);
}
namespace nfs::audio {
void SoundConn_InitServices();
void NFS_THISCALL EAXSound_StartSND11(void*);
}
namespace nfs::race {
unsigned NFS_THISCALL Pending_735620(void*);
void NFS_THISCALL ResetKindThree_7357f0(void*);
}

namespace nfs::init {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

#define STARTUP_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define STARTUP_FRAME \
    const volatile unsigned anchor = 0

void* Session() { return reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)); }
bool IsOnline() {
    return static_cast<unsigned char>(race::Pending_735620(Session())) != 0;
}
volatile unsigned char* FrontendState() {
    return Global<unsigned char*>(NFS_AT(bss_0091CF90));
}
bool IsQuickGame(volatile unsigned char* state) {
    return (state[0x12c] & 4u) != 0 && state[0] == 2;
}
}  // namespace

struct WorldLoadStartup::WorldAdmission {
    void* volatile block;
    unsigned quickSession;
    volatile unsigned char credit;
};

void WorldLoadStartup::DismissFrontend() {
    if (Global<unsigned>(NFS_AT(bss_00926064)) == 0) return;
    const char* const name = frontend::LoadingBootPackageName();
    void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
    if (frontend::NameMatches_516b90(engine, name) != 0) {
        // The package callback may replace the engine before the pop.
        ::nfs::frontend::ScreenPackageStack::Pop(Global<void*>(NFS_AT(publishedFrontendController)), 1);
    }
}

void WorldLoadStartup::StartWorldServices() {
    render::FixUpTables_4facb0();
    ::nfs::world::SceneryGroupRegistry::EnableDoorGroup();
    render::SunResources::LoadTrack();
    const volatile auto& settings = race::SessionRaceSettings::Current();
    const unsigned char first = settings.unk_10;
    static_cast<volatile int&>(::nfs::camera::CameraServerLookupComplete()) = 0;
    if (first == 0) (void)settings.unk_11;
    if (IsOnline()) race::ResetKindThree_7357f0(Session());
    world::WorldConnectionServer::InitializeServices();
    audio::SoundConn_InitServices();
    audio::EAXSound_StartSND11(Global<void*>(NFS_AT(bss_00911FA8)));
    anim::CAnimPlayer::StartWorldAnimations();
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* WorldLoadStartup::AllocateWorld() {
    STARTUP_FRAME;
    void* block;
    asm volatile("lea %[anchor], %%eax\n\tpush $0x120\n\t"
        "movl $0, %c[counter]\n\tcall %P[allocate]\n\tadd $4, %%esp"
        : "=&a"(block)
        : [anchor] "m"(anchor), [counter] "i"(&audio::detail::worldAudioUpdateGate),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "ecx", "edx", "cc", "memory", STARTUP_X87);
    return block;
}

void WorldLoadStartup::ConstructWorld(void* payload) {
    auto& admission = *static_cast<WorldAdmission*>(payload);
    admission.block = AllocateWorld();
    admission.credit = 1;
    if (admission.block != nullptr) world::World::Initialize(admission.block);
    // Native samples this flag before clearing its constructor credit.
    admission.quickSession = Global<unsigned>(NFS_AT(bss_00926064));
    admission.credit = 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void WorldLoadStartup::UnwindWorld(void* payload) {
    auto& admission = *static_cast<WorldAdmission*>(payload);
    if (admission.credit == 0) return;
    admission.credit = 0;
    STARTUP_FRAME;
    // Native funclet87A2A0: PUSH0, PUSHsource, then fresh allocation read.
    asm volatile("lea %[anchor], %%eax\n\tpush $0\n\tpush %[source]\n\t"
        "mov (%%esi), %%eax\n\tpush %%eax\n\tcall %P[account]\n\tadd $12, %%esp"
        : : "S"(&admission.block), [anchor] "m"(anchor),
          [source] "i"(world_load_names::World.Immediate()),
          [account] "i"(&::nfs::memory::runtime::Release)
        : "eax", "ecx", "edx", "cc", "memory", STARTUP_X87);
}

unsigned WorldLoadStartup::ChooseMode(unsigned quickSession) {
    if (quickSession != 0) return Global<unsigned>(NFS_AT(bss_0092607C)) != 0 ? 1u : 0u;
    if (IsOnline()) return 2;
    return IsQuickGame(FrontendState()) ? 1u : 0u;
}

const char* WorldLoadStartup::ChooseName() {
    if (IsOnline()) return world_load_names::OnlineGame.Text();
    if (Global<unsigned>(NFS_AT(bss_00926064)) != 0)
        return world_load_names::QuickGame.Text();
    auto* const state = FrontendState();
    if (IsQuickGame(state)) return world_load_names::QuickGame.Text();
    return (state[0x12c] & 1u) != 0
        ? world_load_names::CareerGame.Text() : world_load_names::QuickGame.Text();
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void WorldLoadStartup::InitializeSimulation(unsigned mode, const char* name) {
    STARTUP_FRAME;
    // Mode and the future key cell are pending while hashing the name.
    // Only then is the returned key published into the existing first word.
    asm volatile("lea %[anchor], %%eax\n\tpush %%edi\n\tpush %%ecx\n\t"
        "mov %%esp, %%esi\n\tpush %%ebx\n\tcall %P[hash]\n\tadd $4, %%esp\n\t"
        "mov %%eax, (%%esi)\n\tcall %P[initialize]\n\tadd $8, %%esp"
        : : "D"(mode), "b"(name), [anchor] "m"(anchor),
          [hash] "i"(&::nfs::HashString_5cc240), [initialize] "i"(&sim::SimulationWorld::Initialize)
        : "eax", "ecx", "edx", "esi", "cc", "memory", STARTUP_X87);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned WorldLoadStartup::ResetVisualTreatment() {
    void* const treatment = render::VisualTreatment::Acquire();
    STARTUP_FRAME;
    unsigned rawScope;
    asm volatile("lea %[anchor], %%eax\n\tmov %%esi, %%ecx\n\tcall %P[reset]\n\t"
        "movl $0, (%%esi)\n\tmovb %c[scope], %%al"
        : "=&a"(rawScope)
        : "S"(treatment), [anchor] "m"(anchor),
          [reset] "i"(&render::ResetSixSubobjects), [scope] "i"(NFS_AT(publishedGameFlow, 0x14))
        : "ecx", "edx", "cc", "memory", STARTUP_X87);
    return rawScope;
}

void WorldLoadStartup::PublishSimulationWait(unsigned rawScope) {
    auto& flow = *reinterpret_cast<volatile game::GameFlowManager*>(NFS_AT(publishedGameFlow));
    if (static_cast<unsigned char>(rawScope) != 0) flow.asynchronous = 0;
    flow.stepArgument = nullptr;
    flow.pendingStep = reinterpret_cast<game::GameFlowManager::StepCallback>(
        &GameLoadCompletion::WaitForSimulation);
    flow.stepName = world_load_names::WaitForSimulation.Text();
}

unsigned WorldLoadStartup::Begin() {
    DismissFrontend();
    StartWorldServices();
    WorldAdmission admission{};
    platform::RunWithRuntimeCleanup(&ConstructWorld, &UnwindWorld, &admission);
    const unsigned mode = ChooseMode(admission.quickSession);
    InitializeSimulation(mode, ChooseName());
    world::PublishSimpleModelAnimationTimes();
    const unsigned rawScope = ResetVisualTreatment();
    PublishSimulationWait(rawScope);
    return rawScope;
}
}  // namespace nfs::init

NFS_BIND_CODE(0x00662950, nfs::init::WorldLoadStartup::Begin);
NFS_DIAGNOSTIC_CODE(0x00662950, nfs::init::WorldLoadStartup::Begin);
