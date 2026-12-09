#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/garage/main_screen.h"
#include "game/frontend/manager/manager.h"
#include "game/frontend/database/frontend_database.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/screens/screen_stack.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/location.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::shape34 {
template<unsigned Size, unsigned Ctor, auto Slot> void* CreateSingletonOnce();
}

namespace nfs::frontend {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<volatile Alias*>(address);
}
}

void FEManager::ResumeStartup() {
    static_cast<volatile FEManager*>(this)->unk_24 = 0;
    shape34::CreateSingletonOnce<0x10u, 0x0058e9c0u, NFS_COPY_LOCATION(bss_0091CF48)>();
}

void FEManager::PublishGarageRide() {
    // One borrowed ride image is filled and consumed by the existing providers.
    RideInfo ride;
    static_assert(sizeof(ride) == 0x310);
    RideInfo::Initialize(&ride, 0xffffffffu, 0, 0, 0);
    ::nfs::frontend::CarViewer::ShowCarScreen();
    void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
    cFrontendDatabase::BuildRideForPlayerContext(
        static_cast<cFrontendDatabase*>(settings), 0, &ride);
    ::nfs::frontend::CarViewer::SetRideInfo(&ride, 2, 0);
    Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) = 1;
}

void FEManager::PrepareGarageReturn() {
    using ResetSound = void NFS_THISCALL(void*, int);
    void* const sound = Global<void*>(NFS_AT(bss_00911FA8));
    CodeAt<ResetSound>(0x004aefe0u)(sound, -1);
    if (Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) == 0)
        PublishGarageRide();
    GarageMainScreen::QueueReturnEvent();
}

void FEManager::ResetInputAfterLoad() {
    auto* const fields = static_cast<volatile FEManager*>(this);
    fields->controllerPromptsBlocked = 0;
    fields->allowControllerPromptsDuringSimulation = 0;
    // Keep the two unaligned m32 writes at+2/+6, rather than widening the reset.
    typedef unsigned Word __attribute__((may_alias));
    const unsigned zero = Opaque(0u);
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(this) + 2u) = zero;
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(this) + 6u) = zero;
    static_cast<volatile unsigned&>(::nfs::frontend::ModalPackageDepthStorage()) = 0;
}

void FEManager::OpenRequestedScreen() {
    using Open = void NFS_THISCALL(void*, const void*, void*, int, int);
    auto* const fields = static_cast<volatile FEManager*>(this);
    const char* const package = fields->requestedPackage;
    void* const argument = reinterpret_cast<void*>(fields->requestArgument);
    const int players = __builtin_bit_cast(int, fields->requestPlayers);
    // All request fields are consumed after the route callbacks and before hub.
    void* const hub = Global<void*>(NFS_AT(publishedFrontendController));
    ScreenPackageStack::PushAs<Open>(hub, package, argument, players, 0);
}

void FEManager::CompleteLoad() {
    if (static_cast<volatile FEManager*>(this)->unk_24 != 0)
        ResumeStartup();
    else
        PrepareGarageReturn();
    ResetInputAfterLoad();
    OpenRequestedScreen();
}

namespace {
void NFS_THISCALL CompleteFrontendLoad(void* manager) {
    static_cast<FEManager*>(manager)->CompleteLoad();
}
}
} // namespace nfs::frontend
NFS_BIND_CODE(0x00525b70, nfs::frontend::CompleteFrontendLoad);
NFS_DIAGNOSTIC_CODE(0x00525b70, nfs::frontend::CompleteFrontendLoad);
