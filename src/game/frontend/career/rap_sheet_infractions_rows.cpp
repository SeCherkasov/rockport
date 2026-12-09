#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/rap_sheet_infractions_detail.h"

namespace nfs::frontend {
using namespace infractions_detail;
namespace {
struct Category {
    unsigned mask;
    unsigned name;
};
constexpr Category kCategories[] = {
    {0x01, 0x676B575C}, {0x02, 0x81705AC5}, {0x04, 0x0E9D1CB6}, {0x08, 0x1536B1FA},
    {0x10, 0xAAF89AB3}, {0x20, 0x706C0F0D}, {0x40, 0xAD524B30}, {0x80, 0xF9748B0B},
};
}
struct RapSheetInfractionsScreen::CountConstruction {
    InfractionCountRow* block;
    unsigned name;
    unsigned selected;
    unsigned total;
    bool credited = true;
};
void RapSheetInfractionsScreen::ReleaseCountRow(void* payload) {
    auto& state = *static_cast<CountConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetInfractionsScreen::ConstructCountRow(void* payload) {
    auto& state = *static_cast<CountConstruction*>(payload);
    if (state.block != nullptr) {
        Construct_5881c0(state.block, nullptr, nullptr);
        auto& row = *static_cast<volatile InfractionCountRow*>(state.block);
        row.table = NFS_AT(rdata_0089C2BC, 4);
        row.categoryName = state.name;
        row.selectedCount = static_cast<unsigned short>(state.selected);
        row.totalCount = static_cast<unsigned short>(state.total);
    }
    state.credited = false;
}
void RapSheetInfractionsScreen::RebuildRows() {
    infractions.ClearData();
    void* const profile = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    void* const counters = Field(profile, 0x414);
    auto& fields = *static_cast<volatile RapSheetInfractionsScreen*>(this);
    for (const auto& category : kCategories) {
        const unsigned first = static_cast<unsigned>(TotalForMask_5903b0(counters, category.mask, fields.showOutstanding));
        const unsigned second = static_cast<unsigned>(TotalForMask_5903b0(counters, category.mask, fields.showOutstanding == 0 ? 1 : 0));
        const unsigned total = first + second;
        auto* const block = static_cast<InfractionCountRow*>(memory::runtime::Allocate(0x24));
        CountConstruction state{block, category.name, first, total};
        platform::RunWithRuntimeCleanup(ConstructCountRow, ReleaseCountRow, &state);
        infractions.AppendDatum(block);
    }
    const unsigned title = fields.showOutstanding == 0 ? 0x6A1151D1u : 0xC225D554u;
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields.base.packageName), 0x9D974DF3u, title);
    const unsigned table = fields.infractions.table;
    auto* const refresh = reinterpret_cast<void NFS_THISCALL(*)(void*)>(At<unsigned>(Pointer(table), 8));
    refresh(&infractions);
}
}  // namespace nfs::frontend
