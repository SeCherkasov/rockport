#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/main_menu_transition.h"
#include <bit>

#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/portoptions.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/screens/uioptionsscreen.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Bind_4aecb0(void* self, void* block, unsigned value);
}
namespace nfs::frontend {
void MarkSubtree(void* node);
}
namespace nfs::memory {
void* BumpAllocate(unsigned size);
}
namespace nfs::frontend {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

void* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}


using PostTenFn = void*(void* screen, const char* file, unsigned third,
                        unsigned fourth, unsigned fifth, unsigned sixth,
                        unsigned seventh, unsigned eighth, unsigned ninth,
                        unsigned hash);

using PostFlagFn = void*(void* screen, const char* file, unsigned third,
                         unsigned fourth, unsigned fifth, unsigned sixth,
                         unsigned seventh, unsigned eighth, unsigned ninth,
                         void* tenth);


using RingCountFn = int NFS_THISCALL(void* ring, void* from);
using RingNodeFn = void* NFS_THISCALL(void* ring, int index);

using AllocateFn = void*(unsigned size);


using OpenFn = void NFS_THISCALL(void* screens, const char* file,
                                 unsigned flags, unsigned third,
                                 unsigned fourth);


using BindFn = int NFS_THISCALL(void* self, void* block, unsigned value);

using SlotFn = void NFS_THISCALL(void* self);

constexpr auto kRegistry = NFS_DATA_LOCATION(bss_0091CF90);
constexpr auto kScreens = NFS_DATA_LOCATION(publishedFrontendController);

const char* FileFor(void* self) {
    return At<unsigned char>(self, 0x124) != 0 ? Text(NFS_AT(rdata_0089736C))
                                               : Text(NFS_AT(rdata_0089E580));
}

void PostHeld(void* self) {
    ScreenEventQueue::QueueForName(
        reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kScreens))),
        0x587c018bu, static_cast<const char*>(At<void*>(self, 0x10)), -4, 0xff);
}

using OnPairFn = void(void*, unsigned);
void ReleaseNamedWidget(void* self, unsigned name) {
    void* found = nullptr;
    void* const screen = At<void*>(self, 0x10);
    if (screen != nullptr) {
        void* const widget = ScreenPackageStack::FindCurrentPackage(static_cast<const char*>(screen));
        if (widget != nullptr) {
            found = static_cast<FEPackage*>(widget)->FindObjectByHash(name);
        }
    }
    MarkSubtree(found);
}
}

