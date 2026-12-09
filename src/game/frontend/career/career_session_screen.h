#pragma once

#include "game/frontend/screens/icon_scroller_menu.h"

namespace nfs::frontend {
// The bit-8 mode-factory branch allocates 0x148 bytes for 0x549300.
struct __attribute__((may_alias)) CareerSessionScreen {
    IconScrollerMenu menu;

    CareerSessionScreen* Initialize(void* setup);
    void Destroy();
    CareerSessionScreen* Delete(const volatile unsigned& flags);
    static CareerSessionScreen* Create(void* const volatile& setupCell);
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
    void* AppendChoice(const Choice& choice);
    void ConfigureNavigation(void* finalChoice);
    void PublishPlayerName();
    void ResetSelection();
    void ReturnToMainMenu(volatile unsigned& message, volatile unsigned& first,
                          volatile unsigned& second, volatile unsigned& third);
};
static_assert(sizeof(CareerSessionScreen) == 0x148);
static_assert(offsetof(CareerSessionScreen, menu) == 0);
}  // namespace nfs::frontend
