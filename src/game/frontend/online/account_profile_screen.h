#pragma once

#include <cstddef>
#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {

// Factory 5356e0 allocates 0x12c bytes; this screen owns table 89dc68.
struct __attribute__((may_alias)) OnlineAccountProfileScreen {
    UIWidgetMenu menu;
    unsigned char accepted;
    unsigned char unk_125[3];
    void* nameInput;

    OnlineAccountProfileScreen* Initialize(void* setup);
    void Destroy();
    OnlineAccountProfileScreen* Delete(const volatile unsigned char* flags);
    static OnlineAccountProfileScreen* Create(const volatile unsigned& setup);
    void BuildNameInput();
    void HandleMessage(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    struct InputConstruction;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    static void ConstructInput(void* payload);
    static void ReleaseInput(void* payload);
    static void RefreshAccountScreens();
    void RememberName();
    void AskToAccept(void* action);
    void AcceptName();
    void FinishSelection();
    void ApplyPointerSelection(volatile unsigned* arguments);
};
static_assert(sizeof(OnlineAccountProfileScreen) == 0x12c);
static_assert(offsetof(OnlineAccountProfileScreen, accepted) == 0x124);
static_assert(offsetof(OnlineAccountProfileScreen, nameInput) == 0x128);

}  // namespace nfs::frontend
