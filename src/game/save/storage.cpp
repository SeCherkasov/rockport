#include "game/string/byte_string.h"
#include <new>
#include "game/save/storage.h"
#include "game/save/storage_request_token.h"
#include "game/save/storage_records.h"
#include "game/save/storage_consumers.h"
#include "game/save/requests.h"
#include "game/file/descriptors/open.h"
#include "game/file/descriptors/registry.h"
#include "game/file/filesystem/directory.h"
#include "game/file/filesystem/disk_capacity.h"
#include "game/file/filesystem/path_service.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::sweep53 { void SplitPath_7f437c(const char*, char*, char*); }
namespace nfs::save {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit unsigned storageRequestToken{};
#endif

namespace {
template<class T> volatile T& StorageCell(T& value) {
    return value;
}

unsigned StepDevice(void* device, unsigned argument) {
    using Step = unsigned NFS_THISCALL(void*, unsigned);
    auto* const table = *static_cast<unsigned char**>(device);
    return (*reinterpret_cast<Step**>(table + 0x50))(device, argument);
}
void ReleaseDevice(void* device) {
    using Release = void NFS_THISCALL(void*);
    auto* const table = *static_cast<unsigned char**>(device);
    (*reinterpret_cast<Release**>(table + 4))(device);
}
}  // namespace

void SaveStorageBackend::PrepareLoad(const char* name, void* first, void* second,
                                     unsigned token, const StorageRequestInfo* request) {
    const volatile StorageRequestInfo* const info = request;
    StorageCell(rawLoad) = info->rawLoad;
    StorageCell(splitNames) = info->splitNames;
    FillWords(directoryName, 0u, 8);
    FillWords(fileName, 0u, 8);
    if (info->splitNames == 0) {
        ::nfs::str::bytes::CopyPadded(directoryName, name, 0x1f);
        ::nfs::str::bytes::CopyPadded(fileName, name, 0x1f);
    } else {
        sweep53::SplitPath_7f437c(name, directoryName, fileName);
    }
    FinishLoadSetup(first, second, token);
}

void SaveStorageBackend::FinishLoadSetup(void* first, void* second, unsigned token) {
    SaveRequestToken<volatile unsigned>() = token;
    StorageCell(firstBuffer) = first;
    StorageCell(secondBuffer) = second;
    StorageCell(header.magic) = 0;
    StorageCell(header.firstBytes) = 0;
    StorageCell(header.secondBytes) = 0;
    StorageCell(header.fileBytes) = 0;
    StorageCell(header.firstChecksum) = 0;
    StorageCell(header.secondChecksum) = 0;
    StorageCell(header.headerChecksum) = 0;
    StorageCell(code) = -1;
    StorageCell(outcome) = 4;
    StorageCell(operation) = 0x10;
    StorageCell(step) = 0xf;
}

void SaveStorageBackend::FindAlternate(const char* name,
    const StorageRequestInfo* info) {
    auto* const self = this;
    self->splitNames = info->splitNames;
    void* primary = &self->directoryName;
    void* secondary = &self->fileName;
    FillWords(primary, 0u, 8);
    FillWords(secondary, 0u, 8);
    FillWords(&self->selectedName, 0u, 8);
    if (info->splitNames == 0) {
        ::nfs::str::bytes::CopyPadded(static_cast<char*>(primary), name, 0x1f);
        ::nfs::str::bytes::CopyPadded(static_cast<char*>(secondary), name, 0x1f);
    } else {
        sweep53::SplitPath_7f437c(name, static_cast<char*>(primary), static_cast<char*>(secondary));
    }
    FillWords(secondary, 0u, 8);
    ::nfs::str::bytes::CopyPadded(static_cast<char*>(secondary), name, 0x1f);
    self->requests->ResetFindListener();
    self->code = -1;
    self->foundDirectory = 0;
    self->foundFile = 0;
    self->outcome = 4;
    self->operation = 0x40;
}

void SaveStorageBackend::Measure(unsigned /*unused*/) {
    auto* const self = this;
    void* const block = &self->diskInfo;
    StorageDiskInfo::Borrow(block).Reset();
    file::DiskCapacity info{};
    const unsigned drive = static_cast<unsigned>(file::PathService::CurrentDrive());
    if (file::DiskCapacity::QueryDrive(drive, &info) == 0) {
        self->freeClusters = info.freeClusters;
        self->diskStatus = 0;
        self->totalClusters = info.totalClusters;
    } else {
        self->diskStatus = 7;
    }
    self->outcome = 0;
    self->code = 0;
    self->operation = 0;
    self->ReleaseOwner();
    self->requests->Complete(0,
        self->diskStatus, block);
}

void SaveStorageBackend::BeginSave(const char* name, void* first, void* second,
                                   const SaveFileEntry* descriptor) {
    FillWords(fileName, 0u, sizeof(fileName) / sizeof(unsigned));
    ::nfs::str::bytes::CopyPadded(fileName, name, 0x1f);
    const volatile unsigned* const metadata = descriptor->metadata;
    SaveRequestToken<volatile unsigned>() = metadata[3];
    StorageCell(firstBuffer) = first;
    StorageCell(secondBuffer) = second;

    const SavePayloadSizes sizes = descriptor->ReadPayloadSizes();
    const int secondChecksum = Checksum(second, static_cast<int>(sizes.secondBytes));
    // The first checksum uses a fresh size; the header uses the held sizes.
    const int firstChecksum =
        Checksum(first, static_cast<int>(descriptor->ReadFirstPayloadBytes()));
    header.Construct(sizes.firstBytes, sizes.secondBytes, sizes.FileBytes(),
                     static_cast<unsigned>(firstChecksum), static_cast<unsigned>(secondChecksum));
    const int checksum = Checksum(&header, offsetof(SaveFileHeader, headerChecksum));

    StorageCell(code) = -1;
    StorageCell(header.headerChecksum) = checksum;
    StorageCell(outcome) = 4;
    StorageCell(writeEnabled) = 1;
    StorageCell(operation) = 8;
    StorageCell(step) = 9;
}

void SaveStorageBackend::SetMonitor(unsigned flag) {
    StorageCell(monitor) = flag;
    StorageCell(requests)->SetActive(flag);
}

unsigned SaveStorageBackend::Step(unsigned argument) {
    // The former autosave hook 7f4cb5 is an empty function.
    if (StorageCell(operation) == 0) {
        return 0;
    }
    const unsigned answer = StepDevice(StorageCell(device), argument);
    if (answer != 0) {
        switch (StorageCell(operation)) {
        case 0x1:
            Measure(answer);
            break;
        case 0x2:
            CompleteSignal();
            break;
        case 0x4:
        case 0x8:
            ProcessSave();
            break;
        case 0x10:
            ProcessLoad();
            break;
        case 0x20:
            ProcessDelete();
            break;
        case 0x40:
            ProcessFind();
            break;
        case 0x80:
            ProcessAutosave();
            break;
        default:
            break;
        }
    }
    if (StorageCell(monitor) == 1 && StorageCell(operation) == 1) {
        return 0x100;
    }
    return StorageCell(operation);
}

void SaveStorageBackend::BeginLoad(const char* name, void* first, void* second, unsigned token) {
    StorageCell(rawLoad) = 0;
    StorageCell(splitNames) = 0;
    FillWords(directoryName, 0u, 8u);
    FillWords(fileName, 0u, 8u);
    ::nfs::str::bytes::CopyPadded(directoryName, name, 0x1fu);
    ::nfs::str::bytes::CopyPadded(fileName, name, 0x1fu);
    FinishLoadSetup(first, second, token);
}

int SaveStorageBackend::BeginDelete(const char* name, int token) {
    auto* const self = this;
    self->nameIndex = 0u;
    self->nameCount = 1;
    self->foundDirectory = 0u;
    FillWords(self->fileName, 0u, 8u);
    ::nfs::str::bytes::CopyPadded(self->fileName, name, 0x1fu);
    self->code = -1;
    self->outcome = 4;
    self->operation = 0x20;
    self->step = 0x13;
    SaveRequestToken<int>() = token;
    return token;
}

int SaveStorageBackend::BeginDelete(int count, const char* const* names, int token) {
    auto* const self = this;
    self->nameCount = count;
    self->names = names;
    self->nameIndex = 0u;
    self->foundDirectory = 0u;
    FillWords(self->fileName, 0u, 8u);
    const unsigned index = self->nameIndex;
    ::nfs::str::bytes::CopyPadded(self->fileName, self->names[index], 0x1fu);
    self->code = -1;
    self->outcome = 4;
    self->operation = 0x20;
    self->step = 0x13;
    SaveRequestToken<int>() = token;
    return token;
}

void SaveStorageBackend::BeginFind(const char* name) {
    auto* const self = this;

    self->splitNames = 0u;
    FillWords(self->directoryName, 0u, 8u);
    FillWords(self->fileName, 0u, 8u);
    FillWords(self->selectedName, 0u, 8u);
    ::nfs::str::bytes::CopyPadded(self->directoryName, name, 0x1fu);
    ::nfs::str::bytes::CopyPadded(self->fileName, name, 0x1fu);
    self->requests->ResetFindListener();
    self->code = -1;
    self->foundDirectory = 0u;
    self->foundFile = 0u;
    self->outcome = 4;
    self->operation = 0x40;
}

void SaveStorageBackend::ProcessAutosave() {
    auto* const self = this;
    unsigned enabled;
    self->autosave = 1u;
    self->outcome = 0u;
    self->code = 0u;
    self->operation = 0u;
    enabled = 1u;
    self->requests->Complete(0, 0, &enabled);
}
}  // namespace nfs::save

