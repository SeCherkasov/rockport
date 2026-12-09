#pragma once

#include "game/save/storage.h"
#include "core/original.h"
#include <cstddef>

namespace nfs::save {
struct StorageInterfaceEntries;

// Only the single backend pointer of this interface prefix is established.
struct __attribute__((may_alias)) StorageInterface {
    SaveStorageBackend* backend;

    StorageInterface* Initialize(const void* descriptor, void* owner,
                                 const void* settings);
    SaveStorageBackend* Backend() const;
    void ReleaseBackend();
    StorageInterface* Delete(unsigned flags);
    void* Device() const;
    void LoadNames(unsigned header, unsigned count, const unsigned* names, unsigned value);
    void DeleteName(const char* name, int title);
    void FindEntries(const void* pattern, const void* filter);
    int SetMode(int mode);
    void BeginStatus(unsigned value);
    void PostAutosave(unsigned first, unsigned second, unsigned third,
                      unsigned fourth, unsigned fifth);
    void SetMonitor(unsigned flag);
    unsigned UpdateFlags(unsigned which, unsigned bits);
    unsigned Step(unsigned argument);

private:
    friend struct StorageInterfaceEntries;
    StorageInterface* InitializeBorrowed(volatile unsigned* words);
    static const void* SelectFindFilter(const void* filter);
};
static_assert(sizeof(StorageInterface) == 4);
static_assert(offsetof(StorageInterface, backend) == 0);

// The callback receives the existing backend bytes at +0x68. Its full
// payload contract is not established by these notification relays.
struct StorageStateNotice;
struct StorageNotificationTarget;
struct StorageNotificationTable {
    unsigned unknown00[23];
    using Notify = unsigned NFS_THISCALL(StorageNotificationTarget*, StorageStateNotice*);
    Notify* notify;
};
struct StorageNotificationTarget {
    StorageNotificationTable* table;
};
static_assert(offsetof(StorageNotificationTable, notify) == 0x5c);
}  // namespace nfs::save
