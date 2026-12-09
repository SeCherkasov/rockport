#pragma once
#include "game/frontend/garage/heat_rating.h"
#include "game/frontend/widgets/heat_level_numeric.h"

namespace nfs::frontend {
// Ownership and nonnumeric package work remain with the live screen.
struct CustomizeHeatPublication {
    virtual ~CustomizeHeatPublication() = default;
    virtual void Begin(void* screen) = 0;
    virtual void Hide(void* screen, void* indicator) = 0;
    virtual void Finish(void* screen) = 0;
};
struct CustomizeHeatScreen {
    void* screen;
    HeatLevelMeterState& meter;
    GarageHeatRating& rating;
    CustomizeHeatPublication& publication;
    void Refresh();
    void Bind(const char* package);
};
// The counter is an integer, including values outside binary32's exact range.
int GarageTradeInPrice(const volatile int* score);
struct GarageTradeInNode { const volatile int* volatile score; };

#if defined(__i386__)
CustomizeHeatPublication& LegacyCustomizeHeatPublication();
#endif
} // namespace nfs::frontend
