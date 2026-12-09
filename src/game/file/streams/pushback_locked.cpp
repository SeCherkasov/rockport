#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/stream.h"
#include "game/file/streams/registry.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"
#include <cstddef>

namespace nfs::file {
// Borrow the wrapper's original two words across reporting and lock callbacks.
struct __attribute__((may_alias)) StreamLockedPushbackArguments {
    int value;
    Stream* stream;
};
static_assert(sizeof(StreamLockedPushbackArguments) == 8);
static_assert(offsetof(StreamLockedPushbackArguments, value) == 0);
static_assert(offsetof(StreamLockedPushbackArguments, stream) == 4);
namespace {
struct LockedPushback {
    const volatile StreamLockedPushbackArguments& input;
    int result = 0;
    bool armed = false;
};
void PushBackUnderLock(void* payload) {
    auto& request = *static_cast<LockedPushback*>(payload);
    StreamRegistry::Lock(request.input.stream);
    request.armed = true;
    Stream* const stream = request.input.stream;
    const int value = request.input.value;
    request.result = StreamService::PushBackByte(value, stream);
}
void UnlockPushback(void* payload) {
    auto& request = *static_cast<LockedPushback*>(payload);
    if (request.armed) {
        request.armed = false;
        // The finally reads the original stream cell, not the Lock snapshot.
        StreamRegistry::Unlock(request.input.stream);
    }
}
} // namespace

__attribute__((noipa)) int StreamService::PushBackLockedIncoming(
    const volatile StreamLockedPushbackArguments& input) {
    if (input.stream == nullptr) {
        const int reply = ::nfs::runtime::DiagnosticReport::Report(2,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8C8C)), 0x31, nullptr,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8B00)));
        if (reply == 1) asm volatile("int3" : : : "memory");
    }
    LockedPushback request{input};
    platform::RunWithRuntimeCleanup(PushBackUnderLock, UnlockPushback, &request);
    return request.result;
}
} // namespace nfs::file
