#include "game/file/streams/stream.h"
#include "game/file/streams/record_transfer.h"
#include "game/file/streams/registry.h"
#include "platform/runtime_cleanup.h"
#include <cstddef>

namespace nfs::file {
// Both entry packets have the same four pointer/word slots. Write keeps the
// public const buffer contract; this borrowed view only reads its pointer bits.
struct __attribute__((may_alias)) StreamTransferArguments {
    void* buffer;
    unsigned size;
    unsigned count;
    Stream* stream;
};
static_assert(sizeof(StreamTransferArguments) == 16);
static_assert(offsetof(StreamTransferArguments, buffer) == 0);
static_assert(offsetof(StreamTransferArguments, size) == 4);
static_assert(offsetof(StreamTransferArguments, count) == 8);
static_assert(offsetof(StreamTransferArguments, stream) == 12);
namespace {
struct RecordTransfer {
    const volatile StreamTransferArguments& input;
    bool writing;
    unsigned result = 0;
    bool armed = false;
};
void TransferUnderLock(void* payload) {
    auto& request = *static_cast<RecordTransfer*>(payload);
    StreamRegistry::Lock(request.input.stream);
    request.armed = true;
    Stream* const stream = request.input.stream;
    const unsigned count = request.input.count;
    const unsigned size = request.input.size;
    void* const buffer = request.input.buffer;
    request.result = request.writing
        ? StreamRecords::Write(buffer, size, count, stream)
        : StreamRecords::Read(buffer, size, count, stream);
}
void UnlockTransfer(void* payload) {
    auto& request = *static_cast<RecordTransfer*>(payload);
    if (request.armed) {
        request.armed = false;
        // The native finally reloads the original fourth word after transfer.
        StreamRegistry::Unlock(request.input.stream);
    }
}
unsigned RunTransfer(const volatile StreamTransferArguments& input, bool writing) {
    RecordTransfer request{input, writing};
    platform::RunWithRuntimeCleanup(TransferUnderLock, UnlockTransfer, &request);
    return request.result;
}
} // namespace

__attribute__((noipa)) unsigned StreamService::ReadIncoming(
    const volatile StreamTransferArguments& input) {
    return RunTransfer(input, false);
}
__attribute__((noipa)) unsigned StreamService::WriteIncoming(
    const volatile StreamTransferArguments& input) {
    return RunTransfer(input, true);
}
} // namespace nfs::file
