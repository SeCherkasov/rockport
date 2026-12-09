#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) InfractionWidgetRow {
    unsigned table;
    unsigned char unk_04[0x10];
    void* category;
    void* outstanding;
    void* total;
};
static_assert(sizeof(InfractionWidgetRow) == 0x20);
static_assert(offsetof(InfractionWidgetRow, category) == 0x14);
struct __attribute__((may_alias)) InfractionCountRow {
    unsigned table;
    unsigned char unk_04[0x14];
    unsigned categoryName;
    unsigned selectedCount;
    unsigned totalCount;
};
static_assert(sizeof(InfractionCountRow) == 0x24);
static_assert(offsetof(InfractionCountRow, categoryName) == 0x18);

// Factory 0x571080 allocates 0xE4 bytes; the list has its own table at +0x2C.
struct __attribute__((may_alias)) RapSheetInfractionsScreen {
    BaseScreen base;
    ArrayScroller infractions;
    unsigned char showOutstanding;
    unsigned char unk_E1[3];

    RapSheetInfractionsScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetInfractionsScreen* Delete(const volatile unsigned& flags);
    static RapSheetInfractionsScreen* Create(void* const& setupCell);
    void RebuildRows();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct WidgetConstruction;
    struct CountConstruction;
    struct Allocation;
    static void ConstructBody(void*);
    static void Unwind(void*);
    static void ConstructWidgetRow(void*);
    static void ReleaseWidgetRow(void*);
    static void ConstructCountRow(void*);
    static void ReleaseCountRow(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void BuildWidgetRows(volatile unsigned& rowCell);
    void* FindTextWidget(const char* package, unsigned key);
};
static_assert(sizeof(RapSheetInfractionsScreen) == 0xE4);
static_assert(offsetof(RapSheetInfractionsScreen, infractions) == 0x2C);
static_assert(offsetof(RapSheetInfractionsScreen, showOutstanding) == 0xE0);
}  // namespace nfs::frontend
