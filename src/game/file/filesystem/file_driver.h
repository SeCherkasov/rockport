#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::file {

// Binary driver objects are shared with existing file-device tables. Dispatch
// stays here so file requests do not depend on vtable offsets or calling ABIs.
struct FileDriver {
    void* vtable;

    static FileDriver* Construct(void* storage, const char* name);
    // Publish the derived table only after the base name copy is complete.
    static FileDriver* ConstructWithDispatch(void* storage, const char* name,
                                              void* dispatch);
    static FileDriver* NFS_THISCALL ConstructNative(void* storage, const char* name);
    static FileDriver* NFS_THISCALL ConstructDeviceNative(void* storage,
                                                          const char* name);
    static int NFS_THISCALL RefuseOpen(FileDriver*, const char* path,
                                       unsigned mode, int* extra);
    static void NFS_THISCALL IgnoreClose(FileDriver*, int handle);
    static unsigned NFS_THISCALL ZeroTransfer(FileDriver*, int handle,
        void* buffer, unsigned bytes, void* source, int sourceHandle);
    static unsigned long long NFS_THISCALL ZeroSeek(FileDriver*, int handle,
        unsigned low, unsigned high, int origin, void* source, int sourceHandle);
    static unsigned long long NFS_THISCALL ZeroSize(FileDriver*, int handle);
    // Build one static slot and register its matching base-dispatch teardown.
    int InitializeStatic(const char* name, void (*reset)());
    int InitializeStatic(const char* name, void* dispatch, void (*reset)());
    void ResetDispatch();
    const char* StoredName() const;
    static const char* NFS_THISCALL StoredNameEntry(const FileDriver*);
    const char* Name();
    void Start();
    int Open(const char* path, unsigned mode, int* extra);
    void Close(int handle);
    unsigned Read(int handle, void* buffer, unsigned bytes, void* source, int sourceHandle);
    unsigned Write(int handle, const void* buffer, unsigned bytes, void* source, int sourceHandle);
    unsigned long long Seek(int handle, unsigned low, unsigned high, int origin,
                            void* source, int sourceHandle);
    unsigned long long Size(int handle);
    unsigned long long Position(int handle);
    // The remove slot may overwrite only AL. Preserve the rest of its reply.
    static unsigned NFS_THISCALL RemoveReply(FileDriver* self, const char* path)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL DeclineRemove(FileDriver* self, const char* path)
        __attribute__((naked, noipa));
    unsigned long long AvailableBytes();
    unsigned ReadLimit();
};
static_assert(sizeof(FileDriver) == 4);

// Fixed root driver and per-letter drivers used during filesystem startup.
class StaticFileDrivers {
public:
    static FileDriver* Root();
    static int SelectLogicalDrives(unsigned mask);
    static FileDriver* Selected(unsigned index);
};

struct HostFileDriver : FileDriver {
    static HostFileDriver* Construct(void* storage, const char* root);
    HostFileDriver* Destroy(unsigned flags);
    int Open(const char* path, unsigned mode);
    static int Close(void* handle);
    static unsigned Read(void* handle, void* buffer, unsigned bytes);
    static unsigned Write(void* handle, const void* buffer, unsigned bytes);
    static unsigned long long Seek(void* handle, long distance, unsigned origin);
    static unsigned long long Size(void* handle);
    static int Remove(const char* path);
    unsigned long long AvailableBytes() const;
};
static_assert(sizeof(HostFileDriver) == 4);

struct FileSearchRecord {
    unsigned attributes;
    unsigned size;
    void* handle;
    char name[0x104];

    int Close();
};
static_assert(sizeof(FileSearchRecord) == 0x110);
static_assert(offsetof(FileSearchRecord, handle) == 8);
static_assert(offsetof(FileSearchRecord, name) == 0xc);

}  // namespace nfs::file
