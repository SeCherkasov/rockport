#include "game/thread/system_mutex.h"
#include "game/file/bfile.h"
#include "game/file/cache/bfile_cache.h"
#include "game/file/cache/resident_catalog.h"
#include "game/file/bfile_system.h"
#include "game/file/bfile_backend.h"
#include "game/file/filesystem/disculatordriver.h"
#include "game/file/async/file_sync.h"
#include "game/file/filesystem/device_files.h"
#include "game/memory/allocation/heap.h"
#include "game/string/shared_string_pool.h"
#include "game/runtime/original_data/objects.h"
#include "game/time/clock.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include <new>

namespace nfs::str { char* Concat(char* dst, const char* head, const char* tail); }

namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline char RetryDrive() { return Global<char>(NFS_AT(data_008F945C)); }
int AddWords(int value, unsigned amount) {
    return static_cast<int>(static_cast<unsigned>(value) + amount);
}
void CopyBytes(void* to, const void* from, unsigned bytes) {
    void* destination = to;
    const void* source = from;
    unsigned words = bytes >> 2;
    __asm__ volatile("rep movsl" : "+D"(destination), "+S"(source), "+c"(words) : : "memory");
    unsigned rest = bytes & 3u;
    __asm__ volatile("rep movsb" : "+D"(destination), "+S"(source), "+c"(rest) : : "memory");
}
}  // namespace

void BFile::Flush() {
    if (this->buffer_used == 0) {
        return;
    }
    FileSync::Write(static_cast<FileHandleRecord*>(this->backend), this->buffer_origin, this->buffer,
                  this->buffer_used, 0x64);
    this->buffer_used = 0;
    this->buffer_origin = this->position;
}

void BFile::CacheBackend() {
    if (this->backend == nullptr) {
        return;
    }
    if (this->cache != nullptr) {
        return;
    }
    if (this->mode != 1) {
        return;
    }

    CacheEntry* const entry = static_cast<CacheEntry*>(BFileCache::Create(
        this->name, this->backend, static_cast<unsigned>(this->length)));
    entry->refs = AddWords(entry->refs, 1);
    this->cache = entry;
}

void BFile::Destroy() {
    if (this->buffer != nullptr) {
        if (this->buffer_used != 0) {
            FileSync::Write(static_cast<FileHandleRecord*>(this->backend), this->buffer_origin, this->buffer,
                          this->buffer_used, 0x64);
            this->buffer_used = 0;
            this->buffer_origin = this->position;
        }
        memory::HeapFree(this->buffer);
        this->buffer = nullptr;
    }

    this->link.next->prev = this->link.prev;
    this->link.prev->next = this->link.next;
    *kOpenCount = AddWords(*kOpenCount, ~0u);

    // A length of -1 means the open never succeeded, and then there is nothing
    // to close and no reference to drop.
    if (this->length >= 0) {
        if (this->cache != nullptr) {
            this->cache->refs = AddWords(this->cache->refs, ~0u);
        } else if (this->backend != nullptr) {
            FileOperations::OnDone(
                FileRequests::Close(static_cast<FileHandleRecord*>(this->backend), 100, 0),
                &DisculatorDriver::CompleteClose);
        }
        this->length = -1;
    }

    ReleaseName(this->name);
}

BFile* BFile::Delete(unsigned flags) {
    Destroy();
    if ((flags & 1) != 0) {
        (*kPool)->ReleaseObject(this);
    }
    return this;
}

