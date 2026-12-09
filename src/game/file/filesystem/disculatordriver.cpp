#include "game/file/filesystem/disculatordriver.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/file_requests.h"
#include "game/file/async/operations.h"
#include "game/file/async/file_sync.h"
#include "game/file/bfile_system.h"
#include "game/file/cache/resident_catalog.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/string/shared_string_pool.h"
#include "game/string/string.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"

namespace nfs::file {
namespace {
memory::SlotPool* FilePool() {
    return *reinterpret_cast<memory::SlotPool**>(NFS_AT_INT(bss_0092591C));
}
DisculatorDriver*& Owner() {
    return *reinterpret_cast<DisculatorDriver**>(NFS_AT_INT(bss_00925920));
}
unsigned Distance(unsigned first, unsigned second) {
    const unsigned delta = first - second;
    return static_cast<int>(delta) < 0 ? 0u - delta : delta;
}
struct DriverConstruction { DisculatorDriver* allocation; bool armed; };
void ConstructDriver(void* context) {
    auto& build = *static_cast<DriverConstruction*>(context);
    DisculatorDriver::Construct(build.allocation);
    build.armed = false;
}
void ReleaseDriverAllocation(void* context) {
    auto& build = *static_cast<DriverConstruction*>(context);
    if (build.armed) memory::runtime::Release(build.allocation);
}
struct FileConstruction {
    DisculatorFile* allocation;
    const DisculatorEntry* entry;
    const char* path;
    DisculatorDriver* driver;
    int* backend;
    bool armed;
};
void ConstructFile(void* context) {
    auto& build = *static_cast<FileConstruction*>(context);
    if (build.allocation != nullptr)
        DisculatorFile::Construct(build.allocation, *build.entry, build.path);
    *build.backend = reinterpret_cast<int>(build.driver->archiveHandles[build.entry->archiveIndex]);
    build.armed = false;
}
void ReleaseFileAllocation(void* context) {
    auto& build = *static_cast<FileConstruction*>(context);
    if (build.armed) FilePool()->ReleaseObject(build.allocation);
}
}
DisculatorFile* DisculatorFile::Construct(void* storage, const DisculatorEntry& entry,
                                        const char* path) {
    auto* const file = static_cast<DisculatorFile*>(storage);
    file->name = str::SharedStringPool::Current().Allocate(path);
    file->pathKey = entry.pathKey;
    file->archiveIndex = entry.archiveIndex;
    file->dataSector = entry.dataSector;
    file->seekSector = entry.seekSector;
    file->length = static_cast<unsigned long long>(static_cast<long long>(entry.bytes));
    file->position = 0;
    return file;
}
void DisculatorFile::ReleaseName() { str::SharedStringPool::Current().Release(name); }
DisculatorFile* DisculatorFile::Destroy(unsigned flags) {
    ReleaseName();
    if ((flags & 1) != 0) FilePool()->ReleaseObject(this);
    return this;
}
unsigned long long DisculatorFile::Seek(unsigned long long offset) {
    if (offset <= length) position = offset;
    return position;
}
DisculatorDriver* DisculatorDriver::Current() { return Owner(); }
DisculatorDriver* DisculatorDriver::Construct(void* storage) {
    FileDriver::Construct(storage, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8A5C)));
    auto* const result = static_cast<DisculatorDriver*>(storage);
    result->driver.vtable = reinterpret_cast<void*>(NFS_AT_INT(rdata_008A8A24));
    return result;
}
DisculatorDriver* DisculatorDriver::Create(const char* tablePath, const char* archiveStem) {
    if (Owner() != nullptr) return nullptr;
    auto* const allocation = static_cast<DisculatorDriver*>(memory::runtime::Allocate(sizeof(DisculatorDriver)));
    if (allocation != nullptr) {
        DriverConstruction build{allocation, true};
        // EH87a1fb frees the raw allocation if construction fails.
        platform::RunWithRuntimeCleanup(ConstructDriver, ReleaseDriverAllocation, &build);
    }
    Owner() = allocation;
    if (LoadGiantFiles(allocation, tablePath, archiveStem)) return Owner();
    if (auto* const made = Owner()) {
        using Destroy = void* NFS_THISCALL(void*, unsigned);
        (*static_cast<Destroy**>(made->driver.vtable))(made, 1);
    }
    Owner() = nullptr;
    return nullptr;
}
bool DisculatorDriver::Initialize() {
    *reinterpret_cast<memory::SlotPool**>(NFS_AT_INT(bss_0092591C)) =
        memory::SlotPoolManager::Current().Create(sizeof(DisculatorFile), 0x44,
            NFS_AT_INT(rdata_008A8A64), 0);
    currentSector = 0;
    totalSeekSectors = 0;
    return true;
}
bool DisculatorDriver::LoadGiantFiles(DisculatorDriver* driver, const char* tablePath, const char* archiveStem) {
    if (Exists(tablePath) == 0) return false;
    BFile* const table = BFileSystem::Open(tablePath, 1, 1);
    int length = 0;
    if (table != nullptr && table->length >= 0) length = table->length;
    const unsigned count = static_cast<unsigned>(length) / sizeof(DisculatorEntry);
    auto* const block = static_cast<DisculatorEntry*>(memory::runtime::Allocate(count * sizeof(DisculatorEntry)));
    if (table != nullptr && table->length >= 0) table->QueueRead(block, length, nullptr, nullptr);
    BFileSystem::Wait(table);
    driver->entryCount = static_cast<int>(count);
    driver->entries = block;
    for (unsigned index = 0; index < 30; ++index) {
        str::Format(driver->archiveNames[index], reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8EE8)), archiveStem, index);
        driver->archiveHandles[index] = reinterpret_cast<FileHandleRecord*>(-1);
    }
    for (unsigned index = 0; index < 30; ++index) {
        if (FileSync::Exists(driver->archiveNames[index], 100) == 0) break;
        driver->archiveHandles[index] = FileSync::Open(driver->archiveNames[index], 1, 100);
    }
    if (table != nullptr) {
        if (table->pending > 0) table->orphan = 1;
        else {
            table->Destroy();
            (*reinterpret_cast<memory::SlotPool**>(NFS_AT_INT(bss_00925914)))->ReleaseObject(table);
        }
    }
    return true;
}
DisculatorEntry* DisculatorDriver::FindNearest(const char* path) {
    if (entryCount == 0) return nullptr;
    const unsigned key = ResidentFileCatalog::PathKey(path);
    int high = entryCount;
    if (high <= 0) return nullptr;
    DisculatorEntry* const table = entries;
    int low = 0;
    int middle;
    for (;;) {
        middle = (low + high) >> 1;
        const unsigned found = table[middle].pathKey;
        if (found == key && (middle == 0 || table[middle - 1].pathKey != key)) break;
        if (found < key) low = middle + 1;
        else high = middle - 1;
        if (low > high) return nullptr;
    }
    if (middle < 0) return nullptr;
    int best = middle;
    int closest = 0x7fffffff;
    const unsigned wanted = currentSector;
    // The table's sentinel terminates the equal-key run in the original format.
    for (int index = middle; table[index].pathKey == key; ++index) {
        const int gap = static_cast<int>(Distance(table[index].seekSector, wanted));
        if (gap < closest) { closest = gap; best = index; }
    }
    return table + best;
}
int DisculatorDriver::Open(const char* path, int* backend) {
    if (str::CompareN(path, reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8A5C)), 6) == 0) path += 6;
    while (*path == '\\' || *path == '/') ++path;
    const DisculatorEntry* const entry = FindNearest(path);
    if (entry == nullptr || archiveHandles[entry->archiveIndex] == reinterpret_cast<FileHandleRecord*>(-1)) return -1;
    auto* const file = static_cast<DisculatorFile*>(FilePool()->Allocate());
    FileConstruction build{file, entry, path, this, backend, true};
    // EH87a07b covers construction and the final backend store.
    platform::RunWithRuntimeCleanup(ConstructFile, ReleaseFileAllocation, &build);
    return reinterpret_cast<int>(file);
}
void DisculatorDriver::Close(DisculatorFile* file) {
    if (file == nullptr) return;
    file->ReleaseName();
    FilePool()->ReleaseObject(file);
}
int DisculatorDriver::Read(DisculatorFile* file, void* destination, unsigned bytes,
                           FileDriver* physicalDriver, int physicalHandle) {
    unsigned request = bytes;
    if (static_cast<unsigned long long>(request) > file->length - file->position)
        request = static_cast<unsigned>(file->length) - static_cast<unsigned>(file->position);
    const unsigned long long position = file->position;
    const unsigned base = file->seekSector;
    totalSeekSectors += Distance(static_cast<unsigned>(position >> 11) + base, currentSector);
    currentSector = static_cast<unsigned>((position + request) >> 11) + base;
    const auto seek = static_cast<unsigned long long>(static_cast<long long>(static_cast<int>(file->dataSector << 11))) + position;
    physicalDriver->Seek(physicalHandle, static_cast<unsigned>(seek), static_cast<unsigned>(seek >> 32), 0, nullptr, 0);
    const int done = static_cast<int>(physicalDriver->Read(physicalHandle, destination, request, nullptr, 0));
    file->position += static_cast<unsigned long long>(static_cast<long long>(done));
    return done;
}
void* DisculatorDriver::Locate(unsigned* offset, const char* path) {
    *offset = 0;
    const DisculatorEntry* const entry = FindNearest(path);
    if (entry == nullptr) return const_cast<char*>(path);
    *offset = entry->dataSector << 11;
    return ArchiveName(entry->archiveIndex);
}
int DisculatorDriver::FileSize(const char* path) {
    const DisculatorEntry* const entry = FindNearest(path);
    return entry == nullptr ? -1 : entry->bytes;
}
void DisculatorDriver::CompleteClose(void* operation, int, void*) {
    FileOperations::Complete(reinterpret_cast<unsigned>(operation));
}
void DisculatorDriver::PostClose(FileHandleRecord* file) {
    const unsigned operation = FileRequests::Close(file, 100, 0);
    FileOperations::OnDone(operation,
        &DisculatorDriver::CompleteClose);
}
}  // namespace nfs::file
