#pragma once

#include <cstddef>
#include "game/frontend/screens/uiwidgetmenu.h"

namespace nfs::frontend {

// Native registration screen: factory 535680 allocates 0x12c bytes; table 89dc58.
// The following table 89dc68 belongs to the separate account-options screen.
struct __attribute__((may_alias)) OnlineAccountRegistrationScreen {
    UIWidgetMenu menu;
    unsigned userNameRow;
    unsigned emailRow;

    OnlineAccountRegistrationScreen* Initialize(void* setup);
    void Destroy();
    OnlineAccountRegistrationScreen* Delete(const volatile unsigned char* flags);
    static OnlineAccountRegistrationScreen* Create(const volatile unsigned& setup);
    void BuildRows(volatile unsigned* recordCell);
    bool ValidateEnteredFields(const volatile unsigned* recordCell);
    void HandleMessage(volatile unsigned* arguments);

private:
    struct Lifetime;
    struct Allocation;
    static void ConstructBody(void* payload);
    static void ReleaseBase(void* payload);
    static void AllocateBody(void* payload);
    static void ReleaseAllocation(void* payload);
    void NotifySelectedInput();
    void ConfirmRegistration(void* payload);
    void RememberSelectedText();
    void SettleTransition();
    void ApplyPointerSelection(volatile unsigned* arguments);
};

static_assert(sizeof(OnlineAccountRegistrationScreen) == 0x12c);
static_assert(offsetof(OnlineAccountRegistrationScreen, userNameRow) == 0x124);
static_assert(offsetof(OnlineAccountRegistrationScreen, emailRow) == 0x128);

}  // namespace nfs::frontend
