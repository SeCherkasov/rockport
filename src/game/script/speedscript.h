#pragma once

#if defined(__x86_64__)
#include "game/script/native_numeric_arguments.h"
#else

#include "core/original.h"
#include "platform/debug_break.h"

#include <cstddef>

namespace nfs::script {

// SpeedScript, as its methods read it. Offsets are from the bodies of
// its members (0x00461AF0..0x00465BB0); the size is not known. The words
// at +0x00 (a count, also read as its low byte by 0x00465BB0) and +0x15C
// (the row block, stored as a word and read as a pointer) are read under
// two types and stay At<> in the bodies.
struct SpeedScript {
    static void NFS_THISCALL Init(void* self, const char* name,
                                  const void* source, int size)
        __attribute__((force_align_arg_pointer));
    // Native S4 remains borrowed across allocator callbacks.
    static void NFS_THISCALL ReserveEntries(void* self, unsigned count)
        __attribute__((naked, noipa));
    static void* NFS_THISCALL Construct(void* self, const char* name, unsigned flag)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL LoadFromFile(void* self, const char* name)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL LoadWithCallbackWord(
        void* self, const char* name, unsigned callbackWord)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReleaseBuffers(void* self)
        __attribute__((force_align_arg_pointer));

    // The parser stores callbacks in a 32-bit word at +0x264.
    static unsigned BreakpointCallbackWord() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<unsigned>(&::nfs::platform::BreakIntoDebugger);
#else
        return 0x00461b30u;
#endif
    }

    static void NFS_THISCALL LoadIncluded(void* self, const char* name)
        __attribute__((force_align_arg_pointer));

    unsigned char pad_0[0x54];
    char* field_54;
    unsigned char pad_58[0xfc];
    int field_154;
    int field_158;
    unsigned char pad_15c[0x4];
    int field_160;
    unsigned char field_164;
    unsigned char pad_165[0xff];
    unsigned field_264;

    // Table mutation and cursor observations share the existing 12-byte records.
    static void* NFS_THISCALL AppendZeroedEntry(void* self)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL CurrentEntry(const void* self)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL EntryAtCursor(const void* self)
        __attribute__((force_align_arg_pointer));
    static unsigned char* NFS_THISCALL ResolveEntry(void* self, void* reference)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL PeekNextEvent(void* self)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL TakeArgumentEvent(void* self)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL PeekArgumentEvent(void* self)
        __attribute__((force_align_arg_pointer));
    static const char* NFS_THISCALL FindCommandArgument(void* self, const char* name)
        __attribute__((force_align_arg_pointer));

    // Whole record-cursor operations. Borrowed receiver; no total-size claim.
    static void* NFS_THISCALL TakeNextEvent(void* self);
    static const char* NFS_THISCALL FindNextCommand(void* self, const char* name);
    static int NFS_THISCALL HasNextArgument(void* self);

    // Argument protocol: cursor advance precedes error callbacks; narrow readers
    // diagnose the full integer before returning its low byte/word.
    static const char* NFS_THISCALL GetPositionName(void* self)
        __attribute__((force_align_arg_pointer));
    static const char* NFS_THISCALL ReadArgument(void* self)
        __attribute__((force_align_arg_pointer));
    static char NFS_THISCALL ReadByteArgument(void* self)
        __attribute__((force_align_arg_pointer));
    static short NFS_THISCALL ReadShortArgument(void* self)
        __attribute__((force_align_arg_pointer));

    // Keep the scalar x87 result wide and vector F32 staging before stores.
    static int NFS_THISCALL ReadNumberArgument(void* self)
        __attribute__((force_align_arg_pointer));
    static long double NFS_THISCALL ReadFloatArgument(void* self)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReadVector2Argument(void* self, float* out)
        __attribute__((force_align_arg_pointer));
    static float* NFS_THISCALL ReadVector3Argument(void* self, float* out)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReadVector4Argument(void* self, float* out)
        __attribute__((force_align_arg_pointer));
    static void LogFormat(void* self, const char* format, ...)
        __attribute__((force_align_arg_pointer));

    // Token extraction retains borrowed text/counter aliasing and signed bounds.
    static bool NFS_THISCALL ReadNextToken(
        void* self, char* result, const char* base, int limit, int* at, int* line);

private:
    static void ReserveEntriesBorrowed(void* self, const volatile unsigned* count)
        __attribute__((force_align_arg_pointer));
    struct TokenRead;
};
static_assert(offsetof(SpeedScript, field_54) == 0x54);
static_assert(offsetof(SpeedScript, field_154) == 0x154);
static_assert(offsetof(SpeedScript, field_158) == 0x158);
static_assert(offsetof(SpeedScript, field_160) == 0x160);
static_assert(offsetof(SpeedScript, field_164) == 0x164);
static_assert(offsetof(SpeedScript, field_264) == 0x264);

}  // namespace nfs::script

#endif
