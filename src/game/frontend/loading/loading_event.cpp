#include "game/frontend/engine/frontend_presentation_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/loading/package_names.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/loading/events.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/widescreen.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include <new>

namespace nfs::frontend::widescreen {
__attribute__((naked, noipa)) unsigned char UseRetailWidescreenAssets() {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

const char* SelectRetailIntroMoviePackage() {
    return reinterpret_cast<const char*>(UseRetailWidescreenAssets()
        ? NFS_AT(rdata_00897318) : NFS_AT(rdata_0089732C));
}
}  // namespace nfs::frontend::widescreen

namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
unsigned char NFS_THISCALL NameMatches_516b90(void*, const char*);
unsigned PickRecordKind_597cf0(int);
unsigned BitOfIndex_573020(unsigned);
bool ScreenIsUp_569bb0();
}
namespace nfs::init { void* NFS_THISCALL Construct_621e80(void*, unsigned); }

namespace nfs::frontend {

const char* LoadingScreenEvent::SetPackageName(const char* package) {
    *OpaqueAt<const char*>(NFS_AT(data_008F4318)) = package;
    return package;
}

namespace {
struct Creation {
    LoadingScreenEvent* event;
    unsigned mode;
    void* nested = nullptr;
    volatile bool nestedArmed = false;
    volatile bool armed = false;
    volatile bool completed = false;
};
void BuildLoadingScreen(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    auto* const event = state.event;
    widescreen::InLoadingScreen = true;
    event->base.bytes = 0x10;
    state.armed = true;
    event->base.vtable = NFS_AT(rdata_008A7B00);
    event->mode = state.mode;
    unsigned carried = state.mode;
    const unsigned kind = PickRecordKind_597cf0(static_cast<int>(carried));
    const char* name;
    if (kind == 0x1cu) {
        name = widescreen::UseRetailWidescreenAssets()
            ? reinterpret_cast<const char*>(NFS_AT(rdata_0089E790))
            : reinterpret_cast<const char*>(NFS_AT(rdata_0089E7A0));
    } else if (kind == 0x1bu) {
        name = widescreen::UseRetailWidescreenAssets()
            ? reinterpret_cast<const char*>(NFS_AT(rdata_008A7AE4))
            : reinterpret_cast<const char*>(NFS_AT(rdata_008A7ACC));
    } else {
        name = reinterpret_cast<const char*>(NFS_AT(rdata_0089F814));
        *Opaque(&LoadingScreenMayAdvance()) = 0;
        carried = kind;
    }
    LoadingScreenEvent::SetPackageName(name);
    if (NameMatches_516b90(*OpaqueAt<void*>(NFS_AT(publishedFrontendController)),
                           LoadingBootPackageName()) != 0) {
        ::nfs::frontend::ScreenPackageStack::Pop(*OpaqueAt<void*>(NFS_AT(publishedFrontendController)), 1);
    }
    const auto* const profile = *OpaqueAt<const unsigned char*>(NFS_AT(bss_0091CF90));
    const int index = *reinterpret_cast<const signed char*>(profile + 0xc);
    FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
    if (!NameExists_516b50(*OpaqueAt<void*>(NFS_AT(publishedFrontendController)), name)) {
        void* const registry = *OpaqueAt<void*>(NFS_AT(publishedFrontendController));
        const unsigned players = BitOfIndex_573020(static_cast<unsigned>(index));
        ::nfs::frontend::ScreenPackageStack::Push(registry, reinterpret_cast<unsigned char*>(const_cast<char*>(name)),
                          reinterpret_cast<void*>(carried), reinterpret_cast<void*>(players), 0);
    }
    *OpaqueAt<unsigned char>(NFS_AT(bss_00988E1D)) = 0;
    if (ScreenIsUp_569bb0()) {
        state.nested = message::EventArena::Allocate(0x10);
        state.nestedArmed = true;
        if (state.nested != nullptr) init::Construct_621e80(state.nested, 0x014035fb);
    }
    state.completed = true;
}
void RetireFailure(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.completed || !state.armed) return;
    // 877c38 is state 1, followed by state 0 / 877c30's base teardown.
    if (state.nestedArmed) message::EventArena::Account(state.nested);
    state.event->base.ResetBase();
}
}
const char* LoadingScreenEvent::CurrentPackageName() {
    return static_cast<const char*>(*OpaqueAt<void* const volatile>(NFS_AT(data_008F4318)));
}

LoadingScreenEvent* LoadingScreenEvent::Construct(void* storage, unsigned mode) {
    auto* event = ::new (storage) LoadingScreenEvent;
    Creation state{event, mode};
    platform::RunWithRuntimeCleanup(BuildLoadingScreen, RetireFailure, &state);
    return event;
}
void* NFS_THISCALL ELoadingScreenOn_ELoadingScreenOn(void* storage, unsigned mode) {
    return LoadingScreenEvent::Construct(storage, mode);
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0062d570, nfs::frontend::ELoadingScreenOn_ELoadingScreenOn);
NFS_DIAGNOSTIC_CODE(0x0062d570, nfs::frontend::ELoadingScreenOn_ELoadingScreenOn);


NFS_BIND_CODE(0x005705c0, nfs::frontend::LoadingScreenEvent::SetPackageName);
NFS_DIAGNOSTIC_CODE(0x005705c0, nfs::frontend::LoadingScreenEvent::SetPackageName);

NFS_BIND_CODE(0x004fb000, nfs::frontend::widescreen::UseRetailWidescreenAssets);
NFS_DIAGNOSTIC_CODE(0x004fb000, nfs::frontend::widescreen::UseRetailWidescreenAssets);
