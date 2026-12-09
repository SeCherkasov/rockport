#pragma once

#include <cstddef>
#include "game/save/storage_file_format.h"

namespace nfs::save {
struct SaveRequestQueue;
struct SaveFileEntry;
struct StorageConsumerEntries;
struct StorageConsumerFrame;
struct StorageNotificationFrame;
struct StorageNotificationEntries;
struct StorageInterfaceEntries;
struct StorageInterfaceFrame;

// Only the callback prefix used by the two-phase notification is known.
struct __attribute__((may_alias)) StoragePhaseNotifications {
    unsigned char unknown00[0x10];
    using Callback = int(int phase);
    Callback* volatile callback;

    int Notify();
};
static_assert(offsetof(StoragePhaseNotifications, callback) == 0x10);
static_assert(sizeof(StoragePhaseNotifications) == 0x14);

struct StorageRequestInfo {
    unsigned unk_00, unk_04;
    int splitNames;
    int rawLoad;
};
static_assert(sizeof(StorageRequestInfo) == 0x10);

struct SavePayloadSizes {
    unsigned firstBytes;
    unsigned secondBytes;

    constexpr unsigned FileBytes() const {
        return firstBytes + secondBytes + static_cast<unsigned>(sizeof(SaveFileHeader));
    }
};

struct __attribute__((may_alias)) StorageFileRecord {
    char* name;
    unsigned unk_04[6];
    unsigned char unk_1c[6];
    unsigned char unk_22[2];
    void Reset();
    StorageFileRecord* Initialize();
};
struct StorageListing {
    int handle;
    int status;
    StorageFileRecord entry;
    int isDirectory;
    void Reset();
    StorageListing* Initialize();
    void Advance(const char* pattern);
};

// Owns the existing 0x304-byte backend state; device/owner interfaces remain
// borrowed. The copied descriptor/settings prefixes retain their raw words.
struct SaveStorageBackend {
    unsigned descriptorWords[4];
    void* callbackOwner;
    void* device;
    SaveRequestQueue* requests;
    unsigned settings[19];
    unsigned char unk_68[2];
    unsigned char autosave;
    unsigned char unk_6b;
    int operation;
    unsigned step;
    int deviceAnswer;
    unsigned char ownerHeld;
    unsigned char unk_79[3];
    unsigned deviceFlags;
    unsigned suppressedFlags;
    unsigned char busy;
    unsigned char unk_85[3];
    unsigned monitor;
    unsigned diskInfo;
    unsigned diskStatus;
    unsigned freeClusters;
    unsigned unk_98;
    unsigned totalClusters;
    unsigned char unk_a0;
    unsigned char unk_a1;
    unsigned char unk_a2[2];
    unsigned unk_a4, unk_a8, unk_ac, unk_b0;
    char fileName[32];
    int fileBytes;
    StorageFileRecord foundEntry;
    unsigned unk_fc, unk_100, unk_104;
    int descriptor;
    SaveFileHeader header;
    void* firstBuffer;
    void* secondBuffer;
    unsigned char foundDirectory;
    unsigned char unk_131[3];
    int rawLoad;
    int bufferResult;
    unsigned unk_13c;
    const char* const* names;
    unsigned nameCount;
    unsigned nameIndex;
    char directoryName[32];
    char selectedName[32];
    char rootPath[0x104];
    StorageListing directories;
    StorageListing files;
    unsigned char foundFile;
    unsigned char unk_2f1[3];
    int outcome;
    int code;
    int splitNames;
    int writeEnabled;

