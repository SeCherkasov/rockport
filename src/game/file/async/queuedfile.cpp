#if defined(__i386__)
#include "game/message/sequencer/event_client_decompression_storage.h"
#include "game/file/async/queuedfile.h"
#include "game/file/archives/decompression_queue.h"
#include "game/file/archives/archive_decode_cohort.h"
#include "core/original_data/shared/objects.h"
#include "game/file/original_data/objects.h"
#include "platform/debug_break.h"
#include "game/file/async/queued_file_internal.h"
#include "game/file/bfile_system.h"
#include "game/input/replay/session.h"
#include "game/string/shared_string_pool.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/log.h"
#include "platform/win32/render_fp_environment.h"
#include <filesystem>
#include <string>
#include <new>

namespace nfs::file {
using namespace queued_detail;

namespace {
void BenchQueuedName(const char* name, char (&output)[0x100]) {
    ::nfs::platform::render::detail::ScopedNativeFpEnvironment saved;
    static const std::filesystem::path root = [] {
        std::error_code error;
        auto result = std::filesystem::current_path(error);
        if (error) replay::BenchFailure("cannot identify replay resource directory");
        return result;
    }();
    std::filesystem::path path(name);
    if (path.is_absolute()) path = path.lexically_relative(root);
    if (path.empty()) replay::BenchFailure("empty replay resource name");
    // Reject traversal before normalization: a symlink followed by '..' need
    // not identify the same resource as its lexical simplification.
    for (const auto& component : path) {
        if (component == "..") replay::BenchFailure("replay resource is outside isolated assets");
    }
    const auto value = path.lexically_normal().generic_string();
    // The legacy filename length is one byte, including its terminator.
    if (value.size() + 1 > 0xff) replay::BenchFailure("replay resource exceeds one-byte wire length");
    __builtin_memcpy(output, value.c_str(), value.size() + 1);
}
__attribute__((noinline, cold))
void BenchQueuedFileEvent(const char* name) {
    char replayName[0x100];
    BenchQueuedName(name, replayName);
    auto& session = replay::CurrentSession();
    if (session.IsRecording()) {
        const int length = static_cast<int>(str::Length(replayName) + 1u);
        session.Record(static_cast<unsigned>(length), 8, 7);
        session.RecordBytes(reinterpret_cast<const signed char*>(replayName), length, 7);
    } else if (session.IsPlaying()) {
        char recorded[0x100];
        const unsigned length = session.Read(8, 7);
        if (!length || length > 0xff) replay::BenchFailure("invalid replay queued filename length");
        session.ReadBytes(reinterpret_cast<unsigned char*>(recorded), static_cast<int>(length), 7);
        if (recorded[length - 1] != '\0') replay::BenchFailure("replay queued filename is not terminated");
        if (str::Length(recorded) + 1u != length)
            replay::BenchFailure("replay queued filename contains embedded terminator");
        if (str::CompareNoCase(recorded, replayName) != 0) {
            LogError("BENCH_JOYLOG filename mismatch expected=%s actual=%s", recorded, replayName);
            replay::BenchFailure("replay queued filename mismatch");
        }
    }
}
}

QueuedFile* QueuedFile::Construct(void* storage, void* destination, const char* name,
    int offset, int length, unsigned done, void* context,
    const QueuedFileOptions* options) {
    auto* const self = ::new (storage) QueuedFile;
    self->priority = Global<int>(NFS_AT_INT(defaultStreamingPriority));
    self->maxReadBytes = 0x7ffffff;
    self->deferredCompletionByte = 0;  // The other three bytes remain untouched.
    self->unk_28 = 0;
    self->length = length;
    self->destination = destination;
    self->offset = offset;
    self->bytesRead = 0;
    if (options != nullptr) {
        self->priority = options->priority;
        self->maxReadBytes = options->maxReadBytes;
        self->deferredCompletion = options->deferredCompletion;
        self->unk_28 = options->unk_0c;
    }
    self->name = str::SharedStringPool::Current().Allocate(name);
    self->done = done;
    self->context = context;
    self->extra = 0;
    self->hasExtra = 0;
    self->state = 0;
    self->serial = Global<int>(NFS_AT_INT(data_008F8164));
    const unsigned zero = 0;
    __builtin_memcpy(&self->startTime, &zero, sizeof(zero));
    const int serial = Add(Global<int>(NFS_AT_INT(data_008F8164)), 1);
    Global<int>(NFS_AT_INT(data_008F8164)) = serial;
    if (serial > 100000) Global<int>(NFS_AT_INT(data_008F8164)) = 1;

    if (replay::BenchEnabled()) {
        BenchQueuedFileEvent(name);
        return self;
    }
    if (replay::CurrentSession().IsRecording()) {
        const int length = static_cast<int>(str::Length(name) + 1u);
        replay::CurrentSession().Record(static_cast<unsigned>(length), 8, 7);
        replay::CurrentSession().RecordBytes(reinterpret_cast<const signed char*>(name), length, 7);
    } else if (replay::CurrentSession().IsPlaying()) {
        char recorded[0x80];
        const int length = static_cast<int>(replay::CurrentSession().Read(8, 7));
        replay::CurrentSession().ReadBytes(reinterpret_cast<unsigned char*>(recorded), length, 7);
        if (str::CompareNoCase(recorded, name) != 0) ::nfs::platform::BreakIntoDebugger();
    }
    return self;
}

void QueuedFile::Destroy() {
    ArchiveDecodeCohort::CancelRequest(this);
    str::SharedStringPool::Current().Release(name);
}
void QueuedFile::SetExtra(unsigned value) {
    extra = value;
    hasExtra = 1;
}
void QueuedFile::CallDoneCallback(int cancelled) {
    using DoneTwo = void(void*, int);
    using DoneThree = void(void*, int, unsigned);
    const unsigned callback = done;
    if (callback == 0) return;
    ArchiveDecodeCohort::BeforeCallback(this, cancelled);
    if (hasExtra != 0) {
        reinterpret_cast<DoneThree*>(callback)(context, cancelled, extra);
        return;
    }
    reinterpret_cast<DoneTwo*>(callback)(context, cancelled);
}
void QueuedFile::ReadDone(void* record) {
    auto* const file = static_cast<QueuedFile*>(record);
    if (file->deferredCompletionByte == 0) {
        file->state = 2;
        return;
    }
    const int cursor = ResourceDecompressionQueue::WriteCursor();
    const int slot = cursor % 32;
    message::DecompressionRingWords()[slot] = reinterpret_cast<unsigned>(file);
    ResourceDecompressionQueue::WriteCursor() = Add(cursor, 1);
}
int QueuedFile::ComparePriority(void* first, void* second) {
    return static_cast<QueuedFile*>(first)->priority >=
        static_cast<QueuedFile*>(second)->priority ? 1 : 0;
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0065a980, nfs::file::QueuedFile::ReadDone);
NFS_DIAGNOSTIC_CODE(0x0065a980, nfs::file::QueuedFile::ReadDone);
NFS_BIND_CODE(0x0064ccd0, nfs::file::QueuedFile::ComparePriority);
NFS_DIAGNOSTIC_CODE(0x0064ccd0, nfs::file::QueuedFile::ComparePriority);
#endif
