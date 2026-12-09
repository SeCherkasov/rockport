#pragma once
#include "game/file/filesystem/file_driver.h"

namespace nfs::file {
struct FileHandleRecord;

struct DisculatorEntry {
    unsigned pathKey;
    unsigned archiveIndex;
    unsigned dataSector;
    unsigned seekSector;
    int bytes;
    unsigned unk_14;
};
static_assert(sizeof(DisculatorEntry) == 0x18);

struct DisculatorFile {
    const char* name;
    unsigned pathKey;
    unsigned archiveIndex;
    unsigned dataSector;
    unsigned seekSector;
    unsigned unk_14;
    unsigned long long length;
    unsigned long long position;

    static DisculatorFile* Construct(void* storage, const DisculatorEntry& entry, const char* path);
    void ReleaseName();
    DisculatorFile* Destroy(unsigned flags);
    unsigned long long Seek(unsigned long long offset);
};
static_assert(sizeof(DisculatorFile) == 0x28);
static_assert(offsetof(DisculatorFile, length) == 0x18);
static_assert(offsetof(DisculatorFile, position) == 0x20);

struct DisculatorDriver {
    FileDriver driver;
    char root[0x10];
    DisculatorEntry* entries;
    int entryCount;
    char archiveNames[30][0x40];
    FileHandleRecord* archiveHandles[30];
    unsigned currentSector;
    unsigned totalSeekSectors;

    static DisculatorDriver* Current();
    static DisculatorDriver* Construct(void* storage);
    static DisculatorDriver* Create(const char* tablePath, const char* archiveStem);
    bool Initialize();
    static bool LoadGiantFiles(DisculatorDriver* driver, const char* tablePath, const char* archiveStem);
    DisculatorEntry* FindNearest(const char* path);
    int Open(const char* path, int* backend);
    static void Close(DisculatorFile* file);
    int Read(DisculatorFile* file, void* destination, unsigned bytes,
             FileDriver* physicalDriver, int physicalHandle);
    void* Locate(unsigned* offset, const char* path);
    int FileSize(const char* path);
    char* ArchiveName(unsigned index) { return archiveNames[index]; }
    static void PostClose(FileHandleRecord* file);
    static void CompleteClose(void* operation, int status, void* context);
};
static_assert(offsetof(DisculatorDriver, entries) == 0x14);
static_assert(offsetof(DisculatorDriver, entryCount) == 0x18);
static_assert(offsetof(DisculatorDriver, archiveNames) == 0x1c);
static_assert(offsetof(DisculatorDriver, archiveHandles) == 0x79c);
static_assert(offsetof(DisculatorDriver, currentSector) == 0x814);
static_assert(offsetof(DisculatorDriver, totalSeekSectors) == 0x818);
static_assert(sizeof(DisculatorDriver) == 0x81c);
}  // namespace nfs::file
