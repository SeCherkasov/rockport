#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

// MenuZoneTrigger, counted from the start of the object. The constructor
// (0x005A0530) puts the primary table 0x008A2524 at +0x0 and the secondary
// table 0x008A24F8 at +0x30. 0x0057BBC0 (slot 1 of 0x008A2524) gets the
// start; 0x00569050, 0x0057BD10, 0x0057BDE0, 0x0057BEA0 (slots of
// 0x008A24F8) get this+0x30 and step back to it. The size is not known. A
// field is declared only where every body reads it as one type; the rest
// stay At<> (+0x44 is read as a name and written as a word; +0x48 is also
// cleared as a word by 0x0057BEA0).
// Further offsets (+0x0, +0x18, +0x1C, +0x20, +0x24, +0x28, +0x30, +0x34,
// +0x38) are from the body at 0x005A0530.
struct __attribute__((may_alias)) MenuZoneTrigger {
    unsigned field_0;
    unsigned char pad_4[0xc];
    union { void* package; void* field_10; };
    unsigned char pad_14[0x4];
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned char field_28;
    unsigned char pad_29[0x7];
    unsigned field_30;
    void* field_34;
    void* field_38;
    union { void* icon; void* field_3c; };
    union { void* alternateIcon; void* field_40; };
    union { unsigned selectionKey; unsigned char pad_44[0x4]; };
    union { void* activity; void* field_48; };
    union { unsigned char pulseRequested; unsigned char field_4c; };
    union { unsigned char selectionActive; unsigned char field_4d; };
    unsigned char pad_4e[0x2];
    union { unsigned selectionStamp; unsigned field_50; };

    // These entries receive the secondary interface at object +0x30.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) AcceptActivity(
        void* state, void* activity);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) SelectSafehouse(
        void* state, int key);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) ClearSelection(
        void* state);

    static MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa)) Construct(
        MenuZoneTrigger* self, void* owner, const char* screen, void* unused);
    static const char* PrepareChildList(MenuZoneTrigger* self, const char* screen)
        __attribute__((noipa, force_align_arg_pointer));
    MenuZoneTrigger* InitializeBorrowed(const char* screen, volatile unsigned* incoming,
        volatile unsigned* stage, volatile unsigned* savedSelf)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Destroy(
        MenuZoneTrigger* self);
    static MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa)) Delete(
        MenuZoneTrigger* self, unsigned flags);
    static MenuZoneTrigger* NFS_THISCALL __attribute__((naked, noipa)) DeleteSecondary(
        void* state, unsigned flags);
    unsigned DestroyBorrowed(volatile unsigned* stage, volatile unsigned* savedSelf)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) RequestEventInfo(
        void* state, void* argument);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) RequestZoneInfo(
        void* state, void* unused);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) RequestAction(void* state);
    unsigned RequestEventBorrowed(volatile unsigned* incoming, volatile unsigned* stage,
        volatile unsigned* allocation, volatile unsigned* outgoing) __attribute__((noipa, force_align_arg_pointer));
    unsigned RequestActionBorrowed(volatile unsigned* stage, volatile unsigned* allocation, volatile unsigned* outgoing)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned long long ClassifyRequestedShop();
    static unsigned NFS_THISCALL IsManagerField1960Empty(void* state);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) IsPlayerInside(void* state);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) IsType(void* state, const char* name);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) RequestPulse(void* state);

    struct UpdateResult { unsigned value; bool playNotice; };
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Update(
        MenuZoneTrigger* self, void* unused);
    UpdateResult AdvancePresentation(unsigned initialWord, volatile int* elapsed);

    unsigned AcceptActivitySelection(void* heldIcon, void* activity);
    unsigned SelectSafehouseSelection(void* heldIcon, int key);

private:
    struct EventRequest;
    struct ActionRequest;
    static void BuildEventRequest(void* payload);
    static void ReleaseEventRequest(void* payload);
    static void BuildActionRequest(void* payload);
    static void ReleaseActionRequest(void* payload);
    unsigned long long PublishCustomizationRecord(volatile unsigned* outgoing);
    struct Destruction;
    void UnbindPresentation(Destruction& work);
    unsigned DrainChildren(Destruction& work);
    static void DestroyPresentation(void* payload);
    static void FinishBaseOnUnwind(void* payload);
    struct Construction;
    void InitializePresentation(Construction& work);
    void ResolvePresentationResources();
    static void ConstructPresentation(void* payload);
    static void ReleaseConstructionStage(void* payload);
    static void UnwindConstruction(void* payload);
    UpdateResult FinishPresentation(void* heldIcon, unsigned childKey,
                                    unsigned value);
    void AnimateSelection(void* heldIcon);
    unsigned ApplySelectionTexture(unsigned texture);
};

static_assert(offsetof(MenuZoneTrigger, field_0) == 0x0);
static_assert(offsetof(MenuZoneTrigger, field_10) == 0x10);
static_assert(offsetof(MenuZoneTrigger, field_18) == 0x18);
static_assert(offsetof(MenuZoneTrigger, field_1c) == 0x1c);
static_assert(offsetof(MenuZoneTrigger, field_20) == 0x20);
static_assert(offsetof(MenuZoneTrigger, field_24) == 0x24);
static_assert(offsetof(MenuZoneTrigger, field_28) == 0x28);
static_assert(offsetof(MenuZoneTrigger, field_30) == 0x30);
static_assert(offsetof(MenuZoneTrigger, field_34) == 0x34);
static_assert(offsetof(MenuZoneTrigger, field_38) == 0x38);
static_assert(offsetof(MenuZoneTrigger, field_3c) == 0x3c);
static_assert(offsetof(MenuZoneTrigger, field_40) == 0x40);
static_assert(offsetof(MenuZoneTrigger, selectionKey) == 0x44);
static_assert(offsetof(MenuZoneTrigger, field_48) == 0x48);
static_assert(offsetof(MenuZoneTrigger, field_4c) == 0x4c);
static_assert(offsetof(MenuZoneTrigger, field_4d) == 0x4d);
static_assert(offsetof(MenuZoneTrigger, field_50) == 0x50);

}  // namespace nfs::frontend
