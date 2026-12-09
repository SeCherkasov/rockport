#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FEWideString {
    unsigned short* buffer;
    // Constructors record the text length; assignments also use it as a limit.
    unsigned field_4;

    void Initialize();
    __attribute__((noipa)) void InitializeNarrow(const char* source);
    __attribute__((noipa)) unsigned short* ReserveBuffer(unsigned units);
    __attribute__((noipa)) void InitializeWide(const unsigned short* source);
    __attribute__((noipa)) void CopyInitialize(const FEWideString* source);
    __attribute__((noipa)) void Destroy();
    void SetLength(unsigned units);
    __attribute__((noipa)) FEWideString* AssignHolder(const unsigned short* const* source);
    __attribute__((noipa)) FEWideString* AssignWide(const unsigned short* source);
    FEWideString* AssignNarrow(const char* source);

    FEWideString* AppendHolder(const unsigned short* const* source);
    FEWideString* AppendWide(const unsigned short* source);
    FEWideString* AppendNarrow(const char* source);
    void ExpandTags(unsigned short* out);
    void ExpandTagsInto(FEWideString* destination);
    void AssignEscaped(const signed char* source);
    void AssignEscaped(const unsigned char* source);
    void AssignEscaped(const unsigned short* source);

    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEWideString*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEWideString*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        SetLengthStorage(FEWideString*, unsigned);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeWideStorage(FEWideString*, const unsigned short*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        CopyInitializeStorage(FEWideString*, const FEWideString*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        InitializeNarrowStorage(FEWideString*, const char*);
    static unsigned short* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ReserveBufferStorage(FEWideString*, unsigned);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignHolderStorage(FEWideString*, const unsigned short* const*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignWideStorage(FEWideString*, const unsigned short*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignNarrowStorage(FEWideString*, const char*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AppendHolderStorage(FEWideString*, const unsigned short* const*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AppendWideStorage(FEWideString*, const unsigned short*);
    static FEWideString* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AppendNarrowStorage(FEWideString*, const char*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ExpandTagsStorage(FEWideString*, unsigned short*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        ExpandTagsIntoStorage(FEWideString*, FEWideString*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignEscapedSignedStorage(FEWideString*, const signed char*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignEscapedBytesStorage(FEWideString*, const unsigned char*);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
        AssignEscapedWideStorage(FEWideString*, const unsigned short*);

private:
    typedef unsigned NativeWord __attribute__((may_alias));
    __attribute__((noipa)) void SetLengthBorrowed(const volatile unsigned*);
    __attribute__((noipa)) FEWideString* AssignNarrowBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) FEWideString* AppendHolderBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) FEWideString* AppendWideBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) FEWideString* AppendNarrowBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) void ExpandTagsBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) void ExpandTagsIntoBorrowed(const volatile NativeWord*);
    __attribute__((noipa)) void AssignEscapedSignedBorrowed(volatile NativeWord*);
    __attribute__((noipa)) void AssignEscapedBytesBorrowed(volatile NativeWord*);
    __attribute__((noipa)) void AssignEscapedWideBorrowed(volatile NativeWord*);
};

static_assert(sizeof(FEWideString) == 0x8);
static_assert(offsetof(FEWideString, buffer) == 0x0);
static_assert(offsetof(FEWideString, field_4) == 0x4);

}  // namespace nfs::frontend