void BFile::OpenBackend() {
    const int mode = this->mode;

    if (mode != 2 && mode != 6) {
        // Both out-parameters are two words wide: the failure arm of
        // 0x007EE073 zeroes [p] and [p+4] of each. Only the first word of the
        // second one is read back here.
        unsigned first[2];
        unsigned second[2];
        if (DeviceFiles::Query(this->name, 1, first, second) != 0) {
            this->length = static_cast<int>(second[0]);
        }
    } else {
        unsigned openMode = static_cast<unsigned>(mode);
        if (mode == 2) {
            FileHandleRecord* const existing = FileSync::Open(this->name, 1, 0x64);
            if (existing != nullptr) {
                FileSync::Close(existing, 0x64);
                openMode = 0;
            }
        }

        (void)::nfs::time::ReadTicker();

        unsigned op = FileRequests::Open(this->name, openMode, 0x64, 0);
        int status = FileOperations::Wait(op);
        unsigned answer = static_cast<unsigned>(FileOperations::Complete(op));

        if (status == 1) {
            this->backend = reinterpret_cast<FileHandleRecord*>(answer);
        } else if (RetryDrive() != '\0') {
            char path[200];
            path[0] = RetryDrive();
            path[1] = ':';
            path[2] = '\\';
            path[3] = '\0';
            ::nfs::str::Concat(path, path, this->name);

            op = FileRequests::Open(path, openMode, 0x64, 0);
            status = FileOperations::Wait(op);
            answer = static_cast<unsigned>(FileOperations::Complete(op));
            if (status == 1) {
                this->backend = reinterpret_cast<FileHandleRecord*>(answer);
            }

            // The third attempt tests the backend again at 0x0064D6AD.
            // The intervening 0x006CBA50 returned zero without side effects.
            if (this->backend == nullptr) {
                op = FileRequests::Open(path, openMode, 0x64, 0);
                status = FileOperations::Wait(op);
                answer = static_cast<unsigned>(FileOperations::Complete(op));
                if (status == 1) {
                    this->backend = reinterpret_cast<FileHandleRecord*>(answer);
                }
            }
        }
    }

    if (this->backend == nullptr) {
        return;
    }

    (void)::nfs::time::ReadTicker();
    const unsigned op = FileRequests::Size(
        static_cast<FileHandleRecord*>(this->backend), 0x64, 0);
    const int status = FileOperations::Wait(op);
    const unsigned answer = static_cast<unsigned>(FileOperations::Complete(op));
    if (status == 1) {
        this->length = static_cast<int>(answer);
    }
}

void BFile::Seek(int offset, int origin) {
    if (origin == 0) {
        this->position = offset;
    } else if (origin == 1) {
        this->position = static_cast<int>(static_cast<unsigned>(this->length) - static_cast<unsigned>(offset));
    } else if (origin == 2) {
        this->position = AddWords(this->position, static_cast<unsigned>(offset));
    }
}

BFile* BFile::Construct(void* storage, const char* path, int mode) {
    auto* const self = ::new (storage) BFile;
    ListNode* const handles = OpenFileHandles();
    ListNode* const tail = handles->prev;
    tail->next = &self->link;
    handles->prev = &self->link;
    self->link.prev = tail;
    self->link.next = handles;
    *kOpenCount = AddWords(*kOpenCount, 1);

    self->name = str::SharedStringPool::Current().Allocate(path);
    self->cache = nullptr;
    self->mode = mode;
    self->length = -1;
    self->position = 0;
    self->backend = nullptr;
    self->orphan = 0;
    self->pending = 0;
    self->buffer_origin = 0;
    self->buffer_used = 0;
    self->buffer_size = 0;
    self->buffer = nullptr;

    if (mode == 6 || mode == 2) {
        CacheEntry* const stale = BFileCache::Touch(self->name);
        if (stale != nullptr) {
            stale->link.prev->next = stale->link.next;
            stale->link.next->prev = stale->link.prev;
            BFileCache::DestroyEntry(stale);
            (*kPool)->ReleaseObject(stale);
        }
        self->buffer_size = 0x2000;
        self->buffer = ::nfs::memory::HeapAlloc(0x2000u, 0u);
    }

    CacheEntry* const cached = BFileCache::Touch(path);
    if (cached != nullptr && self->mode == 1) {
        cached->refs = AddWords(cached->refs, 1);
        self->backend = cached->backend;
        self->cache = cached;
        self->length = cached->length;
        return self;
    }

    if (ResidentFileCatalog::Find(self->name) != nullptr) {
        self->length = ResidentFileCatalog::Find(self->name)->length;
        return self;
    }

    self->OpenBackend();
    if (self->length >= 0) {
        if (self->mode == 2) {
            self->position = self->length;
        }
        self->CacheBackend();
    }
    return self;
}

