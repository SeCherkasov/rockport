#pragma once

#include <cstddef>

namespace nfs::frontend {

struct FEPackage;

// The active and idle package chains are separate from the data-record ring.
struct FEPackageList {
    unsigned unk_00;
    unsigned field_4;
    FEPackage* head;
    FEPackage* field_c;

    static void* FindNamedNode(const char* name, void* head);
    FEPackage* FindByName(const char* name);
    FEPackage* InsertSorted(FEPackage* package);
};

static_assert(offsetof(FEPackageList, field_4) == 4);
static_assert(offsetof(FEPackageList, head) == 8);
static_assert(offsetof(FEPackageList, field_c) == 0xc);
static_assert(sizeof(FEPackageList) == 0x10);

}  // namespace nfs::frontend
