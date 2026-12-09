#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// Mode factory 0x570660 allocates 0x148 bytes for constructor 0x549280.
struct __attribute__((may_alias)) CareerMainScreen {
    IconScrollerMenu menu;

    CareerMainScreen* Initialize(void* setup);
    void Destroy();
    CareerMainScreen* Delete(const volatile unsigned& flags);
    static CareerMainScreen* Create(void* const volatile& setupCell);
    void BuildMenu();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Construction;
    struct Allocation;
    struct Choice;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void AppendChoice(const Choice& choice);
    void BuildChoices();
    void PublishTotals(const char* percentSuffix);
    void ClearPlayerMaster();
    void PrepareSelectedRace();
    void ReturnToGarage(volatile unsigned& message, volatile unsigned& first,
                        volatile unsigned& second, volatile unsigned& third);
};
static_assert(sizeof(CareerMainScreen) == 0x148);
static_assert(offsetof(CareerMainScreen, menu) == 0);
}  // namespace nfs::frontend
