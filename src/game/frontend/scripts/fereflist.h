#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::frontend {

struct FEKeyTrack;

// Embedded at FEKeyTrack+0x28. A nonzero flag borrows another reference list;
// otherwise head/tail own the linked key copies.
struct __attribute__((may_alias)) FERefList {
    unsigned table;
    unsigned char borrowed;
    unsigned char unk_05[3];
    union {
        void* field_8;
        void* head;
    };
    union {
        void* field_c;
        void* tail;
    };

    static FERefList* NFS_THISCALL Initialize(FERefList* self);
    static void* NFS_THISCALL ResolveHead(FERefList* self);
    static void NFS_THISCALL SetBorrowed(FERefList* self, void* source);
    static void NFS_THISCALL Reset(FERefList* self);
    static FERefList* NFS_THISCALL Delete(FERefList* self, unsigned flags);
    FERefList* DeleteBorrowed(volatile unsigned& flags);

    static void* NFS_THISCALL BorrowedSource(FERefList* self);
    static bool NFS_THISCALL Contains(FERefList* self, void* wanted);
    static int NFS_THISCALL IndexOf(FERefList* self, void* wanted);
    static void* NFS_THISCALL Unlink(FERefList* self, void* node);
    static void* NFS_THISCALL PopHead(FERefList* self);
    static void* NFS_THISCALL PopTail(FERefList* self);
    static void* NFS_THISCALL NodeAt(FERefList* self, unsigned depth);
    static unsigned NFS_THISCALL Count(FERefList* self);
    static void* NFS_THISCALL InsertAfter(FERefList* self, void* position, void* node);
    static void* NFS_THISCALL PushFront(FERefList* self, void* node);
    static void* NFS_THISCALL PushBack(FERefList* self, void* node);
    static void NFS_THISCALL Clear(FERefList* self);

private:
    friend struct FEKeyTrack;
    void* DetachFreshHead();
    void AppendCopy(void* key);
};

static_assert(offsetof(FERefList, borrowed) == 4);
static_assert(offsetof(FERefList, head) == 8);
static_assert(offsetof(FERefList, tail) == 0xc);
static_assert(sizeof(FERefList) == 0x10);

}  // namespace nfs::frontend
