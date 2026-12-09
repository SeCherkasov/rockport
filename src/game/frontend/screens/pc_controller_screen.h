#pragma once

#include "core/original.h"

#include "game/frontend/screens/base_screen.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/widgets/scrollerslot.h"
#include "game/input/bindings/action_binding_runtime.h"

namespace nfs::frontend {

void ReturnFromGamepadOptions(bool inRace);

// Borrowed row prefixes. Native constructors and list destructors own the
// links and remaining prefix words; the screen supplies only these tails.
struct __attribute__((may_alias)) BindingWidgetRow {
    ScrollerSlot slot;
    void* bindingText;
};
struct __attribute__((may_alias)) BindingDatum {
    ScrollerSlot slot;
    char caption[0x104];
    unsigned actionHash;
};
struct BindingPair {
    input::Binding primary;
    input::Binding secondary;
};

// Observed prefix, not an allocation-size claim. Legacy names view the same
// BaseScreen/ArrayScroller storage, never separately owned objects.
struct __attribute__((may_alias)) PCControllerScreen {
    union {
        BaseScreen base;
        struct { unsigned char unk_00[0x10]; void* field_10; unsigned char unk_14[0x18]; };
    };
    union {
        ArrayScroller scroller;
        struct {
            unsigned char unk_2c[0x10];
            unsigned char field_3c;
            unsigned char unk_3d[0xf];
            int field_4c;
            int field_50;
            unsigned char unk_54[0x8c];
        };
    };
    union { unsigned char inRace; unsigned char field_e0; };
    union { unsigned char capturing; unsigned char field_e1; };
    unsigned char unk_e2[2];
    union { unsigned deviceKind; unsigned field_e4; };
    union { BindingPair bindings[19]; unsigned char pad_e8[0x1c8]; };
    union { unsigned char savedPadOption; unsigned char field_2b0; };

    // Factory571D00 allocates2B4; the existing observed prefix stays unchanged.
    static PCControllerScreen* __attribute__((naked, noipa)) Create(void* setup);
    static PCControllerScreen* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        InitializeStorage(PCControllerScreen* screen, void* setup);
    // Whole derived teardown forwards the accepted base physical reply.
    static void* NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
        Destroy(PCControllerScreen* screen);
    static PCControllerScreen* NFS_THISCALL __attribute__((naked, noipa))
        Delete(PCControllerScreen* screen, unsigned flags);
    static PCControllerScreen* NFS_THISCALL __attribute__((naked, noipa))
        DeleteFromScroller(ArrayScroller* scroller, unsigned flags);
    void BuildBindingWidgets();
    unsigned SnapshotAndBuildRows();
    unsigned RefreshBindingRows();
    bool BindingsMatch();
    unsigned CompareBindings();
    unsigned CommitBindings();
    unsigned RestoreDefaults();
    unsigned HighlightSelection();
    unsigned SyncDeviceMode();
    void ToggleBindingCapture();
    unsigned RefreshDeviceFooter();
    void HandleMessage(unsigned message, unsigned second, unsigned third, unsigned fourth);

private:
    static PCControllerScreen* __attribute__((noipa, force_align_arg_pointer))
        DeleteFromFlags(PCControllerScreen* screen, const volatile unsigned char& flags);
    struct Construction;
    struct Creation;
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructController(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) ReleaseController(void*);
    void PublishControllerIdentity(void* setup);
    void InitializeCaptureState();
    static PCControllerScreen* __attribute__((noipa, force_align_arg_pointer))
        CreateArguments(void* const volatile* setup);
    static void __attribute__((noipa, force_align_arg_pointer)) ConstructAllocation(void*);
    static void __attribute__((noipa, force_align_arg_pointer)) ReleaseAllocation(void*);
    void AppendBindingDatum(unsigned action, int primary);
    void AppendGamepadOptionsRows();
    bool IsGamepadOptionsSelected();
    void OpenGamepadOptions();
    void UpdateKeyboardWidgets();
    void UpdateDirtyFlag();
    void LeaveScreen();
    void ConfirmChanges();
    void ShowDefaultsDialog();
    void ConstructRaceMessage();
    const char* DialogShell();
};

static_assert(sizeof(BindingWidgetRow) == 0x1c);
static_assert(offsetof(BindingWidgetRow, slot) + offsetof(ScrollerSlot, field_14) == 0x14);
static_assert(offsetof(BindingWidgetRow, bindingText) == 0x18);
static_assert(sizeof(BindingDatum) == 0x120);
static_assert(offsetof(BindingDatum, caption) == 0x18);
static_assert(offsetof(BindingDatum, actionHash) == 0x11c);
static_assert(sizeof(BindingPair) == 0x18);
static_assert(offsetof(PCControllerScreen, base) == 0);
static_assert(offsetof(PCControllerScreen, scroller) == 0x2c);
static_assert(offsetof(PCControllerScreen, field_10) == 0x10);
static_assert(offsetof(PCControllerScreen, field_3c) == 0x3c);
static_assert(offsetof(PCControllerScreen, field_4c) == 0x4c);
static_assert(offsetof(PCControllerScreen, field_50) == 0x50);
static_assert(offsetof(PCControllerScreen, inRace) == 0xe0);
static_assert(offsetof(PCControllerScreen, capturing) == 0xe1);
static_assert(offsetof(PCControllerScreen, deviceKind) == 0xe4);
static_assert(offsetof(PCControllerScreen, bindings) == 0xe8);
static_assert(offsetof(PCControllerScreen, savedPadOption) == 0x2b0);

}  // namespace nfs::frontend
