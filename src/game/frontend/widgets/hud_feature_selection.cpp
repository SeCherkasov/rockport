#include "game/net/sessions/online_manager_storage.h"
#include "game/world/roads/current_track.h"
#include "game/runtime/flow/manager.h"
#include "game/race/events/race_restart_storage.h"
#include "game/sim/cinematic_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/race/status/race_publication.h"
#include "game/render/scene/scene_view.h"
#include "core/hook.h"
#include "game/frontend/screens/screen_presence.h"
#include "game/frontend/widgets/feng_hud.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/sim/world.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/active_race.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }
namespace nfs::sweep14 { bool NFS_THISCALL IsKindFourOrFive_50de50(void*); }
namespace nfs::frontend {
bool NFS_THISCALL ModeIs_569530(void*, int);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int SignedWord __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(static_cast<const unsigned char*>(p)) + offset);
}
void* Global(unsigned address) { return reinterpret_cast<void*>(address); }
void* Session() { return At<Pointer>(Global(::nfs::race::PublishedRaceStatus::Address())); }
void* Options() { return At<Pointer>(At<Pointer>(Global(NFS_AT(bss_0091CF90))), 0x10); }
void* ModeOptions(const FEngHud* hud) {
    void* const registry = At<Pointer>(Global(NFS_AT(bss_0091CF90)));
    const unsigned index = reinterpret_cast<unsigned>(static_cast<const volatile FEngHud*>(hud)->context);
    void* const options = At<Pointer>(registry, 0x10);
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(options) + index * 0x14u);
}
template<class T> T Ask(void* object, unsigned offset) {
    void* const table = At<Pointer>(object);
    using Query = T NFS_THISCALL(void*);
    return reinterpret_cast<Query*>(At<Pointer>(table, offset))(object);
}
bool PageShowing(const char* page) {
    void* const manager = At<Pointer>(Global(NFS_AT(publishedFrontendController)));
    return NameExists_516b50(manager, page);
}
bool Pending() {
    return static_cast<unsigned char>(race::Pending_735620(Global(NFS_AT(onlineManagerStorage)))) != 0;
}
bool RaceFlag(void* race) {
    return static_cast<unsigned char>(static_cast<::nfs::race::RaceParameters*>(race)->ReadFlag(0x2b1f54f6u, 7u)) != 0;
}
}
struct FEngHud::FeatureSelection { FeatureMask mask{0, 0}; void* options = nullptr; };

