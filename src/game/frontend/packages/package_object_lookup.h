#pragma once

#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {

// Inline finder constructed by FindObjectByGUID5B85A0. Its second table slot
// is the GUID predicate; the existing table's lifecycle slots stay accepted.
struct PackageGuidLookup {
    unsigned table;
    unsigned guid;
    FEObject* found;

    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Visit(
        PackageGuidLookup* self, FEObject* object);
};
static_assert(offsetof(PackageGuidLookup, table) == 0);
static_assert(offsetof(PackageGuidLookup, guid) == 4);
static_assert(offsetof(PackageGuidLookup, found) == 8);
static_assert(sizeof(PackageGuidLookup) == 12);

// Entry S is the incoming return-address home. The caller's S+4 GUID remains
// outside this view and is read only after publishing the visitor table.
struct PackageGuidQueryFrame {
    unsigned outgoingVisitor;          // S-1c, published before finder.guid
    PackageGuidLookup finder;           // S-18 .. S-10
    unsigned privateNativeMetadata[2];  // S-c/S-8, native EH control only
    int cleanupState;                   // S-4
};
static_assert(offsetof(PackageGuidQueryFrame, finder) == 4);
static_assert(offsetof(PackageGuidQueryFrame, cleanupState) == 24);
static_assert(sizeof(PackageGuidQueryFrame) == 28);

}  // namespace nfs::frontend
