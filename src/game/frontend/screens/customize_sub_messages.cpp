#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customize_screen.h"
#include <bit>
#include "game/frontend/widgets/icon_panel.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/screens/customize_sub_screen.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL ForwardMember_50e780(void* self);
void ExitShoppingCart_7a60e0();
}
namespace nfs::str {
int CompareNoCase(const char* left, const char* right);
}
namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

template <class T>
volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

inline void** VtableOf(void* object) {
    return *reinterpret_cast<void** volatile*>(object);
}

inline void* Screens() { return NFS_OBJ(publishedFrontendController); }
inline void* Config()  { return NFS_OBJ(bss_0091CF90, .field_00); }

inline void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }


using VoidThisFn    = void NFS_THISCALL(void*);
using AnswerThisFn  = unsigned NFS_THISCALL(void*);

using LeaveFn = void();

using PickFn = void* NFS_THISCALL(void* owner, void* what);


using CompareFn = int(const char*, const char*);

using LookupSettingFn = void* NFS_THISCALL(void*, unsigned key, int index);

using PushScreenFn = void NFS_THISCALL(void*, const char*, int, int, int);


using PostSixFn  = void(void*, const char*, unsigned, unsigned, unsigned,
                        unsigned);
using PostNineFn = void(void*, const char*, unsigned, unsigned, unsigned,
                        unsigned, unsigned, unsigned, unsigned);

using AskSlotFn    = bool NFS_THISCALL(void*);
using AcceptSlotFn = unsigned NFS_THISCALL(void*, void*);

inline void Notify(void* self) {
    reinterpret_cast<VoidThisFn*>(VtableOf(self)[0x0c / 4])(self);
}

inline void NotifyChanged(CustomizeSubScreen* self) {
    void** const table = VtableOf(self);
    static_cast<volatile CustomizeSubScreen*>(self)->menu.scroller.inputLive = 1;
    reinterpret_cast<VoidThisFn*>(table[3])(self);
}

inline void* Slot(unsigned key) { return reinterpret_cast<void*>(key); }

}

void CustomizeSubScreen::HandleMessage(unsigned message, unsigned first, unsigned second, unsigned third) {
    HandleMessageArguments(message, first, second, third);
}

