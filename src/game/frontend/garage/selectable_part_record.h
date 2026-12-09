#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {
struct SelectablePartRecord;

struct __attribute__((may_alias)) SelectablePartLink {
    SelectablePartLink* next;
    SelectablePartLink* previous;

    void Unlink();
    static SelectablePartRecord* Record(SelectablePartLink* link);
};
static_assert(sizeof(SelectablePartLink) == 8);
static_assert(offsetof(SelectablePartLink, previous) == 4);

// The 0x2C selectable-part allocation with table 0x008B7518. Constructors
// deliberately leave links and the high bytes of byte fields untouched.
struct __attribute__((may_alias)) SelectablePartRecord {
    union { unsigned table; unsigned field_0; };
    union { unsigned char unk_04[8]; SelectablePartLink link; };
    union { void* record; unsigned field_c; };
    union { unsigned code; unsigned field_10; };
    union { unsigned kind; unsigned field_14; };
    union { unsigned category; unsigned field_18; };
    union { unsigned char disabled; unsigned char field_1c; };
    unsigned char unk_1D[3];
    union { unsigned flags; unsigned field_20; };
    union { unsigned score; unsigned field_24; unsigned unk_24; };
    union { unsigned char bitField; unsigned char field_28; unsigned char unk_28; };
    unsigned char unk_29[3];

    void Initialize(void* part, unsigned slot, unsigned tier);
    void InitializeCataloguePart(void* part, unsigned slot, unsigned tier);
    void InitializeSlotProbe(unsigned slot);
    SelectablePartRecord* CopyFrom(const SelectablePartRecord* source);
    void Delete(unsigned flags);
    static void RestoreBaseTable(volatile unsigned& table);
    static void NFS_THISCALL RestoreBaseDispatchStorage(SelectablePartRecord*);
};
static_assert(sizeof(SelectablePartRecord) == 0x2C);
static_assert(offsetof(SelectablePartRecord, link) == 4);
static_assert(offsetof(SelectablePartRecord, record) == 0xC);
static_assert(offsetof(SelectablePartRecord, code) == 0x10);
static_assert(offsetof(SelectablePartRecord, kind) == 0x14);
static_assert(offsetof(SelectablePartRecord, category) == 0x18);
static_assert(offsetof(SelectablePartRecord, disabled) == 0x1C);
static_assert(offsetof(SelectablePartRecord, unk_1D) == 0x1D);
static_assert(offsetof(SelectablePartRecord, flags) == 0x20);
static_assert(offsetof(SelectablePartRecord, score) == 0x24);
static_assert(offsetof(SelectablePartRecord, bitField) == 0x28);
static_assert(offsetof(SelectablePartRecord, unk_29) == 0x29);

// The manager's selection ring contains wrappers, not catalogue records.
// Only this prefix is borrowed by the two lookup entries.
struct __attribute__((may_alias)) SelectedPartNode {
    unsigned table;
    SelectablePartLink link;
    SelectablePartRecord* record;

    static SelectedPartNode* FromLink(SelectablePartLink* link);
};
static_assert(sizeof(SelectedPartNode) == 0x10);
static_assert(offsetof(SelectedPartNode, link) == 4);
static_assert(offsetof(SelectedPartNode, record) == 0xC);

struct __attribute__((may_alias)) SelectablePartList {
    SelectablePartLink head;

    void Initialize();
    void Append(SelectablePartRecord* record);
    SelectablePartLink* Clear();
};
static_assert(sizeof(SelectablePartList) == 8);
static_assert(offsetof(SelectablePartList, head) == 0);
}  // namespace nfs::frontend
