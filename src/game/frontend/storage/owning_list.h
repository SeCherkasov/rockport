#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {

// Only the linkage prefix is shared by the list's polymorphic owned nodes.
struct __attribute__((may_alias)) FEOwningListNode {
    unsigned table;
    FEOwningListNode* next;
    FEOwningListNode* previous;

    static void NFS_THISCALL RestoreBaseDispatchStorage(void*);
    static void NFS_THISCALL RestoreFixedCellDispatchStorage(void*);
};

// Existing 16-byte list header (native table 8A2C18). Field aliases preserve
// established initialization views while ownership operations use names.
struct __attribute__((may_alias)) FEOwningList {
    union {
        unsigned table;
        unsigned field_0;
    };
    union {
        unsigned count;
        unsigned field_4;
    };
    union {
        FEOwningListNode* head;
        unsigned field_8;
    };
    union {
        FEOwningListNode* tail;
        unsigned field_c;
    };

    static FEOwningList* NFS_THISCALL Initialize(FEOwningList* self);
    static void NFS_THISCALL Destroy(FEOwningList* self);
    static void NFS_THISCALL Clear(FEOwningList* self);
    static void NFS_THISCALL InitializeElement(void*) __attribute__((naked, noipa, no_icf));
    static void NFS_THISCALL DestroyElement(void*) __attribute__((naked, noipa, no_icf));

private:
    void DetachHead(FEOwningListNode* node);
};

static_assert(sizeof(FEOwningListNode) == 0xc);
static_assert(sizeof(FEOwningList) == 0x10);
static_assert(offsetof(FEOwningList, table) == 0);
static_assert(offsetof(FEOwningList, count) == 4);
static_assert(offsetof(FEOwningList, head) == 8);
static_assert(offsetof(FEOwningList, tail) == 0xc);

}  // namespace nfs::frontend
