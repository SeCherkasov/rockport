#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::frontend {
struct FEObject;
struct FEPackage;

// Only the observed callback prefix is described; allocation size is external.
struct __attribute__((may_alias)) FrontendGameInterface {
    unsigned table;
    unsigned char allowNotification;
    unsigned char unk_05[3];
    int recordVariant;

    static FrontendGameInterface* NFS_THISCALL Initialize(
        FrontendGameInterface* self);
    // Raw replies are opaque EAX, not application status values. These fronts
    // borrow the caller packet; PackageWasLoaded reuses its package cell.
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) PackageWasLoaded(
        FrontendGameInterface* self, FEPackage* package);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) UpdateRecord(
        FrontendGameInterface* self, FEObject* record);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) AdmitMessage(
        FrontendGameInterface* self, void* message);
    static void NFS_THISCALL __attribute__((naked, noipa)) CompleteMessage(
        FrontendGameInterface* self, unsigned word);

private:
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        PackageLoadedFromCells(volatile unsigned*, FrontendGameInterface*);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        UpdateRecordFromCells(volatile unsigned*, FrontendGameInterface*);
    static unsigned __attribute__((noipa, force_align_arg_pointer))
        AdmitMessageFromCells(volatile unsigned*, FrontendGameInterface*);
    void PrepareLoadedPackage(FEPackage* package);
    void VisitLoadedObjects(FEPackage* package, volatile unsigned* incoming);
    unsigned SelectRecordVariant();
    unsigned ApplyRecordTransform(FEObject* record);
};
static_assert(offsetof(FrontendGameInterface, table) == 0);
static_assert(offsetof(FrontendGameInterface, allowNotification) == 4);
static_assert(offsetof(FrontendGameInterface, recordVariant) == 8);
}  // namespace nfs::frontend
