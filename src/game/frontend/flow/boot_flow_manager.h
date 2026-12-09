#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::frontend {

struct BootPackageLink {
    BootPackageLink* volatile next;
    BootPackageLink* volatile previous;
};

struct BootPackage {
    unsigned volatile dispatchTable;
    BootPackageLink links;
    const char* volatile package;
};

// The observed 16-byte manager allocation (597C2F). Its queue construction
// and transitions are owned here; destruction and the factory remain with
// their existing owners. A queue cursor names links at record+4, while
// selected names the record itself. The sentinel record is this manager.
struct __attribute__((may_alias)) BootFlowManager {
    unsigned volatile dispatchTable;
    BootPackageLink packages;
    BootPackage* volatile selected;

    static BootFlowManager* Current();
    static const char* KeyboardPackage();
    static BootFlowManager* NFS_THISCALL Construct(BootFlowManager* manager);
    static BootFlowManager* NFS_THISCALL DeleteStorage(BootFlowManager* manager, unsigned flags);
    static BootPackage* NFS_THISCALL Find(BootFlowManager* manager, const char* package);
    static BootPackage* NFS_THISCALL FindContaining(BootFlowManager* manager, const char* fragment);
    // Native transitions replace AL only on success. These replies retain
    // the remaining EAX bits; logical consumers inspect the low byte.
    static unsigned NFS_THISCALL Jump(BootFlowManager* manager, const char* package);
    static unsigned NFS_THISCALL StartAttract(BootFlowManager* manager);
    static unsigned NFS_THISCALL __attribute__((naked, noipa)) StepBack(
        BootFlowManager* manager, unsigned carried);

private:
    struct Construction;
    static void ConstructQueue(void* payload);
    static void ReleaseQueue(void* payload);
    void PopulatePackages(bool pal, bool widescreen);
    void AppendPackage(const char* volatile* actualName);
    void SelectInitialPackage();
    static void ReleaseBootPresentation();
    static unsigned long long __attribute__((noipa)) AdvanceAndPresent(
        BootFlowManager* manager, const volatile unsigned* actualCarried);
};
static_assert(sizeof(BootPackageLink) == 8);
static_assert(sizeof(BootPackage) == 16);
static_assert(offsetof(BootPackage, links) == 4);
static_assert(offsetof(BootPackage, package) == 12);
static_assert(sizeof(BootFlowManager) == 16);
static_assert(offsetof(BootFlowManager, packages) == 4);
static_assert(offsetof(BootFlowManager, selected) == 12);

}  // namespace nfs::frontend
