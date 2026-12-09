#pragma once

#include "core/original.h"
#include "game/frontend/widgets/fe_scroll_bar.h"

#include <bit>
#include <cstddef>

namespace nfs::containers { struct RingLinks; }

namespace nfs::frontend {
// Observed prefix of a scrolling collection. The embedded ring heads keep
// distinct external element-cleanup policies.
struct __attribute__((may_alias)) ArrayScroller {
    struct RingHead { void* next; void* previous; };
    union { unsigned table; unsigned field_0; };
    union { unsigned char selectionChanged; unsigned char field_4; };
    unsigned char pad_5[3];
    union {
        RingHead rows;
        struct { void* field_8; unsigned char pad_c[4]; };
    };
    union {
        RingHead data;
        struct { void* field_10; unsigned char pad_14[4]; };
    };
    union { void* selected; void* field_18; };
    union { int firstVisible; int field_1c; };
    union { int columnStride; int field_20; };
    union { int visibleCount; int field_24; };
    union { unsigned languageHash; unsigned field_28; };
    union { void* packageName; void* field_2c; };
    union { void* packageNode; void* field_30; };
    union {
        FEScrollBar scrollbar;
        struct { unsigned char pad_34[0x58]; int field_8c; };
    };
    union { void* region; void* field_90; };
    union { unsigned char selectionLayout; unsigned char field_94; };
    unsigned char pad_95[3];
    union { unsigned scriptTable; unsigned field_98; };
    union { unsigned greyHash; unsigned field_9c; };
    union { unsigned initHash; unsigned field_a0; };
    union { unsigned highlightHash; unsigned field_a4; };
    union { unsigned unhighlightHash; unsigned field_a8; };
    union { unsigned activationMessage; unsigned field_ac; };
    union { unsigned char activateOnPress; unsigned char field_b0; };
    unsigned char unk_b1[3];

    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) Initialize(const char* name, unsigned stride, unsigned count, char style);
    containers::RingLinks* __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) Destroy();
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) SelectDatum(void* datum, unsigned first);
    void __attribute__((optimize("no-optimize-sibling-calls"))) UpdateScrollBar();
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollWindow(int direction);
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) Update();
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ClearData();
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) AppendDatum(void* datum);
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollVertical(int direction);
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollHorizontal(int direction);
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollToIndex(int index);
    void __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) Refresh();
    void HandleMessage(unsigned message, void* payload, unsigned third,
                       unsigned fourth);
    int __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) SelectedIndex();
    int __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) SnapWindow(int value, int start);
    void* __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) DatumAt(int index);

    // Callback replies remain raw words; they are not pointer/status values.
    unsigned __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) RefreshWithReply();
    unsigned __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollHorizontalWithReply(unsigned stepWord);
    unsigned __attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) ScrollVerticalWithReply(int direction);
    unsigned __attribute__((optimize("no-optimize-sibling-calls"))) UpdateWithReply();

    // Incoming EAX is observable on the no-listener/default native path.
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        DispatchStorage(ArrayScroller*, unsigned message, void* payload,
                        unsigned third, unsigned fourth);

    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        DispatchFromOwner(void*, unsigned message, unsigned payload,
                          unsigned third, unsigned fourth);
    static unsigned NFS_THISCALL __attribute__((naked, noipa))
        DispatchFromBinding(ArrayScroller*, unsigned message, void* payload,
                            unsigned third, unsigned fourth);

    static ArrayScroller* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(ArrayScroller*, const char* name, unsigned stride,
                          unsigned count, char style);
    static containers::RingLinks* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(ArrayScroller*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SelectDatumStorage(ArrayScroller*, void* datum, unsigned first);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        UpdateScrollBarStorage(ArrayScroller*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollWindowStorage(ArrayScroller*, int direction);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        UpdateStorage(ArrayScroller*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ClearDataStorage(ArrayScroller*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AppendDatumStorage(ArrayScroller*, void* datum);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollVerticalStorage(ArrayScroller*, int direction);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SelectedIndexStorage(ArrayScroller*);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SnapWindowStorage(ArrayScroller*, int value, int start);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DatumAtStorage(ArrayScroller*, int index);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        RefreshStorage(ArrayScroller*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollHorizontalStorage(ArrayScroller*, unsigned stepWord);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollToIndexStorage(ArrayScroller*, int index);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollDownStorage(ArrayScroller*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollLeftStorage(ArrayScroller*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollRightStorage(ArrayScroller*);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ScrollUpStorage(ArrayScroller*);

private:
    static unsigned __attribute__((noipa, force_align_arg_pointer,
                                   optimize("no-optimize-sibling-calls")))
        DispatchBorrowed(ArrayScroller*, const volatile unsigned* message,
                         void* const volatile* payload,
                         const volatile unsigned* third,
                         const volatile unsigned* fourth, unsigned incomingReply);
    ArrayScroller* __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) InitializeBorrowed(
        const char* const volatile* name, const volatile unsigned* stride,
        const volatile unsigned* count, const volatile char* style);
    void __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls"))) SelectDatumBorrowed(
        void* datum, const volatile unsigned* first);
    void __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ScrollWindowBorrowed(const volatile int* direction);
    void* __attribute__((noipa, optimize("no-optimize-sibling-calls"))) DatumAtBorrowed(const volatile int* index);
    void __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ScrollToIndexBorrowed(const volatile int* index);
    unsigned __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ScrollHorizontalBorrowed(const volatile unsigned* stepWord);
    unsigned __attribute__((noipa, optimize("no-optimize-sibling-calls"))) ScrollVerticalBorrowed(volatile int* direction);
    unsigned RefreshRegisters();
    unsigned ScrollHorizontalRegisters(unsigned stepWord);
    unsigned ScrollVerticalRegisters(int direction);
    static unsigned RefreshSlotRegisters(ArrayScroller* owner);
    static int Remainder(int value, int divisor);
    struct Lifetime;
    static void ConstructBody(void* payload);
    static void DestroyBody(void* payload);
    static void ReleaseCredit(void* payload);
    static void Unwind(void* payload);
    static int Count(void* ring, const void* hook = nullptr);
    static void* Datum(void* ring, int index);
    static int Divide(int value, int divisor);
    static int Add(int first, int second) {
        return std::bit_cast<int>(static_cast<unsigned>(first) +
                                  static_cast<unsigned>(second));
    }
    static int Subtract(int first, int second) {
        return std::bit_cast<int>(static_cast<unsigned>(first) -
                                  static_cast<unsigned>(second));
    }
    static int Multiply(int first, int second) {
        return std::bit_cast<int>(static_cast<unsigned>(first) *
                                  static_cast<unsigned>(second));
    }
};

static_assert(sizeof(ArrayScroller) == 0xb4);
static_assert(offsetof(ArrayScroller, rows) == 8);
static_assert(offsetof(ArrayScroller, data) == 0x10);
static_assert(offsetof(ArrayScroller, selected) == 0x18);
static_assert(offsetof(ArrayScroller, firstVisible) == 0x1c);
static_assert(offsetof(ArrayScroller, columnStride) == 0x20);
static_assert(offsetof(ArrayScroller, visibleCount) == 0x24);
static_assert(offsetof(ArrayScroller, packageName) == 0x2c);
static_assert(offsetof(ArrayScroller, scrollbar) == 0x34);
static_assert(offsetof(ArrayScroller, field_8c) == 0x8c);
static_assert(offsetof(ArrayScroller, region) == 0x90);
static_assert(offsetof(ArrayScroller, scriptTable) == 0x98);
static_assert(offsetof(ArrayScroller, activateOnPress) == 0xb0);

}  // namespace nfs::frontend
