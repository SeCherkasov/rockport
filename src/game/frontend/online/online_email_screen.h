#pragma once

#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {
// Factory 0x554130 allocates exactly the complete 0x124-byte menu object.
struct __attribute__((may_alias)) OnlineEmailEntryScreen {
    UIWidgetMenu menu;

    OnlineEmailEntryScreen* Initialize(void* setup);
    void Destroy();
    OnlineEmailEntryScreen* Delete(const volatile unsigned& flags);
    static OnlineEmailEntryScreen* Create(void* const volatile& setup);
    void BuildInput();
    void HandleMessage(volatile unsigned& message, volatile unsigned& first,
                       volatile unsigned& second, volatile unsigned& third);

private:
    struct Construction;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void FocusInput();
    void ValidateInput(void* target);
    void CommitInput();
    void ClearInput();
    void OpenInformationSharing(volatile unsigned& message, volatile unsigned& first,
                                volatile unsigned& second, volatile unsigned& third);
};
static_assert(sizeof(OnlineEmailEntryScreen) == 0x124);
static_assert(offsetof(OnlineEmailEntryScreen, menu) == 0);
}  // namespace nfs::frontend
