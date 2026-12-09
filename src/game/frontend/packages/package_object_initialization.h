#pragma once

#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
struct PackageObjectInitializer {
    unsigned table;
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) Visit(
        PackageObjectInitializer* self, FEObject* object);
};
static_assert(sizeof(PackageObjectInitializer) == 4);

// S denotes the incoming return-address home. Native publishes the outgoing
// visitor before arming state0. Handler-control words remain private metadata.
struct PackageObjectInitializationFrame {
    unsigned outgoingVisitor;          // S-14
    PackageObjectInitializer visitor;   // S-10
    unsigned privateNativeMetadata[2];  // S-c/S-8
    int cleanupState;                   // S-4
};
static_assert(offsetof(PackageObjectInitializationFrame, visitor) == 4);
static_assert(offsetof(PackageObjectInitializationFrame, cleanupState) == 16);
static_assert(sizeof(PackageObjectInitializationFrame) == 20);
}  // namespace nfs::frontend
