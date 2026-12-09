#pragma once

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"

namespace nfs::frontend {
struct __attribute__((may_alias)) CareerCounterWidgetRow {
    unsigned table;
    unsigned char unk_04[0x10];
    void* quantity;
    void* category;
    void* cash;
};
static_assert(sizeof(CareerCounterWidgetRow) == 0x20);
static_assert(offsetof(CareerCounterWidgetRow, quantity) == 0x14);

// Factory 0x571140 allocates 0xE0 bytes, including the list at +0x2C.
struct __attribute__((may_alias)) RapSheetCareerCountersScreen {
    BaseScreen base;
    ArrayScroller counters;

    RapSheetCareerCountersScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    RapSheetCareerCountersScreen* Delete(const volatile unsigned& flags);
    static RapSheetCareerCountersScreen* Create(void* const& setupCell);
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Lifetime;
    struct WidgetConstruction;
    struct Allocation;
    static void ConstructBody(void*);
    static void Unwind(void*);
    static void ConstructWidgetRow(void*);
    static void ReleaseWidgetRow(void*);
    static void AllocateBody(void*);
    static void ReleaseAllocation(void*);
    void BuildWidgetRows(volatile unsigned& rowCell);
    void* FindTextWidget(const char* package, unsigned key);
};
static_assert(sizeof(RapSheetCareerCountersScreen) == 0xE0);
static_assert(offsetof(RapSheetCareerCountersScreen, counters) == 0x2C);
}  // namespace nfs::frontend
