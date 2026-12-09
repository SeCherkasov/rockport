#pragma once
#include "game/attrib/collections/ugroup.h"

namespace nfs::attrib {
struct UGroupVisitor;
struct UGroupVisitorCallbacks {
    using EnterFn = unsigned NFS_THISCALL(UGroupVisitor*, UGroup*);
    using LeafFn = unsigned NFS_THISCALL(UGroupVisitor*, UGroup*, UGroupRecord*);
    using LeaveFn = unsigned NFS_THISCALL(UGroupVisitor*, UGroup*);
    EnterFn* enter;
    LeafFn* leaf;
    LeaveFn* leave;
};
struct __attribute__((may_alias)) UGroupVisitor {
    const UGroupVisitorCallbacks* volatile callbacks;
    unsigned char volatile stopLeaves;
    unsigned char volatile stopChildren;
    unsigned char unk_06[2];
};
static_assert(offsetof(UGroupVisitor,stopLeaves)==4);
static_assert(offsetof(UGroupVisitor,stopChildren)==5 && sizeof(UGroupVisitor)==8);
static_assert(offsetof(UGroupVisitorCallbacks,leaf)==4);
static_assert(offsetof(UGroupVisitorCallbacks,leave)==8 && sizeof(UGroupVisitorCallbacks)==12);
} // namespace nfs::attrib
