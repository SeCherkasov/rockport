#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/main_screen.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void* FieldOfNamed_591e90(const char*);
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PushedFn = bool NFS_THISCALL(void*, const char*);
using ScreenFn = void*(const char*);
}  // namespace

__attribute__((force_align_arg_pointer))
void CarViewer::ShowCarScreen() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
    if (::nfs::Named<PushedFn>(&NameExists_516b50)(NFS_OBJ(publishedFrontendController), name)) {
        return;
    }
    ScreenPackageStack::Current()->PushUncontrolledPackage(name, 0x64);
}

GarageMainScreen* CarViewer::FindOpenScreen(const char* package) {
    GarageMainScreen* screen = nullptr;
    if (::nfs::Named<PushedFn>(&NameExists_516b50)(NFS_OBJ(publishedFrontendController), package)) {
        screen = static_cast<GarageMainScreen*>(
            ::nfs::Named<ScreenFn>(&FieldOfNamed_591e90)(package));
    }
    return screen;
}

RideInfo* CarViewer::PendingRide() {
    return reinterpret_cast<RideInfo*>(NFS_AT(bss_009BA088));
}

void CarViewer::StorePendingRide(void* ride, int flag) {
    ::nfs::CopyWords(PendingRide(), ride, 0xc4);
    Global<int>(NFS_AT(bss_009B9E48)) = flag;
}

// 7A9DB0 consumes two cells; the third native word remains unread.
__attribute__((force_align_arg_pointer))
void CarViewer::SetRideInfo(void* ride, int flag, int /*unused*/) {
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
    GarageMainScreen* const screen = FindOpenScreen(package);
    StorePendingRide(ride, flag);
    if (screen != nullptr) {
        GarageMainScreen::SetRideInfo(screen,
            reinterpret_cast<unsigned*>(PendingRide()), flag);
    }
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a2910, nfs::frontend::CarViewer::PendingRide);
NFS_DIAGNOSTIC_CODE(0x007a2910, nfs::frontend::CarViewer::PendingRide);
NFS_BIND_CODE(0x007a2960, nfs::frontend::CarViewer::ShowCarScreen);
NFS_DIAGNOSTIC_CODE(0x007a2960, nfs::frontend::CarViewer::ShowCarScreen);
NFS_BIND_CODE(0x007a9db0, nfs::frontend::CarViewer::SetRideInfo);
NFS_DIAGNOSTIC_CODE(0x007a9db0, nfs::frontend::CarViewer::SetRideInfo);
