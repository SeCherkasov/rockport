#include "game/file/async/queuedfilebundle.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "game/file/async/queued_file_service.h"
#include "game/file/async/queued_file_internal.h"
#include "game/input/replay/session.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"
#include "core/fill.h"
#include "core/hook.h"

namespace nfs::file {
using namespace queued_detail;

bool QueuedFileBundle::TryAdd(QueuedFile* file) {
    const short held = count;
    if (held >= 10 || file->bytesRead != 0 || file->deferredCompletionByte != 0) return false;
    if (held > 0 && str::Compare(file->name, files[0]->name) != 0) return false;

    const int requestedStart = file->offset;
    const int requestedBytes = file->length;
    int low = requestedStart & static_cast<int>(0xfffff800u);
    int high = Add(requestedStart, static_cast<unsigned>(requestedBytes));
    const int reach = Add(totalBytes, static_cast<unsigned>(requestedBytes));
    if (count > 0) {
        if (low > start) low = start;
        if (high < end) high = end;
    }
    const int span = Add(high, 0u - static_cast<unsigned>(low));
    if (span > 0x40000) return false;
    const int slack = static_cast<int>(static_cast<unsigned>(start) -
        static_cast<unsigned>(requestedBytes) - static_cast<unsigned>(end) +
        static_cast<unsigned>(span));
    if (slack > 0x8000) return false;

    unsigned char refuse = static_cast<unsigned char>(
        static_cast<unsigned>(span) * 2u > memory::HeapLargestFreeBlock(0) - 0x10000u);
    unsigned selectedPool = 0;
    if (refuse != 0 && str::CompareN(file->name,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A8EE0)), 5) == 0) {
        const unsigned named = Global<unsigned>(NFS_AT_INT(carStreamingHeapWord));
        refuse = static_cast<unsigned char>(static_cast<unsigned>(span) >
            memory::HeapLargestFreeBlock(named));
        selectedPool = Global<unsigned>(NFS_AT_INT(carStreamingHeapWord));
    }
    const unsigned char asked = static_cast<unsigned char>(
        replay::CurrentSession().Exchange(refuse, 1, 6) != 0);
    if (asked != refuse) refuse = asked;
    if (refuse != 0) return false;

    pool = static_cast<unsigned short>(selectedPool);
    const int slot = count;
    start = low;
    end = high;
    totalBytes = reach;
    files[slot] = file;
    count = static_cast<short>(slot + 1);
    return true;
}

void QueuedFileBundle::BeginRead() {
    const unsigned size = static_cast<unsigned>(end) - static_cast<unsigned>(start);
    const unsigned flags = (static_cast<unsigned char>(pool) & 0xfu) | 0x1040u;
    void* const allocated = memory::HeapAlloc(size, flags);
    buffer = allocated;
    QueuedFileService::Queue(allocated, files[0]->name, static_cast<unsigned>(start), size,
        reinterpret_cast<unsigned>(&QueuedFileBundle::ReadDone), this, nullptr);
    QueuedFile* const moved = Pending().previous;
    Unlink(moved);
    QueuedFile* const head = Pending().next;
    Pending().next = moved;
    Link(head).previous = moved;
    moved->link.previous = PendingSentinel();
    moved->link.next = head;
}

void QueuedFileBundle::Deliver(int status) {
    for (int index = 0; index < count; ++index) {
        QueuedFile* const file = files[index];
        const unsigned source = reinterpret_cast<unsigned>(buffer) +
            static_cast<unsigned>(file->offset) - static_cast<unsigned>(start);
        CopyBlock(file->destination, reinterpret_cast<const void*>(source),
            static_cast<unsigned>(file->length));
        file->CallDoneCallback(status);
        file->Destroy();
        Pool()->ReleaseObject(file);
    }
}
void QueuedFileBundle::ReadDone(void* record, int status) {
    auto* const bundle = static_cast<QueuedFileBundle*>(record);
    bundle->Deliver(status);
    if (bundle == nullptr) return;
    bundle->Delete(1u);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0065e5d0, nfs::file::QueuedFileBundle::ReadDone);
NFS_DIAGNOSTIC_CODE(0x0065e5d0, nfs::file::QueuedFileBundle::ReadDone);
