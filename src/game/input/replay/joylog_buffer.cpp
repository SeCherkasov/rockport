#include "game/input/replay/joylog_buffer.h"
#include "game/input/replay/session.h"
#include "platform/debug_break.h"

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/file/legacy/file.h"
#include "game/file/archives/resource_lookup_tables.h"
#include "game/memory/pools/objpool.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/dead/objects.h"
#include "game/input/original_data/objects.h"
#include <cstdint>
#include <new>

namespace nfs::str {
char* Copy(char* destination, const char* source);
}
namespace nfs::file {
extern const char kJoylogNone[] __asm__("rdata_008A85D8");
extern const char kJoylogConfig[] __asm__("rdata_008A85C0");
extern const char kJoylogJoyEvents[] __asm__("rdata_008A85A4");
extern const char kJoylogTimeStep[] __asm__("rdata_008A858C");
extern const char kJoylogChecksum[] __asm__("rdata_008A8574");
extern const char kJoylogLoopCounter[] __asm__("rdata_008A8558");
extern const char kJoylogQueuedFileStatus[] __asm__("rdata_008A8534");
extern const char kJoylogQueuedFileName[] __asm__("rdata_008A8514");
extern const char kJoylogMoviePlayerStatus[] __asm__("rdata_008A84F0");
extern const char kJoylogMemoryCard[] __asm__("rdata_008A84D4");
extern const char kJoylogRandom[] __asm__("rdata_008A84BC");
extern const char kJoylogPrintf[] __asm__("rdata_008A84A4");
extern const char kJoylogSoundLoading[] __asm__("rdata_008A8484");
extern const char kJoylogPathfinderTimeout[] __asm__("rdata_008A8460");

constinit ReplayRecord replayRecords[kReplayRecordCount]{
    {0x00, kJoylogNone, 0x00, 0x00, {}},
    {0x01, kJoylogConfig, 0x00, 0x00, {}},
    {0x02, kJoylogJoyEvents, 0x00, 0x00, {}},
    {0x03, kJoylogTimeStep, 0x10, 0x00, {}},
    {0x04, kJoylogChecksum, 0x00, 0x00, {}},
    {0x05, kJoylogLoopCounter, 0x00, 0x00, {}},
    {0x06, kJoylogQueuedFileStatus, 0x10, 0x00, {}},
    {0x07, kJoylogQueuedFileName, 0x00, 0x00, {}},
    {0x08, kJoylogMoviePlayerStatus, 0x00, 0x00, {}},
    {0x09, kJoylogMemoryCard, 0x00, 0x00, {}},
    {0x0a, kJoylogRandom, 0x00, 0x00, {}},
    {0x0b, kJoylogPrintf, 0x00, 0x01, {}},
    {0x0c, kJoylogSoundLoading, 0x00, 0x00, {}},
    {0x0d, kJoylogPathfinderTimeout, 0x00, 0x00, {}},
};

void* Open_65f680(void* name, unsigned mode, unsigned unused);
void NFS_THISCALL ServeReadRequest_65e760(void* self, void* buffer, int length,
                                       void* done, void* context);
}
namespace nfs::replay {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

int Add32(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) + static_cast<unsigned>(right));
}
int Subtract32(int left, int right) {
    return static_cast<int>(static_cast<unsigned>(left) - static_cast<unsigned>(right));
}

bool IsSkipped(unsigned kind) {
    // Nibble values 14 and 15 used to read zero bytes in the adjacent arc table.
    return kind < file::kReplayRecordCount && file::replayRecords[kind].skip != 0;
}
}  // namespace

JoylogBuffer* JoylogBuffer::Construct(void* storage, const char* name, int end) {
    auto* const buffer = new (storage) JoylogBuffer;
    buffer->streamEnd = end;
    str::Copy(buffer->path, name);
    buffer->position = 0;
    buffer->pending = 0;
    buffer->windowEnd = 0;
    buffer->windowBase = 0;
    FillWords(buffer->data, 0, 0x1000u);
    return buffer;
}

JoylogBuffer* JoylogBuffer::Create(const char* name, int end) {
    struct Creation {
        const char* name;
        int end;
        JoylogBuffer* buffer = nullptr;
        volatile bool cleanup = false;
    } creation{name, end};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& operation = *static_cast<Creation*>(payload);
            operation.buffer = static_cast<JoylogBuffer*>(
                memory::runtime::Allocate(sizeof(JoylogBuffer)));
            if (operation.buffer != nullptr) {
                operation.cleanup = true;
                Construct(operation.buffer, operation.name, operation.end);
                operation.cleanup = false;
            }
        },
        [](void* payload) {
            auto& operation = *static_cast<Creation*>(payload);
            if (operation.cleanup) {
                operation.cleanup = false;
                memory::runtime::Release(operation.buffer);
            }
        }, &creation);
    return creation.buffer;
}

