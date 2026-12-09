#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/customization_parts_screen.h"
#include "game/frontend/garage/selection_timing.h"

#include <bit>
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;
using Plain = void NFS_THISCALL(void*);
using Current = void* NFS_THISCALL(void*);
using Take = void* NFS_THISCALL(void*, void*);
using Index = unsigned NFS_THISCALL(void*, void*);
using Count = int NFS_THISCALL(void*, unsigned);
using FindEntry = void* NFS_THISCALL(void*, void*);
using PushScreen = void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned);
template <class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template <class T> volatile T& At(void* base, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<void*>(object, 0);
    return At<Fn*>(table, offset);
}
void* Garage() { return reinterpret_cast<void*>(NFS_AT(carCustomizationStorage)); }
}  // namespace

void CustomizationPartsScreen::HandleMessage(unsigned message, void* first,
                                              void* second, void* third) {
    HandleMessageArguments(message, first, second, third);
}
void CustomizationPartsScreen::HandleMessageArguments(unsigned message, void* const& first,
    void* const& second, void* const& third) {
    auto* const fields = static_cast<volatile CustomizationPartsScreen*>(this);
    if (message == 0x35f8620bu) {
        void* const table = At<void*>(this, 0);
        fields->details.heldStateEnabled = 1;
        At<Plain*>(table, 0xc)(this);
    } else if (message == 0x9120409eu || message == 0xb5971bf1u) {
        fields->closeTick = Global<Word>(NFS_AT(publishedWallClockTicks));
    }
    void* const heldThird = static_cast<void* const volatile&>(third);
    void* const heldSecond = static_cast<void* const volatile&>(second);
    void* const heldFirst = static_cast<void* const volatile&>(first);
    menu.HandleMessage(message, heldFirst, reinterpret_cast<unsigned>(heldSecond),
                       reinterpret_cast<unsigned>(heldThird));

    if (message == 0x91dfdf84u) {
        auto* const adopted = fields->adoptedRow;
        if (adopted != nullptr) {
            void* const record = static_cast<volatile CustomizationPartRow*>(adopted)->record;
            At<Word>(record, 0x20) &= 0xfu;
            fields->adoptedRow = nullptr;
        }
        void* const current = Slot<Current>(this, 0x14)(this);
        static_cast<CarCustomizeManager*>(Garage())->ReplacePendingPart(
            static_cast<SelectablePartRecord*>(current));
        void* const freshCurrent = Slot<Current>(this, 0x14)(this);
        const unsigned flags = At<Word>(freshCurrent, 0x20);
        At<Word>(freshCurrent, 0x20) = (flags & 0xfu) | 0x20u;
        Slot<Plain>(this, 0xc)(this);
        return;
    }
    if (message == 0x5e6ea975u) {
        fields->menu.scroller.suspended = 0;
        fields->menu.selectionPending = 1;
        fields->menu.selectionRestored = 0;
        fields->menu.selectionWord = 0;
        return;
    }
    if (message == 0x406415e3u) {
        const unsigned count = static_cast<unsigned>(CodeAt<Count>(0x0045d3a0u)(
            &menu.scroller.panel.firstLink, 0));
        const unsigned window = static_cast<unsigned>(fields->menu.scroller.windowCount);
        if (count - window == 0) return;
        void* const current = Slot<Current>(this, 0x14)(this);
        if (current != nullptr) {
            const unsigned flags = At<Word>(current, 0x20);
            if ((flags & 0xfu) == 2) {
                CodeAt<Plain>(0x007aa320u)(this);
                return;
            }
            if ((flags & 0xf0u) == 0x20u) {
                CodeAt<Plain>(0x007aa350u)(this);
                return;
            }
            if ((flags & 0xf0u) == 0x10u) {
                void* const freshCurrent = Slot<Current>(this, 0x14)(this);
                void* const entry = CodeAt<FindEntry>(0x007aeb90u)(Garage(), freshCurrent);
                if (entry != nullptr) {
                    static_cast<CarCustomizeManager*>(Garage())->RemovePendingPart(
                        static_cast<SelectedPartNode*>(entry));
                    void* const held = Slot<Current>(this, 0x18)(this);
                    if (held != nullptr) At<Word>(held, 0x20) &= 0xfu;
                }
                CodeAt<Plain>(0x007aa380u)(this);
                return;
            }
        }
        void* const freshCurrent = Slot<Current>(this, 0x14)(this);
        void* const entry = CodeAt<FindEntry>(0x007aeb90u)(Garage(), freshCurrent);
        if (entry != nullptr) {
            void* const payload = At<void*>(entry, 0xc);
            auto* const adopted = static_cast<CustomizationPartRow*>(
                Slot<Take>(this, 0x1c)(this, payload));
            fields->adoptedRow = adopted;
        }
        const char* const package = fields->menu.base.packageName;
        void* const screens = NFS_OBJ(publishedFrontendController);
        PostScreenEvent(screens, reinterpret_cast<void*>(0x91dfdf84u), package, 0xff);
        return;
    }
    if (message == 0xb5af2461u) {
        NFS_OBJ(data_00905ED4) = const_cast<char*>(fields->menu.base.packageName);
        const char* const name = Global<const char*>(NFS_AT(data_00905ED0));
        void* const screens = NFS_OBJ(publishedFrontendController);
        ::nfs::frontend::ScreenPackageStack::PushAs<PushScreen>(screens, name, 0, 0, 0);
        return;
    }
    if (message == 0xc519bfbfu) {
        const unsigned state = fields->category;
        if (state >= 0x201u && (state <= 0x207u || state == 0x307u)) return;
        void* const selected = fields->menu.scroller.panel.selected;
        if (selected != nullptr) {
            const unsigned index = Slot<Index>(&menu.scroller, 0x24)(&menu.scroller, selected);
            NFS_OBJ(bss_009B9E84) = index;
        } else {
            NFS_OBJ(bss_009B9E84) = 0;
        }
        const unsigned subcategory = fields->subcategoryWord;
        const unsigned category = fields->category;
        void* const car = NFS_OBJ(carCustomizationStorage, .manager.field_4);
        NFS_OBJ(bss_009B9E80) = (subcategory << 16) | category;
        const char* const package = fields->menu.base.packageName;
        NFS_OBJ(data_00905E34) = const_cast<char*>(package);
        void* const screens = NFS_OBJ(publishedFrontendController);
        ::nfs::frontend::ScreenPackageStack::SwitchAs<PushScreen>(screens,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089EB50)),
            reinterpret_cast<unsigned>(car), 0, 0);
        return;
    }
    if (message == 0xc98356bau) {
        if (fields->closePending == 0) return;
        const unsigned now = Global<Word>(NFS_AT(publishedWallClockTicks));
        const unsigned then = fields->closeTick;
        const auto elapsed = SelectionElapsed(now, then, NFS_OBJ(sharedQuarterMillisecond));
        if (!(elapsed > NFS_OBJ(sharedFloat0p3))) return;
        void* const table = At<void*>(this, 0);
        fields->closePending = 0;
        At<Plain*>(table, 0xc)(this);
        return;
    }
    if (message == 0xcf91aacdu) CodeAt<void()>(0x007a60e0u)();
}
}  // namespace nfs::frontend
