#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct FEString;
struct KeyboardConstructionFrame;
struct KeyboardEditArgument;
struct KeyboardFittedTextFrame;
struct KeyboardFittedPreparation;
struct KeyboardFittedMeasurePacket;

// FEKeyboard, as its methods read it. Offsets are from the bodies at
// 0x0056A270, 0x0058DE40, 0x0058DFD0, 0x00595F80, 0x00596100, 0x00596140,
// 0x00596190, 0x005A18F0, 0x005A6EA0, 0x005A9110. Factory5A6E20 allocates
// 0x354 bytes; only the observed prefix through +0x330 is described here.
// The fields +0x0, +0x10, +0x40, +0x44, +0x318, +0x31C, +0x328, +0x330 are
// read by the bodies at 0x0057D4B0, 0x0058DAE0, 0x005A1840, 0x005A6EA0
// (this-flow attribution).
struct __attribute__((may_alias)) FEKeyboard {
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) PublishFittedText(
        FEKeyboard* self);
    bool PrepareFittedTextBorrowed(volatile KeyboardFittedTextFrame& frame,
                                   volatile KeyboardFittedPreparation& packet);
    void FitAndPublishTextBorrowed(volatile KeyboardFittedTextFrame& frame,
                                  volatile KeyboardFittedMeasurePacket& packet);

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) AppendChar(
        FEKeyboard* self, unsigned char typed);
    // Complete key/space commands; accepted editing providers remain separate.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) AppendMappedKey(
        FEKeyboard* self, unsigned slot);
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) AppendSpace(
        FEKeyboard* self);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Backspace(FEKeyboard* self);
    unsigned InsertCharacterBorrowed(unsigned char heldByte, volatile KeyboardEditArgument& argument);
    void EraseCharacterBorrowed(unsigned char heldSelection, volatile KeyboardEditArgument& argument);
    void ClearSelectionForEditing(unsigned char heldSelection);

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) MoveCursor(FEKeyboard* self, int delta);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) ToggleCapsLock(FEKeyboard* self);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) ToggleLayoutModifier(FEKeyboard* self);
    const unsigned char* BeginCursorMove(const volatile int& delta);
    unsigned long long InspectCursorBound(const unsigned char* heldText);
    unsigned ChangeCapsLock();
    void ChangeLayoutModifier(volatile unsigned& soundArgument);

    static int NFS_THISCALL FindKeySlot(FEKeyboard* self, const void* key);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) ResolveKeyCharacter(FEKeyboard* self, unsigned slot);
    unsigned DecodeKeyCharacterBorrowed(unsigned heldSlot, unsigned heldPage, unsigned heldRow,
        unsigned heldCaps, const volatile unsigned char& savedShift,
        volatile unsigned& originalSlot, volatile unsigned& predicateArgument);

    // Cdecl factory borrows the original setup cell until allocation completes.
    static void* __attribute__((naked, noipa)) Create(void* setup);
    static void* __attribute__((noipa, force_align_arg_pointer))
        CreateBorrowed(void* const volatile& setup);

    static void* NFS_THISCALL __attribute__((naked, noipa)) Construct(FEKeyboard* self, void* setup);
    void* ConstructBorrowed(void* heldSetup, KeyboardConstructionFrame& frame);
    void PublishInitialKeyboardState(void* heldSetup, KeyboardConstructionFrame& frame);
    void InitializeKeyboardPresentation();

    // Native 5A18E0 restores the keyboard table before releasing the base screen.
    static unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Destroy(FEKeyboard* self);
    static void* NFS_THISCALL __attribute__((naked, noipa)) Delete(FEKeyboard* self, unsigned flags);
    void* ReleaseStorageBorrowed(const volatile unsigned char& lateFlags,
                                 volatile unsigned& releaseArgument);

    unsigned field_0;
    unsigned char pad_4[0xc];
    void* field_10;
    unsigned char pad_14[0x18];
    union { unsigned field_2c; unsigned characterPage; };
    union { int field_30; int caretOffset; };
    union { int field_34; int characterLimit; };
    union { unsigned char field_38; unsigned char allTextSelected; };
    union { unsigned char field_39; unsigned char shiftActive; };
    union { unsigned char field_3a; unsigned char capsLockActive; };
    unsigned char field_3b;
    union { void* field_3c; FEString* textWidget; };
    void* field_40;
    void* field_44;
    // Four parallel runs of 0x2D widgets, populated by keypad presentation.
    void* field_48[0x2d];
    void* field_fc[0x2d];
    void* field_1b0[0x2d];
    void* field_264[0x2d];
    union { const char* field_318; const char* inputText; };
    unsigned field_31c;
    unsigned field_320;
    unsigned field_324;
    union { unsigned field_328; unsigned textMode; };
    union { int field_32c; int firstVisibleUnit; };
    void* field_330;
};

static_assert(offsetof(FEKeyboard, field_0) == 0x0);
static_assert(offsetof(FEKeyboard, field_10) == 0x10);
static_assert(offsetof(FEKeyboard, field_2c) == 0x2c);
static_assert(offsetof(FEKeyboard, field_30) == 0x30);
static_assert(offsetof(FEKeyboard, field_34) == 0x34);
static_assert(offsetof(FEKeyboard, field_38) == 0x38);
static_assert(offsetof(FEKeyboard, field_39) == 0x39);
static_assert(offsetof(FEKeyboard, field_3a) == 0x3a);
static_assert(offsetof(FEKeyboard, field_3b) == 0x3b);
static_assert(offsetof(FEKeyboard, field_3c) == 0x3c);
static_assert(offsetof(FEKeyboard, field_40) == 0x40);
static_assert(offsetof(FEKeyboard, field_44) == 0x44);
static_assert(offsetof(FEKeyboard, field_48) == 0x48);
static_assert(offsetof(FEKeyboard, field_fc) == 0xfc);
static_assert(offsetof(FEKeyboard, field_1b0) == 0x1b0);
static_assert(offsetof(FEKeyboard, field_264) == 0x264);
static_assert(offsetof(FEKeyboard, field_318) == 0x318);
static_assert(offsetof(FEKeyboard, field_31c) == 0x31c);
static_assert(offsetof(FEKeyboard, field_320) == 0x320);
static_assert(offsetof(FEKeyboard, field_324) == 0x324);
static_assert(offsetof(FEKeyboard, field_328) == 0x328);
static_assert(offsetof(FEKeyboard, field_32c) == 0x32c);
static_assert(offsetof(FEKeyboard, field_330) == 0x330);

}  // namespace nfs::frontend

static_assert(offsetof(nfs::frontend::FEKeyboard, caretOffset) == 0x30);
static_assert(offsetof(nfs::frontend::FEKeyboard, textWidget) == 0x3c);
static_assert(offsetof(nfs::frontend::FEKeyboard, inputText) == 0x318);
static_assert(offsetof(nfs::frontend::FEKeyboard, textMode) == 0x328);
static_assert(offsetof(nfs::frontend::FEKeyboard, firstVisibleUnit) == 0x32c);
