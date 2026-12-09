#include "game/file/bfile_system.h"
#include "game/memory/allocation/heap.h"

#include "core/hook.h"
#include "game/time/clock.h"

// Public file operations retain their legacy entries and use the canonical owners.

namespace nfs::file {
namespace {
inline int LengthOrZero(int length) { return length < 0 ? 0 : length; }
}  // namespace

// How long a file is, or -1 if it is not there at all. Note that this differs
// from Exists below in exactly one way and it is not the return value: this one
// asks the open to wait, and Exists does not.
int GetSize(const char* path) {
    BFile* const handle = BFileSystem::Open(path, 1, 1);
    if (handle == nullptr) {
        return -1;
    }
    const int length = LengthOrZero(handle->length);
    BFileSystem::Close(handle);
    return length;
}

// Not a boolean. It answers length + 1, so that 0 means "no such file" and a
// zero-length file that does exist still answers 1. Reading it as a bool is
// correct; reading the non-zero value as a size is not.
//
// The call to Timer_Read at the top has no result and no side effect this
// function uses. It is a profiling stamp that outlived whatever read it back.
int Exists(const char* path) {
    (void)::nfs::time::bGetTicker();

    BFile* const handle = BFileSystem::Open(path, 1, 0);
    if (handle == nullptr) {
        return 0;
    }
    const int length = handle->length;
    BFileSystem::Close(handle);
    return static_cast<int>(static_cast<unsigned>(length) + 1u);
}

// The only asynchronous entry point: it queues the read and returns, and the
// caller learns it landed from the callback. The handle is the caller's and is
// not closed here.
void ReadAt(BFile* handle, void* dst, int length, void (*done)(void*),
            void* param) {
    if (handle == nullptr || handle->length < 0) {
        return;
    }
    handle->QueueRead(dst, length, done, param);
}

// The same thing with the wait folded in.
void Read(BFile* handle, void* dst, int length) {
    if (handle != nullptr && handle->length >= 0) {
        handle->QueueRead(dst, length, nullptr, nullptr);
    }
    BFileSystem::Wait(handle);
}

// Open, allocate, read the whole thing, wait, close. The allocation flags get
// one adjustment on the way through, and it is the only interesting line in
// the function: bits 6..12 of the flags word name the heap the block comes
// from, and if that field is either empty or exactly 0x10 the request is
// steered to 0x2000 instead. What that constant selects is not established
// here — what matters is that it is a correction to the CALLER's flags, so
// passing them straight through would put the block on a different heap.
void* ReadWhole(const char* path, int* length_out, unsigned flags) {
    BFile* const handle = BFileSystem::Open(path, 1, 1);
    if (handle == nullptr) {
        return nullptr;
    }

    if (length_out != nullptr) {
        *length_out = LengthOrZero(handle->length);
    }

    const unsigned heap = (flags >> 6) & 0x1ffc;
    if (heap == 0 || heap == 0x10) {
        flags |= 0x2000;
    }

    void* const block = memory::HeapAlloc(LengthOrZero(handle->length), flags);
    if (block != nullptr && handle->length >= 0) {
        handle->QueueRead(block, LengthOrZero(handle->length), nullptr, nullptr);
    }

    BFileSystem::Wait(handle);
    BFileSystem::Close(handle);
    return block;
}

// Mode 6 is append, mode 2 is create-and-write. Nothing else separates these
// two, which is why they are two functions of the same forty-eight bytes.
void Append(const char* path, const void* data, int length) {
    BFile* const handle = BFileSystem::Open(path, 6, 1);
    if (handle == nullptr) {
        return;
    }
    handle->Write(data, static_cast<unsigned>(length));
    BFileSystem::Close(handle);
}

void Write(const char* path, const void* data, int length) {
    BFile* const handle = BFileSystem::Open(path, 2, 1);
    if (handle == nullptr) {
        return;
    }
    handle->Write(data, static_cast<unsigned>(length));
    BFileSystem::Close(handle);
}

// Open for reading and let go: true if the open worked. This is the boolean
// Exists is mistaken for, and it costs the same.
bool Touch(const char* path) {
    BFile* const handle = BFileSystem::Open(path, 1, 1);
    if (handle == nullptr) {
        return false;
    }
    BFileSystem::Close(handle);
    return true;
}

// Closing someone else's handle. Same tail as the rest, with a null check in
// front of it.
void Close(BFile* handle) {
    if (handle == nullptr) {
        return;
    }
    BFileSystem::Close(handle);
}

void Wait(BFile* handle) {
    BFileSystem::Wait(handle);
}

// Not a wait: one service pass and an answer. With no handle it reports on the
// whole system.
bool IsIdle(BFile* handle) {
    return BFileSystem::IsIdle(handle);
}

}  // namespace nfs::file

NFS_BIND_CODE(0x0065f740, nfs::file::GetSize);
NFS_DIAGNOSTIC_CODE(0x0065f740, nfs::file::GetSize);
NFS_BIND_CODE(0x0065f7a0, nfs::file::Exists);
NFS_DIAGNOSTIC_CODE(0x0065f7a0, nfs::file::Exists);
NFS_BIND_CODE(0x0065f800, nfs::file::ReadAt);
NFS_DIAGNOSTIC_CODE(0x0065f800, nfs::file::ReadAt);
NFS_BIND_CODE(0x0065f830, nfs::file::Read);
NFS_DIAGNOSTIC_CODE(0x0065f830, nfs::file::Read);
NFS_BIND_CODE(0x0065f860, nfs::file::ReadWhole);
NFS_DIAGNOSTIC_CODE(0x0065f860, nfs::file::ReadWhole);
NFS_BIND_CODE(0x0065f940, nfs::file::Append);
NFS_DIAGNOSTIC_CODE(0x0065f940, nfs::file::Append);
NFS_BIND_CODE(0x0065f9a0, nfs::file::Write);
NFS_DIAGNOSTIC_CODE(0x0065f9a0, nfs::file::Write);
NFS_BIND_CODE(0x0065fa10, nfs::file::Touch);
NFS_DIAGNOSTIC_CODE(0x0065fa10, nfs::file::Touch);
NFS_BIND_CODE(0x0065aed0, nfs::file::Close);
NFS_DIAGNOSTIC_CODE(0x0065aed0, nfs::file::Close);
NFS_BIND_CODE(0x0065f640, nfs::file::Wait);
NFS_DIAGNOSTIC_CODE(0x0065f640, nfs::file::Wait);
NFS_BIND_CODE(0x0065ea40, nfs::file::IsIdle);
NFS_DIAGNOSTIC_CODE(0x0065ea40, nfs::file::IsIdle);
