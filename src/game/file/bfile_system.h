#pragma once

#include "game/file/bfile.h"
#include "game/file/file_storage.h"
#include "game/memory/pools/slotpool.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::thread { struct SystemMutex; }

namespace nfs::file {

// Shared legacy storage remains in place, including its allocator policy.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
inline constexpr auto** kPool = &fileRequestPool;
inline constexpr int* kPendingTotal = &pendingFileRequests;
#else
inline auto** const kPool = FileRequestPoolAddress();
inline int* const kPendingTotal = PendingFileRequestCountAddress();
#endif
inline int* const kOpenCount = reinterpret_cast<int*>(NFS_AT_INT(bss_00925924));
inline ListNode* OpenFileHandles() {
    return reinterpret_cast<ListNode*>(NFS_AT(bss_00925AFC));
}
inline ListNode* PendingFileRequests() {
    return reinterpret_cast<ListNode*>(NFS_AT(bss_0092599C));
}
inline ListNode* CompletedFileRequests() {
    return reinterpret_cast<ListNode*>(NFS_AT(bss_00925994));
}

// Known 0x24-byte prefix of requests allocated from the shared 0x40-byte pool.
// Backend callbacks retain ownership of the uninterpreted tail.
struct BFileRequest {
    ListNode link;
    BFile* file;
    void* destination;
    int offset;
    int length;
    BFile::Completion* done;
    void* context;
    void* operation;
};
static_assert(sizeof(BFileRequest) == 0x24);
static_assert(offsetof(BFileRequest, file) == 8);
static_assert(offsetof(BFileRequest, done) == 0x18);
static_assert(offsetof(BFileRequest, operation) == 0x20);

class BFileSystem {
public:
    static thread::SystemMutex& RequestMutex();
    static memory::SlotPool* Initialize();
    static BFile* Open(const char* path, int mode, unsigned unread);
    static void Close(BFile* file);
    static void Wait(BFile* file);
    static bool IsIdle(BFile* file);
    static void ServiceCompletions();
    static int PendingRequests();
    static void Shutdown();
    static void ReadCompleted(void* operation, int status, void* request);
    static void BackendReady(void* operation, int status, void* request);
};

unsigned PathHash(const char* path);
ResidentFile* FindResident(const char* path);
CacheEntry* TouchCached(const char* name);
void NFS_THISCALL CacheEntryDestroy(CacheEntry* self);
void* Add_65e610(const char* name, void* backend, unsigned length);

// The public C API.
int  GetSize(const char* path);              // 0x0065F740
int  Exists(const char* path);               // 0x0065F7A0, returns length + 1
void ReadAt(FileHandle* handle, void* dst, int length, void (*done)(void*),
            void* param);                    // 0x0065F800
void Read(FileHandle* handle, void* dst, int length);   // 0x0065F830
void* ReadWhole(const char* path, int* length_out, unsigned flags);  // 0x0065F860
void Append(const char* path, const void* data, int length);  // 0x0065F940
void Write(const char* path, const void* data, int length);   // 0x0065F9A0
bool Touch(const char* path);                // 0x0065FA10
void Close(FileHandle* handle);              // 0x0065AED0
void Wait(FileHandle* handle);               // 0x0065F640
bool IsIdle(FileHandle* handle);             // 0x0065EA40

}  // namespace nfs::file
