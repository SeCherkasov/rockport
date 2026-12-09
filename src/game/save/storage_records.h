#pragma once

#include <cstddef>

namespace nfs::save {
struct StorageRecordEntries;
struct SaveFileHeader;

// Borrowed both from a backend prefix and from standalone caller storage.
struct __attribute__((may_alias)) StorageDiskInfo {
    unsigned unknown00, unknown04, unknown08, unknown0c, unknown10;
    unsigned char unknown14, unknown15, unknown16[2];
    static StorageDiskInfo& Borrow(void* storage) {
        return *static_cast<StorageDiskInfo*>(storage);
    }
    void Reset();
    StorageDiskInfo* Initialize();
};
static_assert(sizeof(StorageDiskInfo) == 0x18);
static_assert(offsetof(StorageDiskInfo, unknown14) == 0x14);
static_assert(offsetof(StorageDiskInfo, unknown16) == 0x16);

// The request dispatcher passes a pointer to this counted value through a
// separate pointer cell. It is not the four-word device descriptor below.
struct __attribute__((may_alias)) StorageCountedValue {
    unsigned count;
    unsigned value;
    StorageCountedValue* Initialize();
    void Clear();
};

struct __attribute__((may_alias)) StorageDeviceDescriptor {
    unsigned unknown00, unknown04, unknown08, unknown0c;
    unsigned Assign(unsigned first, unsigned second, unsigned third, unsigned fourth);
    StorageDeviceDescriptor* CopyFrom(const StorageDeviceDescriptor& source);

private:
    friend struct StorageRecordEntries;
    unsigned AssignBorrowed(volatile unsigned* words);
    StorageDeviceDescriptor* CopyWithTail(const StorageDeviceDescriptor& source,
                                         unsigned& third, unsigned& fourth);
};

struct __attribute__((may_alias)) StorageSixWordRecord {
    unsigned unknown00, unknown04, unknown08, unknown0c, unknown10, unknown14;
    void Clear();
    StorageSixWordRecord* Initialize();
};

struct __attribute__((may_alias)) StorageElevenWordRecord {
    unsigned unknown00, unknown04, unknown08, unknown0c, unknown10, unknown14;
    unsigned unknown18, unknown1c, unknown20, unknown24, unknown28;
    void Clear();
    StorageElevenWordRecord* Initialize();
};

// Separate from SaveRequest (0x54). Only the operation word is identified by
// the existing command builders; the rest remains opaque command storage.
struct __attribute__((may_alias)) StorageCommandRecord {
    unsigned unknown00;
    unsigned operation;
    unsigned unknown08[24];
    unsigned Clear();
    unsigned Initialize(unsigned operation);

private:
    friend struct StorageRecordEntries;
    unsigned InitializeBorrowed(const volatile unsigned& operation);
};

struct __attribute__((may_alias)) StorageThreeWordState {
    unsigned unknown00, unknown04, unknown08;
    StorageThreeWordState* Initialize();
    void Clear();
};

// The seven-word MC02 file header already has a proven, separate layout.
SaveFileHeader* InitializeFileHeader(SaveFileHeader& header);
unsigned PackStorageCode(unsigned first, unsigned second, unsigned third, unsigned fourth);
unsigned NormalizeStorageCode(unsigned code);

static_assert(sizeof(StorageCountedValue) == 8);
static_assert(sizeof(StorageDeviceDescriptor) == 0x10);
static_assert(offsetof(StorageDeviceDescriptor, unknown0c) == 0xc);
static_assert(sizeof(StorageSixWordRecord) == 0x18);
static_assert(sizeof(StorageElevenWordRecord) == 0x2c);
static_assert(sizeof(StorageCommandRecord) == 0x68);
static_assert(offsetof(StorageCommandRecord, operation) == 4);
static_assert(sizeof(StorageThreeWordState) == 0xc);
}  // namespace nfs::save
