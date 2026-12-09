#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"
#include <cstddef>

namespace nfs::frontend {

// Existing table8A0EF0 owner; factory58DA20 proves the complete 0x15c extent.
// The copied record spans +30..+157. Only demonstrated field roles are named.
struct __attribute__((may_alias)) InfoScreen {
    BaseScreen base;
    unsigned char field_2c;
    unsigned char unk_2d[3];
    unsigned titleKey;
    char titleText[0x100];
    unsigned firstLineKey;
    void* firstAction;
    unsigned secondLineKey;
    void* secondAction;
    void* fallbackAction;
    unsigned currentButton;
    int secondActionSelected;
    unsigned unk_150;
    const char* destinationName;
    void* pendingAction;

    static InfoScreen* __attribute__((naked, noipa)) Create(void* setup);
    static InfoScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Construct(InfoScreen* self, void* setup);
    static void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(InfoScreen* self);
    static InfoScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(InfoScreen* self, unsigned flags);
    // Table8A0EF0 message seat: four public words, formal void, RET16.
    static void NFS_THISCALL __attribute__((naked, noipa))
        HandleMessage(InfoScreen* self, unsigned message, void* payload, void*, void*);
private:
    static void __attribute__((noipa, force_align_arg_pointer))
        RouteBorrowed(InfoScreen* self, const volatile unsigned& message,
                      void* const volatile& payload);
    void RouteMessage(const volatile unsigned& message, void* const volatile& payload);
    void DispatchPendingAction(void* pending);
    void ChooseButtonAction(void* button);
    void RefreshButtonSelection(void* const volatile& payload);
    struct Lifetime;
    static InfoScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);
    static InfoScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(InfoScreen* self, const volatile unsigned char& flags);
    void ResetState();
    void PublishTitleAndButtons();
};
static_assert(sizeof(InfoScreen) == 0x15c);
static_assert(offsetof(InfoScreen, base) == 0);
static_assert(offsetof(InfoScreen, field_2c) == 0x2c);
static_assert(offsetof(InfoScreen, titleKey) == 0x30);
static_assert(offsetof(InfoScreen, titleText) == 0x34);
static_assert(offsetof(InfoScreen, firstLineKey) == 0x134);
static_assert(offsetof(InfoScreen, firstAction) == 0x138);
static_assert(offsetof(InfoScreen, secondLineKey) == 0x13c);
static_assert(offsetof(InfoScreen, secondAction) == 0x140);
static_assert(offsetof(InfoScreen, fallbackAction) == 0x144);
static_assert(offsetof(InfoScreen, currentButton) == 0x148);
static_assert(offsetof(InfoScreen, secondActionSelected) == 0x14c);
static_assert(offsetof(InfoScreen, unk_150) == 0x150);
static_assert(offsetof(InfoScreen, destinationName) == 0x154);
static_assert(offsetof(InfoScreen, pendingAction) == 0x158);
}  // namespace nfs::frontend
