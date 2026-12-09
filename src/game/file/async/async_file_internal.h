#pragma once

#include "game/thread/system_mutex.h"
#include "game/file/file_allocator.h"
#include "game/file/filesystem/platform_settings.h"

#include "game/file/async/async_file.h"
#include "game/file/async/operations.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file::async_detail {
struct AsyncFilePoolState {
    unsigned ticketSerial;
    AsyncFileRequestQueue freeQueue;
    int count;
    AsyncFileRequest* table;
    thread::SystemMutex mutex;
};
static_assert(offsetof(AsyncFilePoolState, ticketSerial) == 0x00);
static_assert(offsetof(AsyncFilePoolState, freeQueue) == 0x04);
static_assert(offsetof(AsyncFilePoolState, count) == 0x0c);
static_assert(offsetof(AsyncFilePoolState, table) == 0x10);
static_assert(offsetof(AsyncFilePoolState, mutex) == 0x14);
static_assert(sizeof(AsyncFilePoolState) == 0x30);
static_assert(alignof(AsyncFilePoolState) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern AsyncFilePoolState gAsyncFilePoolState;
#endif
inline AsyncFilePoolState& PoolState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return gAsyncFilePoolState;
#else
    return *reinterpret_cast<AsyncFilePoolState*>(0x009c3f48u);
#endif
}

inline thread::SystemMutex* Lock() { return &PoolState().mutex; }
inline AsyncFileRequestQueue& FreeQueue() { return PoolState().freeQueue; }
inline AsyncFileRequest*& Table() { return PoolState().table; }
inline int& Count() { return PoolState().count; }
using AllocationNote = FileAllocationNote;
inline void Notes(AllocationNote* notes, unsigned line, unsigned name, unsigned flags) {
    notes[0] = {6, line, notes + 1};
    notes[1] = {5, static_cast<unsigned>(NFS_AT_INT(rdata_008C81BC)), notes + 2};
    notes[2] = {1, name, notes + 3};
    notes[3] = {(flags >> 9) & 2, FileSettings().allocationNoteValue, notes + 4};
    notes[4] = {(flags >> 6) & 4, 1, nullptr};
}
inline void* Allocate(unsigned bytes, AllocationNote* notes) {
    return FileAllocator::Allocate(bytes, notes);
}
inline void Free(void* buffer) { FileAllocator::Release(buffer); }
inline unsigned Chunk() { return FileSettings().transferChunkBytes; }
unsigned UnlockReply();
unsigned CallbackReply(AsyncFileRequest::ClientCompletion* callback, unsigned ticket);
unsigned RegisterCompletionReply(unsigned operation, FileOperation::Completion* callback);
}  // namespace nfs::file::async_detail