namespace nfs::net {
void* NFS_THISCALL Construct7_7f59f7(void*);
void* NFS_THISCALL Copy4_7f40a9(void*, const void*);
}
namespace nfs::sweep53 { void* Player_7f7677(void*); }
namespace nfs::save {
SaveStorageBackend* SaveStorageBackend::Construct(
    void* storage, const void* descriptor, void* source, const void* options) {
    // Original 7f4cb7 has no native EH frame. Leave untouched bytes untouched.
    auto* self = ::new (storage) SaveStorageBackend;
    CopyWords(self->descriptorWords, descriptor, 4);
    self->callbackOwner = source;
    CopyWords(self->settings, options, 19);
    self->autosave = 0;
    self->operation = 0;
    self->step = 0;
    self->deviceAnswer = 0;
    self->ownerHeld = 0;
    self->deviceFlags = 0;
    self->suppressedFlags = 0;
    self->busy = 1;
    self->monitor = 0;
    StorageDiskInfo::Borrow(&self->diskInfo).Initialize();
    self->unk_a4 = 0;
    self->unk_a8 = 0;
    self->unk_ac = 0;
    self->fileBytes = 0;
    self->foundEntry.Initialize();
    self->unk_fc = 0;
    self->unk_100 = 0;
    self->unk_104 = 0;
    self->descriptor = 0;
    net::Construct7_7f59f7(&self->header);
    self->firstBuffer = nullptr;
    self->secondBuffer = nullptr;
    self->foundDirectory = 0;
    self->rawLoad = 0;
    self->bufferResult = 0;
    self->unk_13c = 0;
    self->names = nullptr;
    self->nameCount = 0;
    self->nameIndex = 0;
    self->directories.Initialize();
    self->files.Initialize();
    self->code = -1;
    self->foundFile = 0;
    self->outcome = 4;
    self->splitNames = 0;
    self->writeEnabled = 1;
    void* queue = StorageMemory::Allocate(sizeof(SaveRequestQueue));
    self->requests = queue != nullptr
    ? SaveRequestQueue::Construct(queue, self, source) : nullptr;
    FillWords(self->fileName, 0, 8);
    FillWords(&self->unk_a4, 0, 4);
    FillWords(&self->unk_100, 0, 2);
    unsigned holder[4];
    net::Copy4_7f40a9(holder, descriptor);
    self->device = sweep53::Player_7f7677(holder);
    return self;
}

void SaveStorageBackend::Destroy() {
    // Original 7f4e25 refetches requests after the device's release callback.
    void* const owned = device;
    ReleaseDevice(owned);
    SaveRequestQueue* const child = requests;
    device = nullptr;
    callbackOwner = nullptr;
    if (child != nullptr) child->Delete(1);
    requests = nullptr;
    FillWords(settings, 0, 19);
}
}  // namespace nfs::save