void UIOptionsScreen::HandleMessage(unsigned message, void* second,
                                   void* third, void* fourth) {
    void* const self = this;
    auto* const dialog = static_cast<volatile UIOptionsScreen*>(this);
    menu.HandleMessage(message, second, reinterpret_cast<unsigned>(third),
                       reinterpret_cast<unsigned>(fourth));

    const auto page = At<unsigned>(At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x10), 0x24);
    if (page == kExtendedOptionsPage &&
        (message == 0x9cdd83cau || message == 0x406415e3u ||
         message == 0x4d0d83b9u || message == 0x026ded57u)) return;
    if (page == kGamepadOptionsPage && (message == 0x911ab364u || message == 0x406415e3u)) {
        // Finish the active package script before replacing its controller.
        PostHeld(self);
        return;
    }
    if (page == kGamepadOptionsPage && message == 0xe1fde1d1u) {
        ReturnFromGamepadOptions(dialog->field_124 != 0);
        return;
    }

    switch (message) {
        case 0x4d0d83b9u: {
            const DisplaySettings* const source = dialog->displaySettings;
            DisplaySettings* const target = dialog->savedDisplaySettings;
            target->CopyFrom(source);
            dialog->savedDisplaySelection = dialog->displaySelection;
            PostHeld(self);
            break;
        }

        case 0x406415e3u: {
            void* const held = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x10);
            if (At<int>(held, 0x24) != 1) break;
            if (SettingsMatch() != 0) {
                PostHeld(self);
                break;
            }
            CommitDisplaySettings();
            ::nfs::CodeAt<PostTenFn>(0x00598c90u)(
                At<void*>(self, 0x10), FileFor(self), 0x70e01038u,
                0x417b25e4u, 0x4d0d83b9u, 0x85347ae1u, 0x85347ae1u, 1u,
                0x41200000u, 0x07770ce7u);
            break;
        }

        case 0x026ded57u: {
            static_cast<volatile DisplaySettings*>(dialog->displaySettings)->unk_6c = 0u;
            if (std::bit_cast<int>(static_cast<unsigned>(dialog->displaySelection)) > 3) {
                static_cast<volatile DisplaySettings*>(dialog->displaySettings)->unk_6c = 1u;
            }
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kScreens))),
                0x7e998e5eu, static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
            break;
        }

        case 0x775dba97u: {
            RestoreSettings();
            At<unsigned char>(NFS_OBJ(bss_0091CB20, .field_00), 0x24) = 0u;
            PostHeld(self);
            break;
        }

        case 0x85347ae1u: {
            RestoreSettings();
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(Global<void*>(NFS_LOCATION_ADDRESS(kScreens))),
                0x7e998e5eu, static_cast<const char*>(At<void*>(self, 0x10)), -1, 0xff);
            break;
        }

        case 0x7e998e5eu: {
            void* const held = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x10);
            if (At<int>(held, 0x24) == 3) {
                menu.ClearItems();
                BuildControlPage();
                menu.SetInitialOption(0);
                break;
            }

            void* const ring = Bytes(self, 0x2c);
            int index = 0;
            if (::nfs::CodeAt<RingCountFn>(0x0045d3a0u)(ring, nullptr) <= 0) {
                break;
            }
            do {
                void* const found =
                    ::nfs::CodeAt<RingNodeFn>(0x0045d380u)(ring, index);
                void* row = found != nullptr
                                ? static_cast<void*>(
                                      static_cast<unsigned char*>(found) - 4)
                                : nullptr;
                row = ::nfs::Opaque(row);
                VirtualAt<SlotFn>(row, 0xc)(row);
                ++index;
            } while (index <
                     ::nfs::CodeAt<RingCountFn>(0x0045d3a0u)(ring, nullptr));
            break;
        }

        case 0x911ab364u: {
            if (SettingsMatch() != 0) {
                PostHeld(self);
                break;
            }
            const char* const file = FileFor(self);
            void* const screen = At<void*>(self, 0x10);
            void* const found =
                reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0xe9cb802fu));
            ::nfs::CodeAt<PostFlagFn>(0x00598bb0u)(
                screen, file, 1u, 0x70e01038u, 0x417b25e4u, 0x775dba97u,
                0x34dc1bcfu, 0x34dc1bcfu, 1u, found);
            break;
        }

        case 0xc519bfc4u: {
            const char* const file = FileFor(self);
            void* const screen = At<void*>(self, 0x10);
            void* const found =
                reinterpret_cast<void*>(::nfs::frontend::FindOrFallback(0x8aef5ae8u));
            ::nfs::CodeAt<PostFlagFn>(0x00598bb0u)(
                screen, file, 1u, 0x70e01038u, 0x417b25e4u, 0xd05fc3a3u,
                0x34dc1bcfu, 0x34dc1bcfu, 1u, found);
            break;
        }

        case 0x9803f6e2u:
            break;

        case 0x9cdd83cau: {
            const unsigned char raised = dialog->field_154;
            dialog->field_154 = raised == 0 ? 1u : 0u;
            VirtualAt<SlotFn>(self, 0xc)(self);
            break;
        }

        case 0xb5af2461u: {
            void* const block = ::nfs::Named<AllocateFn>(&::nfs::memory::BumpAllocate)(8);
            if (block == nullptr) break;
            ::nfs::frontend::UnpauseEvent::ConstructEntry(block);
            break;
        }

        case 0xd05fc3a3u: {
            void* const registry = Global<void*>(NFS_LOCATION_ADDRESS(kRegistry));
            void* const held = At<void*>(registry, 0x10);
            if (At<unsigned char>(held, 0x38) == 0 &&
                At<int>(held, 0x24) == 3 &&
                At<unsigned char>(registry, 0x3) != 0) {
                void* const screen = At<void*>(self, 0x10);
                MainMenuTransition::RequestWords(reinterpret_cast<unsigned>(screen),
                    reinterpret_cast<unsigned>(screen), 0xa1u,
                                                       0u, 0u, 0u, 0u);
            }
            RestoreDefaults();
            break;
        }

        case 0xe1fde1d1u: {
            void* const registry = Global<void*>(NFS_LOCATION_ADDRESS(kRegistry));
            void* const held = At<void*>(registry, 0x10);
            if (At<int>(held, 0x24) == 1) {
                if (SettingsMatch() == 0) {
                    CommitDisplaySettings();
                }
            } else {
                unsigned char answer = 1u;
                if (At<unsigned char>(registry, 0x4) == 0 &&
                    SettingsMatch() != 0) {
                    answer = 0u;
                }
                At<unsigned char>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x4) = answer;
            }

            void* const screens = Global<void*>(NFS_LOCATION_ADDRESS(kScreens));
            if (dialog->field_124 != 0) {
                ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenFn>(
                    screens, Text(NFS_AT(rdata_00897464)), 1u, 0u, 0u);
            } else {
                const unsigned flags = At<unsigned>(registry, 0x12c);
                const char* const file = ((flags >> 3) & 1u) != 0
                                             ? Text(NFS_AT(rdata_0089B044))
                                             : Text(NFS_AT(rdata_0089D1F0));
                ::nfs::frontend::ScreenPackageStack::SwitchAs<OpenFn>(screens, file, 0u, 0u, 0u);
            }

            void* const settled =
                At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kRegistry)), 0x10);
            if (At<int>(settled, 0x24) != 0) break;
            ::nfs::Named<BindFn>(&::nfs::audio::Bind_4aecb0)(NFS_OBJ(bss_00911FA8, .field_00),
                                               Bytes(settled, 0x4c),
                                               0xbf800000u);
            break;
        }

        default:
            break;
    }
}

