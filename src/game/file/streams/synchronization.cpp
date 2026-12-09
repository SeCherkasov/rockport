#include "game/file/streams/synchronization.h"
#include "game/file/streams/registry.h"
#include "game/file/descriptors/registry.h"
#include "platform/runtime_cleanup.h"
#include <bit>

namespace nfs::file {
struct __attribute__((may_alias)) StreamSynchronizationArguments { Stream* stream; };
static_assert(sizeof(StreamSynchronizationArguments) == 4);
static_assert(offsetof(StreamSynchronizationArguments, stream) == 0);

namespace {
struct __attribute__((may_alias)) BufferedOutputRecord {
    char* cursor;
    int remaining;
    char* base;
    int flags;
    int descriptor;
};
static_assert(sizeof(BufferedOutputRecord) == offsetof(Stream, charbuf));
static_assert(offsetof(BufferedOutputRecord, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(BufferedOutputRecord, remaining) == offsetof(Stream, count));
static_assert(offsetof(BufferedOutputRecord, base) == offsetof(Stream, base));
static_assert(offsetof(BufferedOutputRecord, flags) == offsetof(Stream, flag));
static_assert(offsetof(BufferedOutputRecord, descriptor) == offsetof(Stream, file));

volatile BufferedOutputRecord& Output(Stream* stream) {
    return *reinterpret_cast<volatile BufferedOutputRecord*>(stream);
}
int PendingBytes(Stream* held) {
    char* const cursor = Output(held).cursor;
    char* const base = Output(held).base;
    return std::bit_cast<int>(reinterpret_cast<unsigned>(cursor) -
                              reinterpret_cast<unsigned>(base));
}
void ResetCursor(Stream* held) {
    char* const base = Output(held).base;
    Output(held).cursor = base;
    Output(held).remaining = 0;
}
struct LockedFlush {
    const volatile StreamSynchronizationArguments& input;
    volatile int result = -1;
    volatile bool armed = false;
};
void FlushUnderLock(void* payload) {
    auto& flush = *static_cast<LockedFlush*>(payload);
    StreamRegistry::Lock(flush.input.stream);
    flush.armed = true;
    Stream* const stream = flush.input.stream;
    flush.result = StreamSynchronization::FlushAndCommit(stream);
}
void UnlockFlushedStream(void* payload) {
    auto& flush = *static_cast<LockedFlush*>(payload);
    if (flush.armed) {
        flush.armed = false;
        StreamRegistry::Unlock(flush.input.stream);
    }
}
}  // namespace

int StreamSynchronization::DrainBuffer(Stream* stream) {
    Stream* const held = stream;
    int result = 0;
    if ((Output(held).flags & 3) == 2 && (Output(held).flags & 0x108) != 0) {
        const int pending = PendingBytes(held);
        if (pending > 0) {
            char* const base = Output(held).base;
            const int descriptor = Output(held).descriptor;
            const int written = DescriptorRegistry::Write(descriptor, base,
                                                          static_cast<unsigned>(pending));
            if (written == pending) {
                if ((Output(held).flags & 0x80) != 0)
                    Output(held).flags = Output(held).flags & ~2;
            } else {
                Output(held).flags = Output(held).flags | 0x20;
                result = -1;
            }
        }
    }
    ResetCursor(held);
    return result;
}

__attribute__((noipa)) int StreamSynchronization::CommitIncoming(
        const volatile StreamSynchronizationArguments& input) {
    if (DrainBuffer(input.stream) != 0) return -1;
    if ((Output(input.stream).flags & 0x4000) == 0) return 0;
    const int descriptor = Output(input.stream).descriptor;
    return DescriptorRegistry::Commit(descriptor) != 0 ? -1 : 0;
}

__attribute__((noipa)) int StreamSynchronization::FlushIncoming(
        const volatile StreamSynchronizationArguments& input) {
    if (input.stream == nullptr) return StreamRegistry::FlushAll(0);
    LockedFlush flush{input};
    platform::RunWithRuntimeCleanup(FlushUnderLock, UnlockFlushedStream, &flush);
    return flush.result;
}
}  // namespace nfs::file
