#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) RankingWidgetRow {
    unsigned table;
    unsigned char unk_04[0x10];
    void* rank;
    void* player;
    void* vehicle;
    void* time;
};
static_assert(sizeof(RankingWidgetRow) == 0x24);
static_assert(offsetof(RankingWidgetRow, rank) == 0x14);
struct __attribute__((may_alias)) RankingValueRow {
    unsigned table;
    unsigned char unk_04[0x14];
    unsigned rank;
    unsigned playerName;
    unsigned carName;
    unsigned valueBits;
};
static_assert(sizeof(RankingValueRow) == 0x28);
static_assert(offsetof(RankingValueRow, valueBits) == 0x24);

// Factory 0x5712C0 allocates 0xE8 bytes, with two independent table views.
struct __attribute__((may_alias)) RapSheetRankingsScreen {
    BaseScreen base;
    ArrayScroller rankings;
    unsigned statistic;
    unsigned playerRank;

    RapSheetRankingsScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetRankingsScreen* Delete(const volatile unsigned& flags);
    static RapSheetRankingsScreen* Create(void* const& setupCell);
    void RebuildRows();
    void PublishPage();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct WidgetConstruction;
    struct Allocation;
    struct RankingConstruction;
    static void ConstructBody(void*);
    static void Unwind(void*);
    static void ConstructWidgetRow(void*);
    static void ReleaseWidgetRow(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    static void BuildRankingRows(void*);
    static void ReleaseRankingRows(void*);
    void BuildWidgetRows(volatile unsigned& rowCell);
    void* FindWidget(const char* package, unsigned key);
    unsigned SelectCollection(unsigned& title);
};
static_assert(sizeof(RapSheetRankingsScreen) == 0xE8);
static_assert(offsetof(RapSheetRankingsScreen, rankings) == 0x2C);
static_assert(offsetof(RapSheetRankingsScreen, statistic) == 0xE0);
static_assert(offsetof(RapSheetRankingsScreen, playerRank) == 0xE4);
}  // namespace nfs::frontend