void JoylogBuffer::Release() {
    ReleaseValidatedBenchInput(this);
    memory::runtime::Release(this);
}

void JoylogBuffer::LoadWindow(int from) {
    position = from;
    int length = Subtract32(streamEnd, from);
    if (length > 0x4000) {
        length = 0x4000;
    } else if (length <= 0) {
        return;
    }
    if (CopyValidatedBenchWindow(*this, from, length)) {
        windowBase = position;
        windowEnd = Add32(position, length);
        return;
    }
    auto* const handle = static_cast<file::FileHandle*>(file::Open_65f680(path, 1u, 1u));
    if (handle != nullptr) {
        handle->position = position;
        if (handle->length >= 0) {
            file::ServeReadRequest_65e760(handle, data, length, nullptr, nullptr);
        }
    }
    file::Wait(handle);
    if (handle != nullptr) {
        if (handle->pending > 0) {
            handle->orphan = 1;
        } else {
            file::HandleDestroy(handle);
            memory::ObjPool::ReleaseObjectTo(
                Global<memory::ObjPool*>(NFS_AT(bss_00925914)), handle);
        }
    }
    const int start = position;
    windowBase = start;
    windowEnd = Add32(start, length);
}

unsigned JoylogBuffer::DecodeEntry(JoylogEntry& entry, const unsigned char* source) {
    entry.width = source[0] >> 4;
    entry.kind = source[0] & 0xf;
    const int length = entry.width;
    unsigned value = 0;
    for (int left = length; left != 0; --left) {
        value = (value << 8) | source[left];
    }
    entry.value = value;
    return static_cast<unsigned>(length) + 1u;
}

unsigned JoylogBuffer::ReadEntryAt(JoylogEntry& entry, unsigned at) const {
    const auto* const source = reinterpret_cast<const unsigned char*>(
        reinterpret_cast<std::uintptr_t>(data) + (at - static_cast<unsigned>(windowBase)));
    return DecodeEntry(entry, source) + at;
}

void JoylogBuffer::Refill() {
    const int loaded = windowEnd;
    const int cursor = position;
    if (Subtract32(loaded, cursor) < 0x100 && loaded != streamEnd) {
        LoadWindow(cursor);
    }
}

const unsigned char* JoylogBuffer::CompleteRecordAt(int at) const {
    if (at < windowBase || at >= windowEnd || at >= streamEnd) return nullptr;

    const unsigned offset = static_cast<unsigned>(at) - static_cast<unsigned>(windowBase);
    if (offset >= sizeof(data)) return nullptr;

    const auto* const header = data + offset;
    const unsigned recordSize = (*header >> 4) + 1;
    if (recordSize > sizeof(data) - offset ||
        recordSize > static_cast<unsigned>(windowEnd) - static_cast<unsigned>(at) ||
        recordSize > static_cast<unsigned>(streamEnd) - static_cast<unsigned>(at)) {
        return nullptr;
    }
    return header;
}

unsigned JoylogBuffer::GetData(unsigned /*bits*/, unsigned channel) {
    unsigned kind = 0;
    unsigned value = 0;
    do {
        if (position >= streamEnd) return 0;
        Refill();
        const int cursor = position;
        const unsigned char* const header = CompleteRecordAt(cursor);
        if (header == nullptr) {
            if (BenchEnabled()) BenchFailure("truncated replay record");
            position = streamEnd;
            return 0;
        }
        const unsigned length = *header >> 4;
        kind = *header & 0xfu;
        value = 0;
        for (unsigned byte = length; byte != 0; --byte) {
            value = (value << 8) | header[byte];
        }
        position = Add32(cursor, static_cast<int>(length) + 1);
    } while (IsSkipped(kind));

    int cursor = position;
    while (cursor < streamEnd) {
        Refill();
        const unsigned char* const record = CompleteRecordAt(cursor);
        if (record == nullptr) {
            if (BenchEnabled()) BenchFailure("truncated replay lookahead");
            position = streamEnd;
            break;
        }
        const unsigned char header = *record;
        cursor = Add32(cursor, static_cast<int>(header >> 4) + 1);
        if (!IsSkipped(header & 0xfu)) {
            break;
        }
        position = cursor;
    }
    // The header supplies the stored width; the caller supplies the channel.
    if (kind != channel) {
        if (BenchEnabled()) BenchFailure("replay channel mismatch");
        Keep(ScanNearby());
        ::nfs::platform::BreakIntoDebugger();
        position = streamEnd;
    }
    return value;
}