void BFile::Write(const void* data, unsigned bytes) {
    auto* const file = this;
    unsigned mark = file->position;

    if (file->buffer_origin + file->buffer_used != mark &&
        file->buffer_used != 0u) {
        ::nfs::file::FileSync::Write(
            static_cast<FileHandleRecord*>(file->backend), file->buffer_origin,
            file->buffer, file->buffer_used, 0x64u);
        mark = file->position;
        file->buffer_used = 0u;
        file->buffer_origin = mark;
    }

    if (static_cast<int>(file->buffer_used + bytes) >
            file->buffer_size &&
        file->buffer_used != 0u) {
        ::nfs::file::FileSync::Write(
            static_cast<FileHandleRecord*>(file->backend), file->buffer_origin,
            file->buffer, file->buffer_used, 0x64u);
        mark = file->position;
        file->buffer_used = 0u;
        file->buffer_origin = mark;
    }

    if (static_cast<int>(bytes) > file->buffer_size) {
        ::nfs::file::FileSync::Write(static_cast<FileHandleRecord*>(file->backend), mark, data,
                                            bytes, 0x64u);
    } else {
        const unsigned held = file->buffer_used;
        if (held == 0u) {
            file->buffer_origin = mark;
        }
        CopyBytes(static_cast<unsigned char*>(file->buffer) + held, data, bytes);
        file->buffer_used = held + bytes;
    }

    const int moved = AddWords(file->position, bytes);
    file->position = moved;
    if (moved > file->length) {
        file->length = moved;
    }
}

void BFile::QueueRead(void* buffer, int length, Completion* done, void* context) {
    auto* const handle = this;
    (void)::nfs::time::bGetTicker();

    int span = length;
    if (AddWords(handle->position, static_cast<unsigned>(span)) > handle->length) {
        span = static_cast<int>(static_cast<unsigned>(handle->length) - static_cast<unsigned>(handle->position));
    }

    ResidentFile* const cached = ResidentFileCatalog::Find(handle->name);
    if (cached != nullptr && handle->position < cached->available) {
        const int missing = AddWords(handle->position, static_cast<unsigned>(span) - static_cast<unsigned>(cached->available));
        if (missing > 0) {
            ::nfs::FillBlock(
                static_cast<unsigned char*>(buffer) + (static_cast<int>(static_cast<unsigned>(span) - static_cast<unsigned>(missing))),
                0x21212121u, static_cast<unsigned>(missing));
            span = static_cast<int>(static_cast<unsigned>(span) - static_cast<unsigned>(missing));
        }
        ::nfs::CopyBlock(buffer,
                         static_cast<unsigned char*>(cached->data) +
                             handle->position,
                         static_cast<unsigned>(span));
        handle->position = AddWords(handle->position, static_cast<unsigned>(span));
        if (done != nullptr) {
            done(context);
        }
        return;
    }

    BFileSystem::RequestMutex().Lock();

    auto* request = static_cast<BFileRequest*>((*kPool)->Allocate());
    if (request != nullptr) {
        ::new (request) BFileRequest;
        request->offset = handle->position;
        request->operation = nullptr;
        request->file = this;
        request->destination = buffer;
        request->length = span;
        request->done = done;
        request->context = context;
    } else {
        request = ::nfs::Opaque<BFileRequest*>(nullptr);
    }

    ListNode* const sentinel = PendingFileRequests();
    ListNode* const tail = sentinel->prev;
    tail->next = reinterpret_cast<ListNode*>(request);
    sentinel->prev = reinterpret_cast<ListNode*>(request);
    request->link.prev = tail;
    request->link.next = sentinel;
    *kPendingTotal = AddWords(*kPendingTotal, 1);
    handle->pending = AddWords(handle->pending, 1);

    BFileSystem::RequestMutex().Unlock();

    if (handle->backend != nullptr) {
        const unsigned read = FileRequests::Read(static_cast<FileHandleRecord*>(handle->backend),
            static_cast<unsigned>(handle->position), buffer, static_cast<unsigned>(span),
            100, reinterpret_cast<unsigned>(request));
        FileOperations::OnDone(read, &BFileSystem::ReadCompleted);
        handle->position = AddWords(handle->position, static_cast<unsigned>(span));
        return;
    }

    // The kind the queue is told is the file's own where that is 1 or 6, and
    // otherwise 2 for kind 2 and 1 for everything else.
    int kind = handle->mode;
    if (kind != 1 && kind != 6) {
        kind = (kind == 2 ? 1 : 0) + 1;
    }
    const unsigned open = FileRequests::Open(handle->name, static_cast<unsigned>(kind),
        100, reinterpret_cast<unsigned>(request));
    FileOperations::OnDone(open, &BFileSystem::BackendReady);

    void* const stream_owner = handle->backend;
    if (stream_owner != nullptr && handle->cache == nullptr &&
        handle->mode == 1) {
        CacheEntry* const stream = static_cast<CacheEntry*>(BFileCache::Create(
            handle->name, stream_owner, static_cast<unsigned>(handle->length)));
        stream->refs = AddWords(stream->refs, 1);
        handle->cache = stream;
    }

    handle->position = AddWords(handle->position, static_cast<unsigned>(span));
}

