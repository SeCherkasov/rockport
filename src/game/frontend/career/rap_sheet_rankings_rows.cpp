#include "game/frontend/widgets/array_scroller.h"
#include "game/attrib/original_data/low_rdata.h"
#include "game/attrib/keys/pursuit_stat_names.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/frontend/language/language_services.h"
#include "game/frontend/career/rap_sheet_rankings_detail.h"

namespace nfs::frontend {
using namespace rankings_detail;
namespace {
constexpr unsigned kThreshold = 0xF9A7D5F7u;
constexpr unsigned kRival = 0x2C3C7FEBu;
void* Value(attrib::CollectionHandle& handle, unsigned key, int index, unsigned size) {
    void* value = attrib::GetValuePtr(&handle, key, index);
    if (value == nullptr) value = attrib::DefaultValuePtr(size);
    return value;
}
void SetRow(RankingValueRow* block, unsigned rank, unsigned player, unsigned car, unsigned bits) {
    auto& row = *static_cast<volatile RankingValueRow*>(block);
    row.table = NFS_AT(rdata_0089C308);
    row.rank = rank;
    row.playerName = player;
    row.carName = car;
    row.valueBits = bits;
}
}
unsigned RapSheetRankingsScreen::SelectCollection(unsigned& title) {
    const unsigned which = static_cast<volatile RapSheetRankingsScreen*>(this)->statistic;
    const char* text = nullptr;
    switch (which) {
    case 0:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::Duration() : ::nfs::attrib::pursuit_stat_names::DurationInPursuit();
        title = 0xD70811D1u;
        break;
    case 1:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::PoliceInvolved() : ::nfs::attrib::pursuit_stat_names::PoliceInPursuit();
        title = 0xC6113FCFu;
        break;
    case 2:
        text = LifetimeMode() != 0 ? Text(NFS_AT(copsDamagedStatName)) : ::nfs::attrib::pursuit_stat_names::PoliceDamagedInPursuit();
        title = 0x2A1815D9u;
        break;
    case 3:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::PoliceDestroyed() : ::nfs::attrib::pursuit_stat_names::PoliceDestroyedInPursuit();
        title = 0x189EAF7Bu;
        break;
    case 4:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::SpikeStripsDodged() : ::nfs::attrib::pursuit_stat_names::SpikeStripsDodgedInPursuit();
        title = 0xDCD6B9BAu;
        break;
    case 5:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::RoadblocksDodged() : ::nfs::attrib::pursuit_stat_names::RoadblocksDodgedInPursuit();
        title = 0x9EF589BEu;
        break;
    case 6:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::Helicopters() : ::nfs::attrib::pursuit_stat_names::HelicoptersInPursuit();
        title = 0x39A1413Cu;
        break;
    case 7:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::CostToState() : ::nfs::attrib::pursuit_stat_names::CostToStateInPursuit();
        title = 0xE34B2E6Fu;
        break;
    case 8:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::Infractions() : ::nfs::attrib::pursuit_stat_names::InfractionsInPursuit();
        title = 0xB3F963F8u;
        break;
    case 9:
        text = LifetimeMode() != 0 ? ::nfs::attrib::pursuit_stat_names::Bounty() : ::nfs::attrib::pursuit_stat_names::BountyInPursuit();
        title = 0x48B4B99Cu;
        break;
    default:
        title = 0;
        return 0;
    }
    return HashString(text);
}
struct RapSheetRankingsScreen::RankingConstruction {
    RapSheetRankingsScreen* screen;
    void* profile;
    attrib::CollectionHandle& collection;
    unsigned title;
    RankingValueRow* block = nullptr;
    int credit = 0;
    static void ReleasePlacementRow(void* payload) {
        auto& state = *static_cast<RankingConstruction*>(payload);
        state.credit = 0;
        ReleasePlacement(state.block);
    }
};
void RapSheetRankingsScreen::ReleaseRankingRows(void* payload) {
    auto& state = *static_cast<RankingConstruction*>(payload);
    if (state.credit > 0) {
        platform::RunWithRuntimeCleanup(RankingConstruction::ReleasePlacementRow, ReleaseRankingRows, payload);
    }
    if (state.credit == 0) {
        state.credit = -1;
        ::nfs::attrib::HandleRelease(&state.collection);
    }
}
void RapSheetRankingsScreen::BuildRankingRows(void* payload) {
    auto& state = *static_cast<RankingConstruction*>(payload);
    auto* const screen = state.screen;
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(screen);
    if (state.collection.collection != nullptr && attrib::ValueCount<kThreshold>(&state.collection) == 15) {
        attrib::ValueCount<kThreshold>(&state.collection);
        const unsigned rank = fields.playerRank;
        const unsigned playerRow = rank - 1u;
        const unsigned count = 15u + (rank == 16 ? 1u : 0u);
        unsigned shift = 0;
        for (unsigned row = 0; row < count; ++row) {
            if (row == playerRow) {
                const unsigned char lifetime = LifetimeMode();
                unsigned which = fields.statistic;
                unsigned name = 0;
                unsigned raw;
                if (lifetime != 0) {
                    raw = attrib::CareerPursuitScores_GetValue(Field(state.profile, 0x9C24), which);
                } else {
                    name = GetFECarNameHashFromFEKey(At<void*>(state.profile, 0x9C44u + which * 8u));
                    which = fields.statistic;
                    raw = At<unsigned>(state.profile, 0x9C48u + which * 8u);
                }
                // Native FILD precedes the fresh statistic test; round to F32 only here.
                long double wide = static_cast<long double>(std::bit_cast<int>(raw));
                asm volatile("" : "+t"(wide) : : "memory");
                if (fields.statistic == 0) wide *= Global<float>(NFS_AT(sharedQuarterMillisecond));
                volatile float rounded = static_cast<float>(wide);
                const float shown = rounded;
                const unsigned bits = std::bit_cast<unsigned>(shown);
                state.block = static_cast<RankingValueRow*>(memory::runtime::Allocate(0x28));
                state.credit = 1;
                if (state.block != nullptr) {
                    const unsigned freshRank = fields.playerRank;
                    Construct_5881c0(state.block, nullptr, nullptr);
                    SetRow(state.block, freshRank, 1, name, bits);
                }
                state.credit = 0;
                screen->rankings.AppendDatum(state.block);
                shift -= 1u;
            } else {
                const int index = std::bit_cast<int>(row + shift);
                const int rival = *static_cast<volatile signed char*>(Value(state.collection, kRival, index, 1));
                const unsigned name = str::HashFormatted(Text(NFS_AT(rdata_0089D584)), rival);
                unsigned car = 0;
                if (LifetimeMode() == 0) {
                    const int again = *static_cast<volatile signed char*>(Value(state.collection, kRival, index, 1));
                    car = str::HashFormatted(Text(NFS_AT(rdata_0089D568)), again);
                }
                state.block = static_cast<RankingValueRow*>(memory::runtime::Allocate(0x28));
                state.credit = 2;
                if (state.block != nullptr) {
                    const unsigned bits = *static_cast<volatile unsigned*>(Value(state.collection, kThreshold, index, 4));
                    Construct_5881c0(state.block, nullptr, nullptr);
                    SetRow(state.block, row + 1u, name, car, bits);
                }
                state.credit = 0;
                screen->rankings.AppendDatum(state.block);
            }
        }
        screen->rankings.ScrollToIndex(0);
        const unsigned freshRank = fields.playerRank;
        const unsigned visible = static_cast<unsigned>(fields.rankings.visibleCount);
        unsigned steps = freshRank - visible + 4u;
        while (std::bit_cast<int>(steps) > 0) {
            screen->rankings.ScrollVertical(1);
            steps -= 1u;
        }
    }
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(fields.base.packageName), 0x8224E17Cu, state.title);
    screen->PublishPage();
    using Refresh = void NFS_THISCALL(void*);
    auto* const refresh = At<Refresh*>(Pointer(fields.rankings.table), 8);
    refresh(&screen->rankings);
    state.credit = -1;
    attrib::HandleRelease(&state.collection);
}
void RapSheetRankingsScreen::RebuildRows() {
    rankings.ClearData();
    void* const profile = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
    auto& fields = *static_cast<volatile RapSheetRankingsScreen*>(this);
    const unsigned which = fields.statistic;
    const unsigned char lifetime = LifetimeMode();
    fields.playerRank = static_cast<unsigned>(attrib::PursuitLevelOfStat_5a3c30(
        Field(profile, 0x90E0), std::bit_cast<int>(which), lifetime));
    unsigned title;
    const unsigned key = SelectCollection(title);
    attrib::CollectionHandle collection;
    attrib::CollectionHandle::BindFrontend(&collection, key);
    RankingConstruction state{this, profile, collection, title};
    platform::RunWithRuntimeCleanup(BuildRankingRows, ReleaseRankingRows, &state);
}
}  // namespace nfs::frontend