bool FEngHud::CanShowFeatures(FeatureSelection& selected, volatile unsigned& player) const {
    void* const subject = reinterpret_cast<void*>(player);
    const unsigned index = Ask<unsigned>(subject, 0x2c);
    const render::SceneView* const entry = render::SceneViewRegistry::Get(index);
    if (entry == nullptr) return false;
    void* const head = entry->firstCameraMover;
    if (head == &entry->firstCameraMover || head == nullptr) return false;
    void* const node = reinterpret_cast<void*>(reinterpret_cast<unsigned>(head) - 4u);
    if (node == nullptr || At<SignedWord>(node, 0xc) != 1 || Ask<unsigned short>(node, 0x30) != 0) return false;
    void* const session = Session();
    if (session != nullptr && At<SignedWord>(session, 0x1960) == 1 && static_cast<volatile unsigned char&>(::nfs::race::RaceRestartPending()) != 0) return false;
    if (::nfs::frontend::ReadModalPackageDepthVolatile() > 0 || sim::SimulationWorld::CurrentState() != 3u) return false;
    if (PageShowing(reinterpret_cast<const char*>(NFS_AT(rdata_00897464))) ||
        PageShowing(reinterpret_cast<const char*>(NFS_AT(rdata_0089AFBC))) ||
        PageShowing(reinterpret_cast<const char*>(NFS_AT(rdata_0089E778)))) return false;
    if (At<unsigned char>(Global(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest()))) != 0) return false;
    if (!ModeIs_569530(&HudResourceManager::Shared(), static_cast<const volatile FEngHud*>(this)->kind)) return false;
    if (At<Word>(Global(::nfs::sim::CinematicDirectorAddress())) != 0) return false;
    // Keep the accepted widescreen policy: the port presents the expanded HUD.
    void* const options = Options();
    const unsigned char mode = static_cast<const volatile FEngHud*>(this)->wideScreenMode;
    selected.options = options;
    if (mode != 1u) return false;
    if (At<SignedWord>(Global(NFS_AT(iceManagerStorage, 0x28))) > 0) return false;
    if (sweep14::IsKindFourOrFive_50de50(Global(NFS_AT(publishedGameFlow)))) return false;
    return true;
}
void FEngHud::SelectDrivingFeatures(FeatureSelection& selected) const {
    // The first options snapshot remains live across the mode-kind callback.
    void* const options = selected.options;
    const bool tagged = static_cast<unsigned short>(::nfs::world::CurrentTrackRecord()->code) == 0x7d0;
    const unsigned char choice = At<unsigned char>(options, At<Pointer>(Session(), 0x1968) ? 0x3c : 0x3d);
    if (choice != 2 && tagged) {
        selected.mask.low = Pending() ? 0x10000u : 0x14000u;
    }
    const bool alternate = race::IsDragRaceActive() != 0;
    // Native calls State before it reloads the registry/options/index.
    void* const registry = At<Pointer>(Global(NFS_AT(bss_0091CF90)));
    void* const freshOptions = At<Pointer>(registry, 0x10);
    const unsigned index = reinterpret_cast<unsigned>(static_cast<const volatile FEngHud*>(this)->context);
    void* const slot = reinterpret_cast<void*>(reinterpret_cast<unsigned>(freshOptions) + index * 0x14u);
    if (At<unsigned char>(slot, alternate ? 0x81 : 0x80) != 0) selected.mask.low |= 0x08000000u;
    if (At<unsigned char>(slot, 0x80) != 0) {
        const unsigned char turbo = static_cast<const volatile FEngHud*>(this)->hasTurbo;
        selected.mask.low |= 2u;
        if (turbo != 0) selected.mask.low |= 0x20000u;
        if (race::IsDragRaceActive()) selected.mask.low |= 0x40u;
        selected.mask.low |= 0x800u;
        if (!Pending()) selected.mask.low |= 0x40000u;
    }
}
void FEngHud::SelectSessionFeatures(FeatureSelection& selected, volatile unsigned& player) {
    void* const race = At<Pointer>(Session(), 0x1968);
    const bool raceFlag = race != nullptr && RaceFlag(race);
    const int mode = At<SignedWord>(Session(), 0x1960);
    if (mode == 1 && !raceFlag) {
        void* const slot = ModeOptions(this);
        if (At<unsigned char>(slot, 0x85) != 0) selected.mask.low |= 8u;
        if (At<unsigned char>(slot, 0x81) != 0) selected.mask.low |= 0x04000000u;
    } else {
        selected.mask.low |= 0x100000u;
        selected.mask.high |= 4u;
    }
    if (At<unsigned char>(ModeOptions(this), 0x90) != 4) selected.mask.low |= 0x10u;
    if (race::IsTollboothRaceActive()) selected.mask.low |= 0x02000000u;
    void* const subject = reinterpret_cast<void*>(player);
    if (At<unsigned char>(Ask<void*>(subject, 0x14), 3) != 0) {
        void* const now = Session();
        if (At<SignedWord>(now, 0x1964) == 2) selected.mask.low |= 0x1000u;
        else {
            void* const running = At<Pointer>(now, 0x1968);
            if (running != nullptr && RaceFlag(running)) selected.mask.low |= 0x1000u;
        }
    }
    if (At<SignedWord>(Session(), 0x1960) == 1) selected.mask.low |= 0x20u;
    // Native Fetch uses this actual incoming player cell as its output cell.
    volatile unsigned outputArgument = reinterpret_cast<unsigned>(&player);
    if ((FindRegisteredInterface(CodeAddress(0x00565040u), &outputArgument) & 0xffu) != 0 &&
        Ask<unsigned char>(reinterpret_cast<void*>(player), 0xc) != 0) selected.mask.low |= 4u;
    selected.mask.low |= 0x31c80400u;
    selected.mask.high |= 3u;
    if (!Pending()) selected.mask.low |= 0x200000u;
}
unsigned long long FEngHud::DetermineFeatures(volatile unsigned& player) {
    FeatureSelection selected;
    if (!CanShowFeatures(selected, player)) return 0;
    SelectDrivingFeatures(selected);
    SelectSessionFeatures(selected, player);
    return (static_cast<unsigned long long>(selected.mask.high) << 32) | selected.mask.low;
}
unsigned long long FEngHud::DetermineFeaturesForPlayer(void* player) {
    volatile unsigned cell = reinterpret_cast<unsigned>(player);
    return DetermineFeatures(cell);
}
}

namespace nfs::frontend {
unsigned long long __attribute__((noipa, force_align_arg_pointer))
FEngHud::DeterminePresentationBody(FEngHud* self, volatile unsigned* incoming) { return self->DetermineFeatures(*incoming); }
#define HUD_CELL_BODY(body, cleanup) \
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t" \
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $" #cleanup \
                 : : "i"(&body) : "eax", "memory")
unsigned long long NFS_THISCALL __attribute__((naked, noipa)) FEngHud::DetermineFeaturesStorage(FEngHud*, void*) { HUD_CELL_BODY(FEngHud::DeterminePresentationBody, 4); }
#undef HUD_CELL_BODY
}
NFS_BIND_CODE(0x0057ca60, nfs::frontend::FEngHud::DetermineFeaturesStorage);
NFS_DIAGNOSTIC_CODE(0x0057ca60, nfs::frontend::FEngHud::DetermineFeaturesStorage);
