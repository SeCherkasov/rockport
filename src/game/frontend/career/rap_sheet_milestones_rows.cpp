#include "game/frontend/widgets/array_scroller.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/career/rap_sheet_milestones_detail.h"

namespace nfs::frontend {
using namespace milestones_detail;
MilestoneRow* RapSheetMilestonesScreen::RowAt(unsigned index) { return ReadRow(&milestones, index); }
unsigned RapSheetMilestonesScreen::SelectionPosition() {
    void* const selected = static_cast<volatile RapSheetMilestonesScreen*>(this)->milestones.selected;
    return Count(&milestones.data, selected == nullptr ? nullptr : Field(selected, 4)) - 1u;
}
void RapSheetMilestonesScreen::BuildRows() {
    milestones.ClearData();
    void* entry = static_cast<attrib::GameplayManager*>(World())->FirstMilestone(0, Global<unsigned>(NFS_AT(bss_0091CA3C)));
    while (entry != nullptr) {
        AddMilestone(this, entry);
        if (At<unsigned char>(entry, 8) == 1)
            At<unsigned char>(RowAt(Count(&milestones.data) - 1u), 0x16) = 1;
        if (At<unsigned char>(entry, 8) == 4)
            At<unsigned char>(RowAt(Count(&milestones.data) - 1u), 0x17) = 1;
        entry = static_cast<attrib::GameplayManager*>(World())->NextMilestone(static_cast<attrib::MilestoneRecord*>(entry), 0, Global<unsigned>(NFS_AT(bss_0091CA3C)));
    }
    entry = static_cast<attrib::GameplayManager*>(World())->FirstSpeedTrap(0, Global<unsigned>(NFS_AT(bss_0091CA3C)));
    while (entry != nullptr) {
        AddItem_51f3c0(this, reinterpret_cast<unsigned>(entry));
        if ((At<unsigned char>(entry, 0) & 1u) == 0)
            At<unsigned char>(RowAt(Count(&milestones.data) - 1u), 0x16) = 1;
        if ((At<unsigned char>(entry, 0) & 4u) != 0)
            At<unsigned char>(RowAt(Count(&milestones.data) - 1u), 0x17) = 1;
        entry = static_cast<attrib::GameplayManager*>(World())->NextSpeedTrap(static_cast<attrib::SpeedTrapRecord*>(entry), 0, Global<unsigned>(NFS_AT(bss_0091CA3C)));
    }
    static_cast<volatile RapSheetMilestonesScreen*>(this)->milestones.languageHash = 0xb5117fdeu;
    milestones.ScrollToIndex(0);
    PreviewSelection();
    Slot<FinishFn>(&milestones, 8)(&milestones);
}
int RapSheetMilestonesScreen::Query(unsigned key, unsigned value) {
    void* const answer = sweep08::HashGatedFetch_573c00(this, key, Pointer(value));
    if (key == 0x7b6b89d7u && static_cast<volatile RapSheetMilestonesScreen*>(this)->inRace != 0)
        return -1;
    return static_cast<int>(reinterpret_cast<unsigned>(answer));
}
}  // namespace nfs::frontend
