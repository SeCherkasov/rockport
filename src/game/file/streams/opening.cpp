#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/stream.h"
#include "game/file/streams/registry.h"
#include "game/file/descriptors/open.h"
#include "game/runtime/thread_errors.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::file {
struct __attribute__((may_alias)) StreamOpenArguments {
    const char* filename;
    const char* mode;
    int sharing;
};
static_assert(sizeof(StreamOpenArguments) == 12);
static_assert(offsetof(StreamOpenArguments, filename) == 0);
static_assert(offsetof(StreamOpenArguments, mode) == 4);
static_assert(offsetof(StreamOpenArguments, sharing) == 8);
namespace {
void ReportOpenArgument(int line, unsigned message) {
    const int reply = ::nfs::runtime::DiagnosticReport::Report(2,
        reinterpret_cast<const char*>(NFS_AT(rdata_008B8B54)), line, nullptr,
        reinterpret_cast<const char*>(message));
    if (reply == 1) asm volatile("int3" : : : "memory");
}
void CheckOpenArguments(const volatile StreamOpenArguments& input) {
    if (input.filename == nullptr) ReportOpenArgument(0x36, NFS_AT(rdata_008B8B5C));
    if (*reinterpret_cast<const volatile signed char*>(input.filename) == 0)
        ReportOpenArgument(0x37, NFS_AT(rdata_008B8B40));
    if (input.mode == nullptr) ReportOpenArgument(0x38, NFS_AT(rdata_008B8B30));
    if (*reinterpret_cast<const volatile signed char*>(input.mode) == 0)
        ReportOpenArgument(0x39, NFS_AT(rdata_008B8B1C));
}
struct OpenRequest {
    const volatile StreamOpenArguments& input;
    Stream* acquired;
    Stream* result = nullptr;
};
void OpenAcquiredStream(void* payload) {
    auto& request = *static_cast<OpenRequest*>(payload);
    Stream* const stream = request.acquired;
    const int sharing = request.input.sharing;
    const char* const mode = request.input.mode;
    const char* const filename = request.input.filename;
    request.result = DescriptorOpen::OpenByMode(filename, mode, sharing, stream);
}
void UnlockAcquiredStream(void* payload) {
    StreamRegistry::Unlock(static_cast<OpenRequest*>(payload)->acquired);
}
} // namespace

__attribute__((noipa)) Stream* StreamService::OpenIncoming(
    const volatile StreamOpenArguments& input) {
    CheckOpenArguments(input);
    Stream* const acquired = StreamRegistry::Acquire();
    if (acquired == nullptr) {
        runtime::ThreadErrors::Number() = 24;
        return nullptr;
    }
    OpenRequest request{input, acquired};
    // Acquire returns with this record's section held. The native finally is
    // armed only on success and releases that held record on normal/unwind.
    platform::RunWithRuntimeCleanup(OpenAcquiredStream, UnlockAcquiredStream, &request);
    return request.result;
}
Stream* StreamService::OpenDefaultSharing(const char* filename, const char* mode) {
    return Open(filename, mode, 0x40);
}
} // namespace nfs::file
