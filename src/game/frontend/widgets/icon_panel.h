#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/frontend/widgets/icon_panel_item.h"

namespace nfs::containers { struct RingLinks; }

namespace nfs::frontend {

// Observed 0x2c prefix. Ring element cleanup remains an external policy.
struct __attribute__((may_alias)) IconPanel {
    union { unsigned table; unsigned field_0; };
    union { void* firstLink; void* field_4; };
    union { void* lastLink; void* field_8; };
    union { void* selected; void* field_c; };
    union { void* masterElement; void* field_10; };
    union { void* hitRegion; void* field_14; };
    union { const char* collection; void* package; void* field_18; };
    union { void* context; const char* imagePrefix; const char* field_1c; };
    union { float spacing; unsigned spacingWord; float field_20; };
    union { unsigned nextImageIndex; unsigned field_24; };
    union { unsigned char wrap; unsigned char field_28; };
    union { unsigned char horizontal; unsigned char field_29; };
    union { unsigned char selectionDirty; unsigned char field_2a; };
    union { unsigned char inputLive; unsigned char field_2b; };

    void Initialize(const char* collection, const char* firstName, void* context,
                    const char* secondName, unsigned char wrap);
    void Destroy();
    __attribute__((noipa)) containers::RingLinks* DestroyWithReply();
    __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
    IconPanel* Delete(unsigned flags);

    IconPanelItem* First();
    bool IsFirst(const void* option);
    bool IsLast(const void* option);
    bool IsEnd(const void* option);
    __attribute__((noipa)) void ClearOptions();
    void* AddOption(IconPanelItem* option);
    __attribute__((noipa)) unsigned Scroll(int step);
    // Adjacent enabled option; reply is the native pointer-or-callback word.
    unsigned ScrollWithinBounds(int step) __attribute__((noipa, force_align_arg_pointer));
    unsigned ScrollWrapped(int step) __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL ScrollWithinBoundsEntry(IconPanel*, int)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL ScrollWrappedEntry(IconPanel*, int)
        __attribute__((naked, noipa));
    IconPanelItem* OptionAt(int index);
    int IndexOf(const void* option);
    void ForwardMessage(unsigned message, unsigned key, unsigned first,
                        unsigned second);
    __attribute__((noipa)) bool SetSelection(IconPanelItem* option);
    __attribute__((noipa)) bool PickUnderPointer();
    __attribute__((noipa)) void LayoutOptions();
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) LayoutInBox(
        IconPanel*, float width, float height);
    void AdvanceItemExtents(float* across, float* down);
    __attribute__((noipa)) void AdvanceAnimation();

    static IconPanel* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(IconPanel*, const char*, const char*, void*, const char*, unsigned char);
    static containers::RingLinks* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(void*);
    static IconPanel* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(IconPanel*, unsigned flags);
    static IconPanelItem* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FirstStorage(IconPanel*);
    static unsigned char NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        IsFirstStorage(IconPanel*, const void*);
    static unsigned char NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        IsLastStorage(IconPanel*, const void*);
    static bool NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        IsEndStorage(IconPanel*, const void*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ClearOptionsStorage(IconPanel*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ForwardMessageStorage(IconPanel*, unsigned, unsigned, unsigned, unsigned);
    static bool NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetSelectionStorage(IconPanel*, IconPanelItem*);
    static void* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AddOptionStorage(IconPanel*, void*);
    static IconPanelItem* NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        OptionAtStorage(IconPanel*, int);
    static int NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        IndexOfStorage(IconPanel*, const void*);
    static bool NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        PickUnderPointerStorage(IconPanel*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        LayoutOptionsStorage(IconPanel*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AdvanceItemExtentsStorage(IconPanel*, float*, float*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        AdvanceAnimationStorage(IconPanel*);
    static void NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        UpdateStorage(IconPanel*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ScrollNextStorage(IconPanel*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, no_icf, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ScrollPreviousStorage(IconPanel*);

private:
    static unsigned ScrollWithinBoundsIncoming(IconPanel*, const volatile int&)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ScrollWrappedIncoming(IconPanel*, const volatile int&)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned InvokeSelectionReply(IconPanel*, IconPanelItem*, unsigned table)
        __attribute__((naked, noipa));
    __attribute__((noipa)) IconPanel* DeleteBorrowed(const volatile unsigned char* flags);
    friend struct IconPanelLayoutEntries;
    IconPanelItem* BeginBoxLayout(volatile float* dimensions, const float* centre);
    unsigned ArrangeBoxItems(IconPanelItem* item, volatile float* cursor);
    __attribute__((noipa)) void* AddOptionArgument(void* const& option);
    __attribute__((noipa)) void ForwardMessageArguments(const unsigned& message, const unsigned& key,
                                 const unsigned& first, const unsigned& second);
    __attribute__((noipa)) void AdvanceItemExtentArguments(float*& across, float* const& down);
    __attribute__((noipa)) IconPanel* InitializeArguments(const char* const& collection,
                             const char* const& firstName, void* const& context,
                             const char* const& secondName,
                             const unsigned char& wrap);
};
static_assert(sizeof(IconPanel) == 0x2c);
static_assert(offsetof(IconPanel, table) == 0);
static_assert(offsetof(IconPanel, firstLink) == 4);
static_assert(offsetof(IconPanel, selected) == 0xc);
static_assert(offsetof(IconPanel, masterElement) == 0x10);
static_assert(offsetof(IconPanel, hitRegion) == 0x14);
static_assert(offsetof(IconPanel, collection) == 0x18);
static_assert(offsetof(IconPanel, context) == 0x1c);
static_assert(offsetof(IconPanel, spacingWord) == 0x20);
static_assert(offsetof(IconPanel, nextImageIndex) == 0x24);
static_assert(offsetof(IconPanel, wrap) == 0x28);
static_assert(offsetof(IconPanel, inputLive) == 0x2b);
}  // namespace nfs::frontend
