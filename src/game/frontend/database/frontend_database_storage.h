#pragma once

#include <cstddef>

namespace nfs::frontend {

struct cFrontendDatabase;

struct FrontendDatabaseStorage {
    cFrontendDatabase* current;
    unsigned char unknown04;
    unsigned char compareProfileBackup;
    unsigned char unknown06[2];
};
static_assert(offsetof(FrontendDatabaseStorage, current) == 0);
static_assert(offsetof(FrontendDatabaseStorage, compareProfileBackup) == 5);
static_assert(sizeof(FrontendDatabaseStorage) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern FrontendDatabaseStorage frontendDatabaseStorage __asm__("frontendDatabaseStorage");
#endif

}  // namespace nfs::frontend
