#pragma once

#include "game/frontend/widgets/feobject.h"
#include "game/frontend/text/fewidestring.h"
#include "core/original.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEString {
    FEObject object;
    char* label;
    unsigned labelHash;
    FEWideString text;
    unsigned field_6c;
    unsigned field_70;
    unsigned field_74;

    __attribute__((noipa)) void Initialize();
    __attribute__((noipa)) void CopyInitialize(const FEString* source, unsigned fieldwise);
    FEString* Clone(unsigned fieldwise);
    __attribute__((noipa)) void Destroy();
    FEString* Delete(unsigned flags);

    __attribute__((noipa)) void SetConvertedText(const char* source);
    void SetLabel(const char* label);
    __attribute__((noipa)) void* SetWideText(const void* text);
    __attribute__((noipa)) void* SetNarrowText(const void* text);

    static FEString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEString* string);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEString* string);
    static FEString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CopyInitializeStorage(FEString* string, const FEString* source, unsigned fieldwise);
    static FEString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CloneStorage(FEString* string, unsigned fieldwise);
    static FEString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEString* string, unsigned flags);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetWideTextStorage(FEString* string, const void* text);
    static void* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetNarrowTextStorage(FEString* string, const void* text);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetLabelStorage(FEString* string, const char* label);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetConvertedTextStorage(FEString* string, const char* source);

    // Publication fronts borrow the caller's original cells. Wide publication
    // preserves raw EAX, formatting returns its count, and the visitor promises AL.
    static unsigned __attribute__((naked, noipa)) PublishWide(
        void* string, const void* source);
    static int __attribute__((naked, noipa)) Format(
        void* string, const void* format, ...);
    static bool __attribute__((naked, noipa, thiscall)) PublishTerminated(
        void* source, void* string);

    // Existing register entry uses EAX=args, ECX=format, ESI=string.
    static int __attribute__((naked, noipa)) FormatFromRegisters();
    static int __attribute__((noipa, force_align_arg_pointer)) FormatArguments(
        void* arguments, const void* format, void* string);

private:
    __attribute__((noipa)) FEString* CloneBorrowed(const volatile unsigned* fieldwise);
    __attribute__((noipa)) FEString* DeleteBorrowed(const volatile unsigned char* flags);
    __attribute__((noipa)) void SetLabelBorrowed(const char* const volatile* label);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        PublishWideFromCells(volatile unsigned* incoming);
    static int __attribute__((noipa, force_align_arg_pointer))
        FormatFromCells(volatile unsigned* incoming);
    static bool __attribute__((noipa, force_align_arg_pointer))
        PublishTerminatedFromCells(volatile unsigned* incoming, const void* source);
    void MarkPublishedText();
    int FormatIntoSharedBuffer(const char* format, void* arguments);
};
static_assert(sizeof(FEString) == 0x78);
static_assert(sizeof(FEWideString) == 0x8);
static_assert(offsetof(FEString, object) == 0);
static_assert(offsetof(FEString, label) == 0x5c);
static_assert(offsetof(FEString, labelHash) == 0x60);
static_assert(offsetof(FEString, text) == 0x64);
static_assert(offsetof(FEString, field_6c) == 0x6c);
static_assert(offsetof(FEString, field_70) == 0x70);
static_assert(offsetof(FEString, field_74) == 0x74);

}  // namespace nfs::frontend