int BFile::Size(const BFile* file) {
    if (file == nullptr) {
        return 0;
    }
    const int length = file->length;
    return length >= 0 ? length : 0;
}
int BFile::Position(const BFile* file) {
    return file != nullptr && file->length >= 0 ? file->position : 0;
}

// Legacy entries keep their exact calling convention and pointer results.
void NFS_THISCALL HandleFlush(FileHandle* self) { self->Flush(); }
void NFS_THISCALL HandleCache(FileHandle* self) { self->CacheBackend(); }
void NFS_THISCALL HandleDestroy(FileHandle* self) { self->Destroy(); }
FileHandle* NFS_THISCALL HandleDelete(FileHandle* self, unsigned flags) { return self->Delete(flags); }
void NFS_THISCALL OpenLowLevel(FileHandle* self) { self->OpenBackend(); }
void NFS_THISCALL HandleSeek(FileHandle* self, int offset, int origin) { self->Seek(offset, origin); }
FileHandle* NFS_THISCALL HandleConstruct(FileHandle* self, const char* path, int mode) {
    return BFile::Construct(self, path, mode);
}
void NFS_THISCALL bFile_Write(void* self, const void* data, unsigned bytes) {
    static_cast<BFile*>(self)->Write(data, bytes);
}
void NFS_THISCALL ServeReadRequest_65e760(void* self, void* buffer, int length,
                                          void* done, void* context) {
    static_cast<BFile*>(self)->QueueRead(buffer, length,
        reinterpret_cast<BFile::Completion*>(done), context);
}
int bFileSize(void* file) { return BFile::Size(static_cast<BFile*>(file)); }
int GuardedField_64d910(void* file) { return BFile::Position(static_cast<BFile*>(file)); }
}  // namespace nfs::file

NFS_BIND_CODE(0x0064d7c0, nfs::file::HandleFlush);
NFS_DIAGNOSTIC_CODE(0x0064d7c0, nfs::file::HandleFlush);
NFS_BIND_CODE(0x0065e720, nfs::file::HandleCache);
NFS_DIAGNOSTIC_CODE(0x0065e720, nfs::file::HandleCache);
NFS_BIND_CODE(0x0065ad80, nfs::file::HandleDestroy);
NFS_DIAGNOSTIC_CODE(0x0065ad80, nfs::file::HandleDestroy);
NFS_BIND_CODE(0x0065ae90, nfs::file::HandleDelete);
NFS_DIAGNOSTIC_CODE(0x0065ae90, nfs::file::HandleDelete);
NFS_BIND_CODE(0x0064d600, nfs::file::OpenLowLevel);
NFS_DIAGNOSTIC_CODE(0x0064d600, nfs::file::OpenLowLevel);
NFS_BIND_CODE(0x0064d780, nfs::file::HandleSeek);
NFS_DIAGNOSTIC_CODE(0x0064d780, nfs::file::HandleSeek);
NFS_BIND_CODE(0x0065f510, nfs::file::HandleConstruct);
NFS_DIAGNOSTIC_CODE(0x0065f510, nfs::file::HandleConstruct);
NFS_BIND_CODE(0x0064d7f0, nfs::file::bFile_Write);
NFS_DIAGNOSTIC_CODE(0x0064d7f0, nfs::file::bFile_Write);
NFS_BIND_CODE(0x0065e760, nfs::file::ServeReadRequest_65e760);
NFS_DIAGNOSTIC_CODE(0x0065e760, nfs::file::ServeReadRequest_65e760);
NFS_BIND_CODE(0x0064d8f0, nfs::file::bFileSize);
NFS_DIAGNOSTIC_CODE(0x0064d8f0, nfs::file::bFileSize);
NFS_BIND_CODE(0x0064d910, nfs::file::GuardedField_64d910);
NFS_DIAGNOSTIC_CODE(0x0064d910, nfs::file::GuardedField_64d910);
