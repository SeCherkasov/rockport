#include "game/runtime/diagnostics/diagnostic_report.h"
#include "game/file/streams/synchronization.h"
#include "game/file/streams/buffers.h"
#include "game/file/streams/stream.h"
#include "game/file/streams/registry.h"
#include "game/file/descriptors/registry.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original.h"
#include "game/runtime/original_data/objects.h"


namespace nfs::file {
// Closing callbacks may update the original stream argument through an alias.
struct __attribute__((may_alias)) StreamCloseArguments {
    Stream* stream;
};
static_assert(sizeof(StreamCloseArguments) == 4);
static_assert(offsetof(StreamCloseArguments, stream) == 0);

namespace {
struct __attribute__((may_alias)) ClosingRecord {
    char* ptr;
    int count;
    char* base;
    int flag;
    int file;
    int charbuf;
    int bufsiz;
    char* tmpname;
};
static_assert(sizeof(ClosingRecord) == sizeof(Stream));
static_assert(offsetof(ClosingRecord, flag) == offsetof(Stream, flag));
static_assert(offsetof(ClosingRecord, file) == offsetof(Stream, file));
static_assert(offsetof(ClosingRecord, tmpname) == offsetof(Stream, tmpname));
volatile ClosingRecord& Record(Stream* stream) {
    return *reinterpret_cast<volatile ClosingRecord*>(stream);
}

void ReportMissingStream(int line, unsigned message) {
    if (::nfs::runtime::DiagnosticReport::Report(2,
            reinterpret_cast<const char*>(NFS_AT(rdata_008B8AF4)), line, nullptr,
            reinterpret_cast<const char*>(message)) == 1)
        __asm__ volatile("int3");
}

// The inner operation owns its initial record, independently of the argument
// cell that Report can change. Descriptor failure retains the temporary name.
int ReleaseRecord(Stream* held) {
    int result = -1;
    if ((Record(held).flag & 0x83) != 0) {
        result = StreamSynchronization::DrainBuffer(held);
        StreamBuffers::Release(held);
        const int descriptor = Record(held).file;
        if (DescriptorRegistry::Close(descriptor) < 0) {
            result = -1;
        } else if (Record(held).tmpname != nullptr) {
            char* const name = Record(held).tmpname;
            memory::runtime::Release(name);
            Record(held).tmpname = nullptr;
        }
    }
    Record(held).flag = 0;
    return result;
}

struct LockedClose {
    const volatile StreamCloseArguments& input;
    int result = -1;
    bool armed = false;
};

void CloseUnderLock(void* payload) {
    auto& close = *static_cast<LockedClose*>(payload);
    StreamRegistry::Lock(close.input.stream);
    close.armed = true;
    Stream* const stream = close.input.stream;
    close.result = StreamService::CloseLocked(stream);
}

void UnlockClosedStream(void* payload) {
    auto& close = *static_cast<LockedClose*>(payload);
    if (close.armed) {
        close.armed = false;
        StreamRegistry::Unlock(close.input.stream);
    }
}
}  // namespace

__attribute__((noipa)) int StreamService::CloseIncoming(
        const volatile StreamCloseArguments& input) {
    if (input.stream == nullptr)
        ReportMissingStream(0x30, NFS_AT(rdata_008B8B00));
    if ((Record(input.stream).flag & 0x40) != 0) {
        Record(input.stream).flag = 0;
        return -1;
    }
    LockedClose close{input};
    platform::RunWithRuntimeCleanup(CloseUnderLock, UnlockClosedStream, &close);
    return close.result;
}

__attribute__((noipa)) int StreamService::CloseLockedIncoming(
        const volatile StreamCloseArguments& input) {
    Stream* const held = input.stream;
    if (input.stream == nullptr)
        ReportMissingStream(0x71, NFS_AT(rdata_008B8AD0));
    return ReleaseRecord(held);
}
}  // namespace nfs::file