void UIOptionsScreen::Rebuild() {
    void* const self = this;
    auto* const dialog = static_cast<volatile UIOptionsScreen*>(this);
    menu.ClearItems();
    *static_cast<unsigned char*>(Bytes(self, 0x125)) = 0;
    *static_cast<unsigned char*>(Bytes(self, 0x126)) =
        *static_cast<unsigned char*>(
            Bytes(At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10), 0x38));

    ReleaseNamedWidget(self, 0xe54c30beu);
    ReleaseNamedWidget(self, 0x8e1bea84u);
    ReleaseNamedWidget(self, 0x608bb8c8u);
    ReleaseNamedWidget(self, 0x444969fdu);
    ReleaseNamedWidget(self, 0x444969feu);

    switch (At<unsigned>(At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10), 0x24)) {
    case kExtendedOptionsPage:
        BuildExtendedOptionsRows(self);
        break;
    case kGamepadOptionsPage:
        BuildPortControlRows(self);
        break;
    case 0:
        BuildTuningPage();
        break;
    case 1:
        BuildDisplayPage();
        break;
    case 3:
        BuildControlPage();
        break;
    case 4:
        BuildPlayerPage();
        ::nfs::CodeAt<OnPairFn>(0x00527df0u)(dialog->field_10,
                                             0x444969fdu);
        ::nfs::CodeAt<OnPairFn>(0x00527df0u)(dialog->field_10,
                                             0x444969feu);
        break;
    case 9:
        BuildOnlinePage();
        break;
    default:
        break;
    }

    menu.SetInitialOption(0);
}

}
