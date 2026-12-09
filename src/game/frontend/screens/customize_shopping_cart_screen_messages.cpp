#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/screens/customize_shopping_cart_screen.h"

#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
}
namespace nfs::frontend {
namespace {
template <class T> volatile T& Global(unsigned address) { return *reinterpret_cast<volatile T*>(address); }
}  // namespace
void CustomizeShoppingCartScreen::HandleMessage(unsigned message, void* payload, unsigned third, unsigned fourth) {
    menu.HandleMessage(message, payload, third, fourth);

    void* const garage = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage));
    void* const pendingParts = reinterpret_cast<void*>(NFS_AT(carCustomizationStorage, __builtin_offsetof(::nfs::frontend::CarCustomizeManager, field_1b4)));

    if (message > 0x911c0a4bu) {
        if (message == 0xc519bfc3u) {
            ToggleSelectedPart();
        } else if (message == 0xc519bfc4u) {
            ResetSelection();
            UpdateDetails();
            return;
        } else if (message == 0xd05fc3a3u) {
            static_cast<CarCustomizeManager*>(garage)->ApplyPendingParts();
            PostScreenEvent(
                NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xcf91aacdu),
                static_cast<const char*>(NFS_OBJ(data_00905ED4)), 0xff);
            ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(
                NFS_OBJ(publishedFrontendController), 1);
            return;
        } else {
            return;
        }
    } else if (message == 0x911ab364u) {
        static_cast<CarCustomizeManager*>(garage)->PruneUnretainedParts();
        PostScreenEvent(
            NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0x5a928018u),
            static_cast<const char*>(NFS_OBJ(data_00905ED4)), 0xff);
        ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(
            NFS_OBJ(publishedFrontendController), 1);
        return;
    } else if (message == 0x406415e3u) {
        if (!static_cast<CarCustomizeManager*>(garage)->HasPendingCustomization()) {
            reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(pendingParts)->Clear();
            static_cast<CarCustomizeManager*>(garage)->RefreshGarage();
            static_cast<CarCustomizeManager*>(garage)->RefreshGarage();
            PostScreenEvent(
                NFS_OBJ(publishedFrontendController), reinterpret_cast<void*>(0xcf91aacdu),
                static_cast<const char*>(NFS_OBJ(data_00905ED4)), 0xff);
            ::nfs::frontend::ScreenPackageStack::PopAs<void NFS_THISCALL(void*, int)>(
                NFS_OBJ(publishedFrontendController), 1);
            return;
        }
        if (!CanAfford()) {
            ::nfs::CodeAt<void*(void*, const char*, int, unsigned)>(0x00598700u)(static_cast<volatile UIWidgetMenu&>(menu).package,
                             reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
                             0x0a984a42u);
            return;
        }
        unsigned choice = 0x71d9e710u;
        if (::nfs::CodeAt<bool NFS_THISCALL(void*)>(0x007a56c0u)(garage)) {
            const unsigned set =
                ::nfs::frontend::customization_mode::IsBackRoom() != 0
                    ? 0x75c6644du
                    : 0u;
            choice = set + 0x8ebaa44bu;
        }
        ::nfs::CodeAt<void*(void*, const char*, int, unsigned, unsigned,
                                unsigned, unsigned, unsigned, int, unsigned)>(0x00598c00u)(static_cast<volatile UIWidgetMenu&>(menu).package,
                         reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)), 1,
                         0x70e01038u, 0x417b25e4u, 0xd05fc3a3u, 0x34dc1bcfu,
                         0x34dc1bcfu, 1, choice);
        return;
    } else if (message != 0x911c0a4bu && message != 0x72619778u) {
        return;
    }

    UpdateDetails();
}
}  // namespace nfs::frontend
