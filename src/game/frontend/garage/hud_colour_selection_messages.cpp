#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/garage/hud_colour_selection_detail.h"

namespace nfs::frontend {
using namespace hud_colour_detail;
namespace {
enum class HudColourMessage : unsigned {
    PreviousColour = 0x72619778u,
    NextColour = 0x911c0a4bu,
    ReturnToPackage = 0x911ab364u,
    CloseAndUnload = 0xcf91aacdu,
    CategoryChanged = 0x9120409eu,
    SelectionChanged = 0xb5971bf1u,
    DiscardChanges = 0x91dfdf84u,
};
}

void HudColourSelectionScreen::ReturnToPreviousPackage() {
    const unsigned subcategory = View(this)->parts.subcategoryWord;
    const unsigned category = View(this)->parts.category;
    const unsigned argument = (subcategory << 16) | category;
    const unsigned package = Global<unsigned>(NFS_AT(data_00905EC4));
    void* const engine = Global<void*>(NFS_AT(publishedFrontendController));
    ::nfs::frontend::ScreenPackageStack::SwitchAs<void NFS_THISCALL(void*, unsigned, unsigned, unsigned, unsigned)>(engine, package, argument, 0, 0);
}

void HudColourSelectionScreen::DiscardHudChanges() {
    void* const head = sweep13::FindOrInsert_7aec00(Menu(), 0x84);
    if (head != nullptr && At<void*>(CurrentHud(), 0xc) !=
        At<void*>(At<void*>(head, 0xc), 0xc)) {
        for (unsigned index = 0x85; index <= 0x87; ++index) {
            void* const entry = sweep13::FindOrInsert_7aec00(Menu(), index);
            if (entry == nullptr)
                continue;
            void* const next = At<void*>(entry, 4);
            void* const previous = At<void*>(entry, 8);
            At<void*>(previous, 0) = next;
            At<void*>(next, 4) = previous;
            Slot<void NFS_THISCALL(void*, unsigned)>(entry, 0)(entry, 1);
            --Global<unsigned>(NFS_AT(carCustomizationStorage, 0x1bc));
        }
    }
    static_cast<CarCustomizeManager*>(Menu())->ReplacePendingPart(
        reinterpret_cast<SelectablePartRecord*>(CurrentHud()));
    void* const current = CurrentHud();
    if (current != nullptr)
        Slot<void NFS_THISCALL(void*, unsigned)>(current, 0)(current, 1);
    Global<void*>(NFS_AT(carCustomizationStorage, 0x1c0)) = nullptr;

    void* const list = reinterpret_cast<unsigned char*>(this) + 0x2c;
    void* item = Slot<void* NFS_THISCALL(void*)>(list, 0x14)(list);
    while (Slot<unsigned char NFS_THISCALL(void*, void*)>(list, 0x20)(list, item) == 0) {
        void* const record = At<void*>(item, 0x60);
        if (record != nullptr)
            static_cast<CarCustomizeManager*>(Menu())->ReplacePendingPart(
                reinterpret_cast<SelectablePartRecord*>(record));
        item = Owner(At<void*>(item, 4));
    }
}

void HudColourSelectionScreen::HandleMessage(const volatile unsigned* arguments) {
    const unsigned message = arguments[0];
    const auto action = static_cast<HudColourMessage>(message);
    if (action == HudColourMessage::CategoryChanged ||
        action == HudColourMessage::SelectionChanged) {
        HudColourRow* const selected = View(this)->selectedColour;
        void* const container = View(this)->parts.field_38;
        At<void*>(container, 0x60) = At<void*>(selected, 0x4c);
    }
    if (action != HudColourMessage::DiscardChanges) {
        void* const third = reinterpret_cast<void*>(arguments[3]);
        void* const second = reinterpret_cast<void*>(arguments[2]);
        void* const first = reinterpret_cast<void*>(arguments[1]);
        parts.HandleMessage(message, first, second, third);
    }
    switch (action) {
    case HudColourMessage::NextColour:
        {
            volatile unsigned direction = 1;
            StepColour(direction);
        }
        return;
    case HudColourMessage::PreviousColour:
        {
            volatile unsigned direction = 0xffffffffu;
            StepColour(direction);
        }
        return;
    case HudColourMessage::ReturnToPackage:
        CodeAt<void NFS_THISCALL(void*)>(0x007a4af0u)(Menu());
        ReturnToPreviousPackage();
        return;
    case HudColourMessage::CloseAndUnload:
        CodeAt<void NFS_THISCALL(void*)>(0x007a4af0u)(Menu());
        View(this)->unloadHudPacks = 1;
        return;
    case HudColourMessage::CategoryChanged:
    case HudColourMessage::SelectionChanged:
        RebuildColourRows();
        RefreshSlot(this);
        return;
    case HudColourMessage::DiscardChanges:
        DiscardHudChanges();
        ReturnToPreviousPackage();
        return;
    default:
        return;
    }
}

} // namespace nfs::frontend
