#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/text/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



namespace nfs::text {

// 0x006C2290, ours (src/game/text/charset.cpp), cdecl.
bool IsAllowedNameChar(char ch);

}  // namespace nfs::text

namespace nfs::sweep29 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x00652AC0 shares the canonical runtime allocation entry.
void* AllocateBlock(unsigned size) {
    return ::nfs::memory::runtime::Allocate(size);
}

// 0x00652B00 and 0x00652B10 are both a bare `jmp 0x007C7250'; both relays are
// ours, so the call goes to the far end, the way shapes13/17/18/19 already do.
void ReleaseBlock(void* block) {
    ::nfs::memory::runtime::Release(block);
}

// The inline `while ((*d++ = *s++) != 0);' MSVC left in every branch of
// 0x006D24E0.  It is written out here rather than called through the C
// library: the original makes no call there.
void CopyZeroTerminated(char* destination, const char* source) {
    char ch = *source;
    ++source;
    *destination = ch;
    ++destination;
    while (ch != 0) {
        ch = *source;
        ++source;
        *destination = ch;
        ++destination;
    }
}

// The edited line: buffer at 0x00982C18, length at 0x00982C1C, caret at
// 0x00982C20, capacity at 0x00982C28.  Every branch that changes the line
// does it the same way -- park the tail in a scratch block, put the new byte
// in, move the two counters, put the tail back.
char* LineBuffer() {
    return Global<char*>(NFS_AT(bss_00982C18));
}

void InsertOne(char value) {
    char* const scratch = static_cast<char*>(AllocateBlock(NFS_OBJ(lineEditorCapacity)));
    CopyZeroTerminated(scratch, LineBuffer() + NFS_OBJ(lineEditorCaret));
    LineBuffer()[NFS_OBJ(lineEditorCaret)] = value;
    NFS_OBJ(lineEditorLength) = NFS_OBJ(lineEditorLength) + 1u;
    NFS_OBJ(lineEditorCaret) = NFS_OBJ(lineEditorCaret) + 1u;
    CopyZeroTerminated(LineBuffer() + NFS_OBJ(lineEditorCaret), scratch);
    ReleaseBlock(scratch);
}

}  // namespace

// 0x006D24E0 (696 bytes, cdecl, one character on the stack).
//
// One keystroke of the on-screen line editor.  The jump table at 0x006D2798
// with its byte index at 0x006D27AC was read out of the image: the key is
// `(signed char)ch - 8' and it selects backspace for 8, the newline branch
// for 9 and 13, nothing at all for 10, the NUL branch for 27, and the
// printable branch for every other value -- including everything outside the
// table's range, which the `cmp eax,0x13; ja' ahead of it sends there.
//
// The character filter of the printable branch is transcribed by the byte
// comparisons, which are signed: a..z, A..Z, 0..9 always pass; `_', `@', `.'
// and `-' pass only while 0x008F945A is clear; anything else needs
// 0x00982C2F to be 1 and has to satisfy 0x006C2290, which is ours
// (nfs::text::IsAllowedNameChar).
void HandleTextKey_6d24e0(char code) {
    if (Global<void*>(NFS_AT(lineEditorActiveWord)) == nullptr) {
        return;
    }
    const signed char ch = static_cast<signed char>(code);
    if (Global<char>(NFS_AT(bss_00982C2C)) != 0) {
        Global<char>(NFS_AT(bss_00982C2C)) = 0;
        if (ch == 0x0d) {
            return;
        }
    }

    switch (ch) {
    case 8: {
        if (NFS_OBJ(lineEditorCaret) == 0u) {
            return;
        }
        char* const scratch =
            static_cast<char*>(AllocateBlock(NFS_OBJ(lineEditorCapacity)));
        CopyZeroTerminated(scratch, LineBuffer() + NFS_OBJ(lineEditorCaret));
        NFS_OBJ(lineEditorLength) = NFS_OBJ(lineEditorLength) - 1u;
        NFS_OBJ(lineEditorCaret) = NFS_OBJ(lineEditorCaret) - 1u;
        CopyZeroTerminated(LineBuffer() + NFS_OBJ(lineEditorCaret), scratch);
        ReleaseBlock(scratch);
        return;
    }
    case 9:
    case 13: {
        Global<char>(NFS_AT(data_008F9459)) = 0x0a;
        if (NFS_OBJ(lineEditorLength) >= NFS_OBJ(lineEditorCapacity)) {
            return;
        }
        char* const scratch =
            static_cast<char*>(AllocateBlock(NFS_OBJ(lineEditorCapacity)));
        CopyZeroTerminated(scratch, LineBuffer() + NFS_OBJ(lineEditorCaret));
        LineBuffer()[NFS_OBJ(lineEditorCaret)] = 0x0a;
        // The original reads the byte it has just written back out of the
        // buffer before storing it, and it is transcribed that way.
        Global<char>(NFS_AT(data_008F9459)) = LineBuffer()[NFS_OBJ(lineEditorCaret)];
        NFS_OBJ(lineEditorLength) = NFS_OBJ(lineEditorLength) + 1u;
        NFS_OBJ(lineEditorCaret) = NFS_OBJ(lineEditorCaret) + 1u;
        CopyZeroTerminated(LineBuffer() + NFS_OBJ(lineEditorCaret), scratch);
        ReleaseBlock(scratch);
        return;
    }
    case 10:
        return;
    case 27: {
        Global<char>(NFS_AT(data_008F9459)) = 0;
        if (NFS_OBJ(lineEditorLength) >= NFS_OBJ(lineEditorCapacity)) {
            return;
        }
        InsertOne(0);
        return;
    }
    default:
        break;
    }

    Global<signed char>(NFS_AT(data_008F9459)) = ch;

    bool accepted = false;
    if (ch >= 0x61 && ch <= 0x7a) {
        accepted = true;
    } else if (ch >= 0x41 && ch <= 0x5a) {
        accepted = true;
    } else if (ch >= 0x30 && ch <= 0x39) {
        accepted = true;
    } else {
        if (Global<char>(NFS_AT(data_008F945A)) == 0) {
            if (ch == 0x5f || ch == 0x40 || ch == 0x2e || ch == 0x2d) {
                accepted = true;
            }
        }
        if (!accepted) {
            if (Global<char>(NFS_AT(bss_00982C2F)) != 1) {
                return;
            }
            if (!nfs::text::IsAllowedNameChar(code)) {
                return;
            }
        }
    }

    Global<char>(NFS_AT(bss_00982C2D)) = 0;
    if (NFS_OBJ(lineEditorLength) >= NFS_OBJ(lineEditorCapacity)) {
        return;
    }
    InsertOne(code);
}

}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006d24e0, nfs::sweep29::HandleTextKey_6d24e0);
NFS_DIAGNOSTIC_CODE(0x006d24e0, nfs::sweep29::HandleTextKey_6d24e0);