void CustomizeSubScreen::HandleMessageArguments(const unsigned& messageArgument,
    const unsigned& firstArgument, const unsigned& secondArgument, const unsigned& thirdArgument) {
    void* const self = this;
    auto* const inherited = static_cast<volatile IconScrollerMenu*>(&menu);
    const unsigned mode =
        At<Word>(inherited->scroller.panel.selected, 0x50) & 0xffffu;
    const unsigned routedCategory = category;
    const unsigned message = static_cast<const volatile unsigned&>(messageArgument);
    if (!(routedCategory == 0x803u && mode == 0x303u &&
          message == 0x0c407210u)) {
        const unsigned third = static_cast<const volatile unsigned&>(thirdArgument);
        const unsigned second = static_cast<const volatile unsigned&>(secondArgument);
        const unsigned first = static_cast<const volatile unsigned&>(firstArgument);
        reinterpret_cast<CustomizeScreen*>(self)->HandleMessage(message, first, second, third);
    }
    if (message > 0xb4edeb6du) {
        if (message == 0xc519bfc3u) {
            if ((At<unsigned char>(Config(), 0x12c) & 1u) != 0u) {
                return;
            }
            if (Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0u) {
                return;
            }
            if (category != 0x802u) {
                return;
            }
            ::nfs::CodeAt<PostNineFn>(0x00598dd0u)(
                const_cast<char*>(inherited->base.packageName), Text(NFS_AT(sharedZeroSentinel)), 3u, 0x70e01038u,
                0x417b25e4u, 0x6820e23eu, 0xb4edeb6du, 0u, 0x892cb612u);
            Notify(self);
            return;
        }
        if (message != 0xcf91aacdu) {
            return;
        }

        ::nfs::Named<LeaveFn>(&::nfs::frontend::ExitShoppingCart_7a60e0)();
        return;
    }
    if (message == 0xb4edeb6du) {

        NotifyChanged(this);
        return;
    }
    if (message == 0x5a928018u) {
        void* const held = secondSelection;
        if (held == nullptr) {
            return;
        }
        void* const found = menu.scroller.panel.OptionAt(
                std::bit_cast<int>(reinterpret_cast<unsigned>(held)));
        if (found == nullptr) {
            return;
        }
        const unsigned kind = At<Word>(found, 0x50);
        unsigned code;
        if (kind == 0x103u) {
            code = 0x42u;
        } else if (kind == 0x302u) {
            code = 0x4du;
        } else {
            return;
        }
        if (::nfs::CodeAt<PickFn>(0x007aec00u)(Garage(), Slot(code)) !=
            nullptr) {
            return;
        }
        secondSelection = nullptr;
        Notify(self);
        return;
    }
    if (message == 0x6820e23eu) {

        static_cast<CarCustomizeManager*>(Garage())->RefreshUpgradeSelections();
        Notify(self);
        return;
    }
    if (message != 0x0c407210u) {
        return;
    }
    if (mode >= 0x501u && mode <= 0x506u) {
        Global<unsigned>(NFS_AT(data_00905ED8)) = mode;
    }

    {
        void* const part = inherited->scroller.panel.selected;
        reinterpret_cast<AskSlotFn*>(VtableOf(part)[0x08 / 4])(part);
        if (reinterpret_cast<AskSlotFn*>(VtableOf(part)[0x08 / 4])(part)) {
            void* const holder = At<void*>(part, 0x58);
            if ((At<Word>(holder, 0x20) & 0xf0u) == 0x10u &&
                secondSelection != nullptr) {
                const unsigned kind = At<Word>(part, 0x50) & 0xffffu;
                unsigned code = 0u;
                bool matched = true;
                if (kind == 0x401u) {

                    code = 0x4du;
                    for (unsigned index = 0; index < 3u; ++index) {
                        void* const spare = ::nfs::CodeAt<PickFn>(0x007aec00u)(
                            Garage(), Slot(0x4fu + index));
                        if (spare != nullptr) {
                            static_cast<CarCustomizeManager*>(Garage())->RemovePendingPart(
                                static_cast<SelectedPartNode*>(spare));
                        }
                    }
                } else if (kind == 0x701u) {
                    code = 0x42u;
                } else {
                    matched = false;
                }
                if (matched) {
                    void* const entry =
                        ::nfs::CodeAt<PickFn>(0x007aec00u)(Garage(),
                                                           Slot(code));
                    if (entry != nullptr) {
                        static_cast<CarCustomizeManager*>(Garage())->RemovePendingPart(
                            static_cast<SelectedPartNode*>(entry));
                        void** const table = VtableOf(self);
                        secondSelection = nullptr;
                        reinterpret_cast<VoidThisFn*>(table[3])(self);
                    }
                }
            }
        }
    }

    {
        const char* const firstName = Global<const char*>(NFS_AT(data_00905EAC));
        const char* const package = inherited->base.packageName;
        if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(package, firstName) != 0) {
            const char* const secondName = Global<const char*>(NFS_AT(data_00905EA8));
            const char* const freshPackage = inherited->base.packageName;
            if (::nfs::Named<CompareFn>(&::nfs::str::CompareNoCase)(freshPackage, secondName) != 0) {
                return;
            }
        }
    }

    const unsigned state = category;
    if (state == 0x103u) {
        void* const part = inherited->scroller.panel.selected;
        void* const sub = &menu.scroller.panel;
        if (part != nullptr &&
            reinterpret_cast<AcceptSlotFn*>(VtableOf(sub)[0x24 / 4])(
                sub, part) == 1u) {
            void* const first =
                ::nfs::CodeAt<PickFn>(0x007aec00u)(Garage(), Slot(0x42u));
            if (first != nullptr) {
                void* const owner = At<void*>(At<void*>(first, 0x0c), 0x0c);
                void* const value =
                    ::nfs::CodeAt<LookupSettingFn>(0x00747ae0u)(
                        owner, 0xebb03e66u, 0);
                secondSelection =
                    ::nfs::CodeAt<PickFn>(0x007a6490u)(self, value);
            }
            void* const second_entry =
                ::nfs::CodeAt<PickFn>(0x007a4b80u)(Garage(), Slot(0x42u));
            if (second_entry != nullptr) {
                void* const value =
                    ::nfs::CodeAt<LookupSettingFn>(0x00747ae0u)(
                        second_entry, 0xebb03e66u, 0);
                firstSelection =
                    ::nfs::CodeAt<PickFn>(0x007a6490u)(self, value);
            }
            NotifyChanged(this);
            return;
        }
    } else if (state == 0x302u) {
        if (::nfs::Named<AnswerThisFn>(&::nfs::frontend::ForwardMember_50e780)(&menu.scroller.panel) ==
            1u) {
            void* const first =
                ::nfs::CodeAt<PickFn>(0x007aec00u)(Garage(), Slot(0x4du));
            if (first != nullptr) {
                void* const owner = At<void*>(At<void*>(first, 0x0c), 0x0c);
                if (owner != nullptr) {
                    const unsigned bits =
                        At<unsigned char>(owner, 0x05) & 0x1fu;
                    secondSelection =
                        ::nfs::CodeAt<PickFn>(0x007a6540u)(self, Slot(bits));
                } else {
                    secondSelection = Slot(1u);
                }
            }
            void* const second_entry =
                ::nfs::CodeAt<PickFn>(0x007a4b80u)(Garage(), Slot(0x4du));
            if (second_entry != nullptr) {
                const unsigned bits =
                    At<unsigned char>(second_entry, 0x05) & 0x1fu;
                firstSelection =
                    ::nfs::CodeAt<PickFn>(0x007a6540u)(self, Slot(bits));
            } else {
                void** const table = VtableOf(self);
                firstSelection = Slot(1u);
                inherited->scroller.inputLive = 1;
                reinterpret_cast<VoidThisFn*>(table[3])(self);
                return;
            }
            NotifyChanged(this);
            return;
        }
    } else if (state == 0x803u) {
        if (mode != 0x303u) {
            return;
        }
        void* const wanted =
            ::nfs::CodeAt<PickFn>(0x007a4b10u)(Garage(), Slot(0x42u));
        void* const present =
            ::nfs::CodeAt<PickFn>(0x007a4b80u)(Garage(), Slot(0x42u));
        if (wanted == present) {

            ::nfs::CodeAt<PostSixFn>(0x00598a60u)(
                const_cast<char*>(inherited->base.packageName), Text(NFS_AT(sharedZeroSentinel)), 1u, 0x417b2601u,
                0xb4edeb6du, 0xbdb19a9fu);
            return;
        }
        void* const part = inherited->scroller.panel.selected;
        ::nfs::frontend::ScreenPackageStack::SwitchAs<PushScreenFn>(
            Screens(), At<const char*>(part, 0x4c), At<int>(part, 0x50), 0, 0);
    }

    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(Screens()), Slot(0x587c018bu),
        inherited->base.packageName, 0);
}

}  // namespace nfs::frontend
