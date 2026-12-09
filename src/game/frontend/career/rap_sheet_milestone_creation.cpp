#include "game/frontend/widgets/array_scroller.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/career/rap_sheet_milestones.h"
#include "game/frontend/career/milestone_icons.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void* self);
}
namespace nfs::frontend {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using Tag51f310Fn = unsigned NFS_THISCALL(const void* self);
using Text51f310Fn = unsigned NFS_THISCALL(void* self, unsigned tag);
using Ctor51f310Fn = void NFS_THISCALL(void* self, unsigned icon, unsigned text);
}  // namespace

// The milestone answer sets flags with XOR; the speed trap answer leaves them.
__attribute__((naked)) MilestoneRowKind NFS_THISCALL MilestoneRow::MilestoneKind(const MilestoneRow*) {
    asm volatile("xor %eax, %eax\n\tret");
}

MilestoneRowKind NFS_THISCALL MilestoneRow::SpeedTrapKind(const MilestoneRow*) {
    return MilestoneRowKind::SpeedTrap;
}

// 0x51F310 (165B): the milestone variant allocates only 0x1C bytes.
// The speedTrap tail of the shared row view is neither initialized nor read.
// Keep the two database lookups separate: the tag/text callbacks precede icon.
void MilestoneRow::InitializeMilestone(void* milestone) {
    const unsigned key = At<unsigned>(milestone, 0x0);
    const unsigned tag =
        ::nfs::Named<Tag51f310Fn>(&::nfs::attrib::GMilestone_GetLocalizationTag)(milestone);
    const unsigned text = ::nfs::CodeAt<Text51f310Fn>(0x0057fe40u)(
        NFS_OBJ(bss_0091CF90, .field_00), tag);
    void* const profile = NFS_OBJ(bss_0091CF90, .field_00);
    (void)profile;
    const unsigned icon = MilestoneIconHash(key, 1);
    ::nfs::CodeAt<Ctor51f310Fn>(0x005881c0u)(this, icon, text);
    this->milestone = milestone;
    table = reinterpret_cast<const MilestoneRowTable*>(NFS_AT(rdata_0089C3A4));
}

// Preserve the current source's normal policy, including attaching null on
// allocation failure. Its recorded FuncInfo 0x8D0984 is not an unwind proof.
void NFS_THISCALL RapSheetMilestonesScreen::AddMilestone(
    RapSheetMilestonesScreen* self, void* milestone) {
    auto* item = static_cast<MilestoneRow*>(::nfs::memory::runtime::Allocate(0x1cu));
    if (item != nullptr) {
        item->InitializeMilestone(milestone);
    } else {
        item = nullptr;
    }
    self->milestones.AppendDatum(item);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0051f260, nfs::frontend::MilestoneRow::MilestoneKind);
NFS_DIAGNOSTIC_CODE(0x0051f260, nfs::frontend::MilestoneRow::MilestoneKind);
NFS_BIND_CODE(0x0051f2d0, nfs::frontend::MilestoneRow::SpeedTrapKind);
NFS_DIAGNOSTIC_CODE(0x0051f2d0, nfs::frontend::MilestoneRow::SpeedTrapKind);
NFS_BIND_CODE(0x0051f310, nfs::frontend::RapSheetMilestonesScreen::AddMilestone);
NFS_DIAGNOSTIC_CODE(0x0051f310, nfs::frontend::RapSheetMilestonesScreen::AddMilestone);
