#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_screen.h"

#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Open = void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned);

template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
CarCustomizeManager* Garage() {
    return reinterpret_cast<CarCustomizeManager*>(NFS_AT(carCustomizationStorage));
}
}  // namespace

void CustomizeScreen::HandleMessage(unsigned message, unsigned first, unsigned second, unsigned third) {
    HandleMessageArguments(message, first, second, third);
}
void CustomizeScreen::HandleMessageArguments(
    const unsigned& messageArgument, const unsigned& firstArgument,
    const unsigned& secondArgument, const unsigned& thirdArgument) {
    const unsigned third = static_cast<const volatile unsigned&>(thirdArgument);
    const unsigned first = static_cast<const volatile unsigned&>(firstArgument);
    const unsigned message = static_cast<const volatile unsigned&>(messageArgument);
    const unsigned second = static_cast<const volatile unsigned&>(secondArgument);
    menu.HandleMessage(message, reinterpret_cast<void*>(first), second, third);
    auto* const fields = static_cast<volatile CustomizeScreen*>(this);
    switch (message) {
    case 0xb4edeb6du:
        fields->menu.scroller.inputLive = 1;
        return;
    case 0x911ab364u: {
        const unsigned category = fields->category;
        if (category >= 0x801u && category <= 0x803u) {
            if (Garage()->HasPendingCustomization()) {
                const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
                void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
                PostScreenEvent(
                    engine, reinterpret_cast<void*>(0x1720b124u),
                    reinterpret_cast<const char*>(package), 0xff);
                fields->menu.scroller.inputLive = 1;
                return;
            }
            Garage()->ClearStagedChangesAndRefresh();
        }
        const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
        fields->loadRequested = 1;
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x587c018bu,
            reinterpret_cast<const char*>(package), 0);
        return;
    }
    case 0x7a318ee0u: {
        Garage()->ClearStagedChangesAndRefresh();
        const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueWithDefaultCommand(
            reinterpret_cast<const ScreenPackageStack*>(engine), 0x587c018bu,
            reinterpret_cast<const char*>(package), 0);
        return;
    }
    case 0x1720b124u: {
        const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
        Global<Word>(NFS_AT(data_00905ED4)) = package;
        const unsigned target = Global<Word>(NFS_AT(data_00905ED0));
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::PushAs<Open>(engine, target, 0, 0, 0);
        return;
    }
    case 0xb5af2461u: {
        const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
        const unsigned target = Global<Word>(NFS_AT(data_00905ED0));
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        Global<Word>(NFS_AT(data_00905ED4)) = package;
        ::nfs::frontend::ScreenPackageStack::PushAs<Open>(engine, target, 0, 0, 0);
        return;
    }
    case 0xc519bfbfu: {
        auto* const option = static_cast<volatile CustomizeMainOption*>(fields->menu.scroller.panel.selected);
        const unsigned key = option->combinedKey;
        const unsigned category = fields->category;
        Global<Word>(NFS_AT(bss_009B9E80)) = (key << 16) | category;
        const unsigned package = reinterpret_cast<unsigned>(fields->menu.base.packageName);
        Global<Word>(NFS_AT(data_00905E34)) = package;
        const unsigned source = Global<Word>(NFS_AT(carCustomizationStorage,
            __builtin_offsetof(copy::Bss_009B9EC0, field_04)));
        void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Open>(engine, NFS_AT(rdata_0089EB50), source, 0, 0);
        return;
    }
    case 0xe1fde1d1u:
        if (fields->loadRequested != 0) {
            const unsigned category = fields->category;
            const unsigned selection = fields->initialSelectionWord;
            void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
            const unsigned target = fields->returnPackageWord;
            ::nfs::frontend::ScreenPackageStack::SwitchAs<Open>(engine, target, (category << 16) | selection, 0, 0);
        }
        return;
    default:
        return;
    }
}
}  // namespace nfs::frontend