    static SaveStorageBackend* Construct(void* storage, const void* descriptor,
                                         void* owner, const void* settings);
    void Destroy();
    SaveStorageBackend* Delete(unsigned flags);
    char* SetRootPath(const char* path);
    void SetName(const char* name);
    void BeginLoad(const char* name, void* first, void* second, unsigned token);
    void PrepareLoad(const char* name, void* first, void* second,
                     unsigned token, const StorageRequestInfo* info);
    void BeginSave(const char* name, void* first, void* second, const SaveFileEntry* descriptor);
    int BeginDelete(const char* name, int token);
    int BeginDelete(int count, const char* const* names, int token);
    void BeginFind(const char* name);
    void FindAlternate(const char* name, const StorageRequestInfo* info);
    void Measure(unsigned unused);
    void BeginMeasure(unsigned unused);
    void CompleteSignal();
    void QueryDeviceState(const void* command);
    void SubmitCommand(const void* command);
    void ReleaseOwner();
    void PostLoad(unsigned name, unsigned second, unsigned third,
                  unsigned value, unsigned extra);
    void PostFind(unsigned name, unsigned extra);
    void PostSave(unsigned first, unsigned second, unsigned third,
                  unsigned fourth, unsigned fifth);
    void DeleteName(const char* name, int title);
    int SetMode(int mode);
    void SetMonitor(unsigned flag);
    int SignalReady();
    void ConfigureAutosave(int mode);
    unsigned UpdateFlags(unsigned which, unsigned bits);
    unsigned StopOperation();
    void ProcessLoad();
    void ProcessSave();
    void ProcessDelete();
    void ProcessFind();
    void ProcessAutosave();
    unsigned Step(unsigned argument);
    bool IsBusy() const;
    bool IsIdle() const;
    static int Checksum(const void* data, int count);

private:
    friend struct StorageConsumerEntries;
    friend struct StorageNotificationEntries;
    friend struct StorageInterfaceEntries;
    void FinishLoadSetup(void* first, void* second, unsigned token);
    void PrepareMode(int mode, StorageInterfaceFrame* registers);
    void ReleaseOwnerBorrowed(StorageNotificationFrame* registers);
    void CompleteSignalBorrowed(void* scratch, StorageNotificationFrame* registers);
    void SubmitCommandBorrowed(const void* command, void* scratch,
                               StorageNotificationFrame* registers);
    void QueryDeviceStateBorrowed(const void* volatile* commandCell,
                                  StorageNotificationFrame* registers);
    void SetNameBorrowed(volatile unsigned* words, StorageConsumerFrame* registers);
};

static_assert(sizeof(StorageFileRecord) == 0x24);
static_assert(sizeof(StorageListing) == 0x30);
static_assert(offsetof(StorageListing, entry) == 8);
static_assert(offsetof(StorageListing, isDirectory) == 0x2c);
static_assert(offsetof(SaveStorageBackend, callbackOwner) == 0x10);
static_assert(offsetof(SaveStorageBackend, device) == 0x14);
static_assert(offsetof(SaveStorageBackend, requests) == 0x18);
static_assert(offsetof(SaveStorageBackend, autosave) == 0x6a);
static_assert(offsetof(SaveStorageBackend, operation) == 0x6c);
static_assert(offsetof(SaveStorageBackend, step) == 0x70);
static_assert(offsetof(SaveStorageBackend, deviceAnswer) == 0x74);
static_assert(offsetof(SaveStorageBackend, ownerHeld) == 0x78);
static_assert(offsetof(SaveStorageBackend, deviceFlags) == 0x7c);
static_assert(offsetof(SaveStorageBackend, suppressedFlags) == 0x80);
static_assert(offsetof(SaveStorageBackend, busy) == 0x84);
static_assert(offsetof(SaveStorageBackend, monitor) == 0x88);
static_assert(offsetof(SaveStorageBackend, diskInfo) == 0x8c);
static_assert(offsetof(SaveStorageBackend, fileName) == 0xb4);
static_assert(offsetof(SaveStorageBackend, fileBytes) == 0xd4);
static_assert(offsetof(SaveStorageBackend, foundEntry) == 0xd8);
static_assert(offsetof(SaveStorageBackend, descriptor) == 0x108);
static_assert(offsetof(SaveStorageBackend, header) == 0x10c);
static_assert(offsetof(SaveStorageBackend, firstBuffer) == 0x128);
static_assert(offsetof(SaveStorageBackend, secondBuffer) == 0x12c);
static_assert(offsetof(SaveStorageBackend, foundDirectory) == 0x130);
static_assert(offsetof(SaveStorageBackend, rawLoad) == 0x134);
static_assert(offsetof(SaveStorageBackend, bufferResult) == 0x138);
static_assert(offsetof(SaveStorageBackend, names) == 0x140);
static_assert(offsetof(SaveStorageBackend, nameCount) == 0x144);
static_assert(offsetof(SaveStorageBackend, nameIndex) == 0x148);
static_assert(offsetof(SaveStorageBackend, directoryName) == 0x14c);
static_assert(offsetof(SaveStorageBackend, selectedName) == 0x16c);
static_assert(offsetof(SaveStorageBackend, rootPath) == 0x18c);
static_assert(offsetof(SaveStorageBackend, directories) == 0x290);
static_assert(offsetof(SaveStorageBackend, files) == 0x2c0);
static_assert(offsetof(SaveStorageBackend, foundFile) == 0x2f0);
static_assert(offsetof(SaveStorageBackend, outcome) == 0x2f4);
static_assert(offsetof(SaveStorageBackend, code) == 0x2f8);
static_assert(offsetof(SaveStorageBackend, splitNames) == 0x2fc);
static_assert(offsetof(SaveStorageBackend, writeEnabled) == 0x300);
static_assert(sizeof(SaveStorageBackend) == 0x304);
}  // namespace nfs::save
