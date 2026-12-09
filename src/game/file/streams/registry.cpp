#include "game/file/streams/synchronization.h"
#include "game/thread/runtime_locks.h"
#include "game/file/streams/registry.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "platform/threads.h"
#include "core/opaque.h"
#include "game/file/streams/static_streams.h"
#include <new>


namespace nfs::file {
namespace {
constinit Stream** streamTable = nullptr;
constinit int streamSlotCount = 0;

void* Section(Stream* stream) { return reinterpret_cast<unsigned char*>(stream) + 0x20; }
void UnlockTable(void*) { ::nfs::thread::ThreadRuntimeLocks::Unlock(1); }
struct Search { Stream* result = nullptr; };
void FindAvailable(void* payload) {
    auto& search = *static_cast<Search*>(payload);
    for (int index = 0; index < StreamRegistry::Count(); ++index) {
        if (Stream* stream = StreamRegistry::Record(index)) {
            if ((stream->flag & 0x83) != 0) continue;
            if (index > 2 && index < 20 && !::nfs::thread::ThreadRuntimeLocks::Ensure(index + 16)) break;
            StreamRegistry::LockAt(index, stream);
            stream = StreamRegistry::Record(index);
            if ((stream->flag & 0x83) != 0) {
                StreamRegistry::UnlockAt(index, StreamRegistry::Record(index));
                continue;
            }
            search.result = stream;
        } else {
            auto* block = static_cast<unsigned char*>(memory::runtime::Allocate(0x38));
            StreamRegistry::Record(index) = reinterpret_cast<Stream*>(block);
            if (!block) break;
            ::new (block) Stream;
            if (!::nfs::thread::ThreadRuntimeLocks::InitializeSection(block + 0x20, 4000)) {
                memory::runtime::Release(block);
                StreamRegistry::Record(index) = nullptr;
                break;
            }
            platform::EnterCriticalSection(block + 0x20);
            search.result = StreamRegistry::Record(index);
        }
        break;
    }
    if (Stream* stream = search.result) {
        stream->count = 0;
        stream->flag = 0;
        stream->base = nullptr;
        stream->ptr = nullptr;
        stream->tmpname = nullptr;
        stream->file = -1;
    }
}
struct FlushSweep { int mode; int flushed = 0; int failure = 0; int index = 0; };
void FlushEntry(void* payload) {
    auto& sweep = *static_cast<FlushSweep*>(payload);
    if ((StreamRegistry::Record(sweep.index)->flag & 0x83) == 0) return;
    if (sweep.mode == 1) {
        if (StreamSynchronization::FlushAndCommit(StreamRegistry::Record(sweep.index)) != -1)
            sweep.flushed = static_cast<int>(static_cast<unsigned>(sweep.flushed) + 1u);
    } else if (sweep.mode == 0 && (StreamRegistry::Record(sweep.index)->flag & 2) != 0) {
        if (StreamSynchronization::FlushAndCommit(StreamRegistry::Record(sweep.index)) == -1)
            sweep.failure = -1;
    }
}
void UnlockEntry(void* payload) {
    const int index = static_cast<FlushSweep*>(payload)->index;
    StreamRegistry::UnlockAt(index, StreamRegistry::Record(index));
}
void FlushUnderTableLock(void* payload) {
    auto& sweep = *static_cast<FlushSweep*>(payload);
    for (sweep.index = 0; sweep.index < StreamRegistry::Count(); ++sweep.index) {
        if (!StreamRegistry::Record(sweep.index) ||
            (StreamRegistry::Record(sweep.index)->flag & 0x83) == 0) continue;
        StreamRegistry::LockAt(sweep.index, StreamRegistry::Record(sweep.index));
        // 8bd208 state 1 is nested inside the table lock's state 0.
        platform::RunWithRuntimeCleanup(FlushEntry, UnlockEntry, &sweep);
    }
}
struct CloseSweep { int closed = 0; };
void CloseUnderTableLock(void* payload) {
    auto& sweep = *static_cast<CloseSweep*>(payload);
    for (int index = 3; index < StreamRegistry::Count(); ++index) {
        if (!StreamRegistry::Record(index)) continue;
        if ((StreamRegistry::Record(index)->flag & 0x83) != 0 &&
            StreamService::Close(StreamRegistry::Record(index)) != -1)
            sweep.closed = static_cast<int>(static_cast<unsigned>(sweep.closed) + 1u);
        if (index < 0x14) continue;
        // The original refetches the table slot after each external operation.
        platform::DeleteCriticalSection(Section(StreamRegistry::Record(index)));
        memory::runtime::Release(StreamRegistry::Record(index));
        StreamRegistry::Record(index) = nullptr;
    }
}
}

Stream**& StreamRegistry::Table() {
    return streamTable;
}
int& StreamRegistry::SlotCount() {
    return streamSlotCount;
}
int StreamRegistry::Count() { return SlotCount(); }
Stream*& StreamRegistry::Record(int index) { return Table()[index]; }
Stream* StreamRegistry::Acquire() {
    Search search;
    ::nfs::thread::ThreadRuntimeLocks::Lock(1);
    platform::RunWithRuntimeCleanup(FindAvailable, UnlockTable, &search);
    return search.result;
}
void StreamRegistry::LockAt(int index, Stream* stream) {
    if (index < 0x14) ::nfs::thread::ThreadRuntimeLocks::Lock(index + 0x10);
    else platform::EnterCriticalSection(Section(stream));
}
void StreamRegistry::UnlockAt(int index, Stream* stream) {
    if (index < 0x14) ::nfs::thread::ThreadRuntimeLocks::Unlock(index + 0x10);
    else platform::LeaveCriticalSection(Section(stream));
}
void StreamRegistry::Lock(Stream* stream) {
    const unsigned address = reinterpret_cast<unsigned>(stream);
    auto& streams = StaticStreams();
    const unsigned first = reinterpret_cast<unsigned>(&streams[0]);
    const unsigned last = reinterpret_cast<unsigned>(&streams[kStaticStreamCount - 1]);
    if (address >= first && address <= last)
        ::nfs::thread::ThreadRuntimeLocks::Lock((static_cast<int>(address - first) >> 5) + 0x10);
    else platform::EnterCriticalSection(Section(stream));
}
void StreamRegistry::Unlock(Stream* stream) {
    const unsigned address = reinterpret_cast<unsigned>(stream);
    auto& streams = StaticStreams();
    const unsigned first = reinterpret_cast<unsigned>(&streams[0]);
    const unsigned last = reinterpret_cast<unsigned>(&streams[kStaticStreamCount - 1]);
    if (address >= first && address <= last)
        ::nfs::thread::ThreadRuntimeLocks::Unlock((static_cast<int>(address - first) >> 5) + 0x10);
    else platform::LeaveCriticalSection(Section(stream));
}
int StreamRegistry::FlushAll(int mode) {
    FlushSweep sweep{mode};
    ::nfs::thread::ThreadRuntimeLocks::Lock(1);
    platform::RunWithRuntimeCleanup(FlushUnderTableLock, UnlockTable, &sweep);
    return mode == 1 ? sweep.flushed : sweep.failure;
}
int StreamRegistry::FlushOutputStreams() {
    return FlushAll(1);
}
int StreamRegistry::CloseAll() {
    CloseSweep sweep;
    ::nfs::thread::ThreadRuntimeLocks::Lock(1);
    platform::RunWithRuntimeCleanup(CloseUnderTableLock, UnlockTable, &sweep);
    return sweep.closed;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x007d7070, nfs::file::StreamRegistry::CloseAll);
NFS_DIAGNOSTIC_CODE(0x007d7070, nfs::file::StreamRegistry::CloseAll);
NFS_BIND_CODE(0x007d7330, nfs::file::StreamRegistry::FlushAll);
NFS_DIAGNOSTIC_CODE(0x007d7330, nfs::file::StreamRegistry::FlushAll);
NFS_BIND_CODE(0x007d7320, nfs::file::StreamRegistry::FlushOutputStreams);
NFS_DIAGNOSTIC_CODE(0x007d7320, nfs::file::StreamRegistry::FlushOutputStreams);
NFS_BIND_CODE(0x007d7a80, nfs::file::StreamRegistry::Acquire);
NFS_DIAGNOSTIC_CODE(0x007d7a80, nfs::file::StreamRegistry::Acquire);
NFS_BIND_CODE(0x007c9390, nfs::file::StreamRegistry::Lock);
NFS_DIAGNOSTIC_CODE(0x007c9390, nfs::file::StreamRegistry::Lock);
NFS_BIND_CODE(0x007c9400, nfs::file::StreamRegistry::Unlock);
NFS_DIAGNOSTIC_CODE(0x007c9400, nfs::file::StreamRegistry::Unlock);
NFS_BIND_CODE(0x007c93d0, nfs::file::StreamRegistry::LockAt);
NFS_DIAGNOSTIC_CODE(0x007c93d0, nfs::file::StreamRegistry::LockAt);
NFS_BIND_CODE(0x007c9440, nfs::file::StreamRegistry::UnlockAt);
NFS_DIAGNOSTIC_CODE(0x007c9440, nfs::file::StreamRegistry::UnlockAt);
