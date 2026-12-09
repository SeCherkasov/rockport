#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/byte_input.h"
#include "game/file/streams/buffers.h"
#include "game/file/streams/registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <bit>

namespace nfs::file {
struct __attribute__((may_alias)) StreamByteInputArguments { Stream* stream; };
static_assert(sizeof(StreamByteInputArguments) == 4);
static_assert(offsetof(StreamByteInputArguments, stream) == 0);
namespace {
struct __attribute__((may_alias)) BufferedInputView {
    char* cursor;
    int remaining;
};
static_assert(sizeof(BufferedInputView) == 8);
static_assert(offsetof(BufferedInputView, cursor) == offsetof(Stream, ptr));
static_assert(offsetof(BufferedInputView, remaining) == offsetof(Stream, count));
volatile BufferedInputView& Buffer(Stream* stream) {
    return *reinterpret_cast<volatile BufferedInputView*>(stream);
}
struct LockedByteRead {
    const volatile StreamByteInputArguments& input;
    volatile int result = -1;
    volatile bool armed = false;
};
void ReadUnderLock(void* payload) {
    auto& read = *static_cast<LockedByteRead*>(payload);
    StreamRegistry::Lock(read.input.stream);
    read.armed = true;
    const int remaining = std::bit_cast<int>(
        static_cast<unsigned>(Buffer(read.input.stream).remaining) - 1u);
    Buffer(read.input.stream).remaining = remaining;
    if (Buffer(read.input.stream).remaining >= 0) {
        char* const cursor = Buffer(read.input.stream).cursor;
        const int character = *reinterpret_cast<const volatile unsigned char*>(cursor);
        char* const next = reinterpret_cast<char*>(
            reinterpret_cast<unsigned>(Buffer(read.input.stream).cursor) + 1u);
        Buffer(read.input.stream).cursor = next;
        read.result = character;
    } else {
        read.result = StreamBuffers::Fill(read.input.stream);
    }
}
void UnlockByteRead(void* payload) {
    auto& read = *static_cast<LockedByteRead*>(payload);
    if (read.armed) {
        read.armed = false;
        StreamRegistry::Unlock(read.input.stream);
    }
}
}  // namespace

__attribute__((noipa)) int StreamByteInput::ReadIncoming(
        const volatile StreamByteInputArguments& input, int reportLine) {
    if (input.stream == nullptr &&
            ::nfs::runtime::DiagnosticReport::Report(2, reinterpret_cast<const char*>(NFS_AT(rdata_008B8CA4)),
                reportLine, nullptr, reinterpret_cast<const char*>(NFS_AT(rdata_008B8B00))) == 1)
        __asm__ volatile("int3");
    LockedByteRead read{input};
    platform::RunWithRuntimeCleanup(ReadUnderLock, UnlockByteRead, &read);
    return read.result;
}
}  // namespace nfs::file