void JoylogBuffer::Flush() {
    const int remaining = Subtract32(position, windowBase);
    if (remaining <= 0) return;
    file::Write(path, data, remaining);
    windowBase = position;
    pending = 0;
}

int JoylogBuffer::ScanNearby() const {
    const int start = windowBase;
    const int limit = streamEnd;
    int cursor = start;
    if (cursor >= limit) return cursor;
    const int guard = Add32(position, 0x28);
    for (;;) {
        if (cursor >= guard) break;
        const int other = windowEnd;
        if (other != 0 && cursor >= other) break;
        const unsigned width = data[static_cast<unsigned>(Subtract32(cursor, start))] >> 4;
        cursor = Add32(cursor, static_cast<int>(width) + 1);
        if (cursor >= limit) break;
    }
    return cursor;
}
}  // namespace nfs::replay

// Legacy entries preserve the original argument and stack conventions.
namespace nfs::input {
void* NFS_THISCALL Construct_64c790(void* self, const char* path, int end) {
    return replay::JoylogBuffer::Construct(self, path, end);
}
void NFS_THISCALL Load_65fde0(void* self, int position) {
    static_cast<replay::JoylogBuffer*>(self)->LoadWindow(position);
}
unsigned NFS_THISCALL GetData_65ffd0(void* self, unsigned bits, unsigned channel) {
    return static_cast<replay::JoylogBuffer*>(self)->GetData(bits, channel);
}
void NFS_THISCALL Flush_65fdb0(void* self) {
    static_cast<replay::JoylogBuffer*>(self)->Flush();
}
unsigned NFS_THISCALL ReadRecordAt_659900(void* self, int* entry, unsigned position) {
    return static_cast<replay::JoylogBuffer*>(self)->ReadEntryAt(
        *reinterpret_cast<replay::JoylogEntry*>(entry), position);
}
}  // namespace nfs::input
namespace nfs::sweep23 {
int NFS_THISCALL JoylogBuffer_PrintNearbyJoylogEntries(void* self, int /*unused*/) {
    return static_cast<replay::JoylogBuffer*>(self)->ScanNearby();
}
}  // namespace nfs::sweep23
namespace nfs::file {
unsigned NFS_THISCALL JoylogBuffer_AddEntry(void* self, int* entry, unsigned position) {
    return static_cast<replay::JoylogBuffer*>(self)->AddEntry(
        *reinterpret_cast<replay::JoylogEntry*>(entry), position);
}
unsigned ReadRecord_64c820(int* entry, const unsigned char* source) {
    return replay::JoylogBuffer::DecodeEntry(*reinterpret_cast<replay::JoylogEntry*>(entry), source);
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064c790, nfs::input::Construct_64c790);
NFS_DIAGNOSTIC_CODE(0x0064c790, nfs::input::Construct_64c790);
NFS_BIND_CODE(0x0065fde0, nfs::input::Load_65fde0);
NFS_DIAGNOSTIC_CODE(0x0065fde0, nfs::input::Load_65fde0);
NFS_BIND_CODE(0x0065ffd0, nfs::input::GetData_65ffd0);
NFS_DIAGNOSTIC_CODE(0x0065ffd0, nfs::input::GetData_65ffd0);
NFS_BIND_CODE(0x0065fdb0, nfs::input::Flush_65fdb0);
NFS_DIAGNOSTIC_CODE(0x0065fdb0, nfs::input::Flush_65fdb0);
NFS_BIND_CODE(0x00659900, nfs::input::ReadRecordAt_659900);
NFS_DIAGNOSTIC_CODE(0x00659900, nfs::input::ReadRecordAt_659900);
NFS_BIND_CODE(0x00659930, nfs::sweep23::JoylogBuffer_PrintNearbyJoylogEntries);
NFS_DIAGNOSTIC_CODE(0x00659930, nfs::sweep23::JoylogBuffer_PrintNearbyJoylogEntries);
NFS_BIND_CODE(0x0064c7d0, nfs::file::JoylogBuffer_AddEntry);
NFS_DIAGNOSTIC_CODE(0x0064c7d0, nfs::file::JoylogBuffer_AddEntry);
NFS_BIND_CODE(0x0064c820, nfs::file::ReadRecord_64c820);
NFS_DIAGNOSTIC_CODE(0x0064c820, nfs::file::ReadRecord_64c820);
