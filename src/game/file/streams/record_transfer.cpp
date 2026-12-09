#include "game/file/streams/record_transfer.h"
#include "game/file/streams/buffers.h"
#include "game/file/streams/synchronization.h"
#include "game/file/descriptors/registry.h"
#include "game/memory/byte_memory.h"
#include <cstddef>
#include <cstdint>

namespace nfs::file {
struct __attribute__((may_alias)) StreamRecordArguments {
    void* buffer;
    unsigned size;
    unsigned count;
    Stream* stream;
};
static_assert(sizeof(StreamRecordArguments) == 16);
static_assert(offsetof(StreamRecordArguments, buffer) == 0);
static_assert(offsetof(StreamRecordArguments, size) == 4);
static_assert(offsetof(StreamRecordArguments, count) == 8);
static_assert(offsetof(StreamRecordArguments, stream) == 12);

namespace {
// Count and address updates use their raw DWORD view so overflow remains
// defined. Each access obtains the stream again from the borrowed packet.
struct __attribute__((may_alias)) RecordBufferView {
    char* cursor;
    unsigned remaining;
    char* base;
    unsigned flags;
    int descriptor;
    int inlineBuffer;
    int capacity;
};
static_assert(sizeof(RecordBufferView) == 0x1c);
static_assert(offsetof(RecordBufferView, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(RecordBufferView, remaining) == offsetof(Stream, count));
static_assert(offsetof(RecordBufferView, flags) == offsetof(Stream, flag));
static_assert(offsetof(RecordBufferView, descriptor) == offsetof(Stream, file));
static_assert(offsetof(RecordBufferView, capacity) == offsetof(Stream, bufsiz));
static_assert(sizeof(std::uintptr_t) == 4);

class RecordTransfer {
public:
    RecordTransfer(const volatile StreamRecordArguments& arguments, bool output)
        : input(arguments), writing(output) {
        cursor = reinterpret_cast<std::uintptr_t>(input.buffer);
        const unsigned size = input.size;
        total = size * input.count;
        remaining = total;
    }

    unsigned Run() {
        if (remaining == 0) return 0;
        chunk = (State().flags & 0x10c) != 0
            ? static_cast<unsigned>(State().capacity) : 0x1000;
        while (remaining != 0) {
            const unsigned bufferedMask = writing ? 0x108 : 0x10c;
            if ((State().flags & bufferedMask) != 0 && State().remaining != 0) {
                CopyBuffered();
            } else if (remaining >= chunk) {
                if (!TransferDirect()) return Completed();
            } else {
                if (!TransferByte()) return Completed();
            }
        }
        // A destination can overlap this incoming count word.
        return input.count;
    }

private:
    volatile RecordBufferView& State() const {
        return *reinterpret_cast<volatile RecordBufferView*>(input.stream);
    }
    unsigned Completed() const { return (total - remaining) / input.size; }
    void Mark(unsigned flags) {
        const unsigned updated = State().flags | flags;
        State().flags = updated;
    }
    void Advance(unsigned bytes) {
        remaining -= bytes;
        cursor += bytes;
    }
    void CopyBuffered() {
        const unsigned take = remaining < State().remaining
            ? remaining : State().remaining;
        if (writing) {
            const void* const source = reinterpret_cast<const void*>(cursor);
            void* const destination = State().cursor;
            memory::Copy(destination, source, take);
        } else {
            const void* const source = State().cursor;
            void* const destination = reinterpret_cast<void*>(cursor);
            memory::Copy(destination, source, take);
        }
        remaining -= take;
        const unsigned count = State().remaining - take;
        State().remaining = count;
        const std::uintptr_t next = reinterpret_cast<std::uintptr_t>(State().cursor) + take;
        State().cursor = reinterpret_cast<char*>(next);
        cursor += take;
    }
    bool TransferDirect() {
        if (writing && (State().flags & 0x108) != 0 &&
            StreamSynchronization::DrainBuffer(input.stream) != 0) return false;
        const unsigned wanted = chunk != 0 ? remaining - remaining % chunk : remaining;
        const int descriptor = State().descriptor;
        if (writing) {
            const int sent = DescriptorRegistry::Write(
                descriptor, reinterpret_cast<const char*>(cursor), wanted);
            if (sent == -1) { Mark(0x20); return false; }
            Advance(static_cast<unsigned>(sent));
            if (static_cast<unsigned>(sent) < wanted) { Mark(0x20); return false; }
        } else {
            const int received = DescriptorRegistry::Read(
                descriptor, reinterpret_cast<char*>(cursor), static_cast<int>(wanted));
            if (received == 0) { Mark(0x10); return false; }
            if (received == -1) { Mark(0x20); return false; }
            Advance(static_cast<unsigned>(received));
        }
        return true;
    }
    bool TransferByte() {
        if (writing) {
            const int value = *reinterpret_cast<const volatile signed char*>(cursor);
            if (StreamBuffers::WriteByte(value, input.stream) == -1) return false;
            Advance(1);
            chunk = State().capacity > 0 ? static_cast<unsigned>(State().capacity) : 1;
        } else {
            const int value = StreamBuffers::Fill(input.stream);
            if (value == -1) return false;
            *reinterpret_cast<volatile unsigned char*>(cursor) = static_cast<unsigned char>(value);
            Advance(1);
            chunk = static_cast<unsigned>(State().capacity);
        }
        return true;
    }

    const volatile StreamRecordArguments& input;
    bool writing;
    std::uintptr_t cursor;
    unsigned total;
    unsigned remaining;
    unsigned chunk;
};
} // namespace

__attribute__((noipa)) unsigned StreamRecords::TransferIncoming(
    const volatile StreamRecordArguments& input, bool writing) {
    return RecordTransfer(input, writing).Run();
}
} // namespace nfs::file
