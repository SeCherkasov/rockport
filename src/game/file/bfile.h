#pragma once

#include "game/file/bfile_records.h"
#include "core/original.h"

namespace nfs::file {

// Pool 4662e0 receives block size 0x40 and count 0x44 at Open 65f680.
// The final two words are not initialized or interpreted by these methods.
struct BFile {
    ListNode link;
    int mode;
    int length;
    int position;
    void* backend;
    CacheEntry* cache;
    int orphan;
    int pending;
    const char* name;
    unsigned buffer_origin;
    unsigned buffer_used;
    int buffer_size;
    void* buffer;
    unsigned unknown_38[2];

    using Completion = void(void*);
    static BFile* Construct(void* storage, const char* path, int mode);
    void OpenBackend();
    void Flush();
    void Write(const void* data, unsigned bytes);
    void QueueRead(void* destination, int length, Completion* done, void* context);
    void Seek(int offset, int origin);
    void CacheBackend();
    void Destroy();
    BFile* Delete(unsigned flags);
    static int Size(const BFile* file);
    static int Position(const BFile* file);
};
static_assert(sizeof(BFile) == 0x40);
static_assert(offsetof(BFile, mode) == 0x08);
static_assert(offsetof(BFile, length) == 0x0c);
static_assert(offsetof(BFile, position) == 0x10);
static_assert(offsetof(BFile, backend) == 0x14);
static_assert(offsetof(BFile, cache) == 0x18);
static_assert(offsetof(BFile, orphan) == 0x1c);
static_assert(offsetof(BFile, pending) == 0x20);
static_assert(offsetof(BFile, name) == 0x24);
static_assert(offsetof(BFile, buffer_origin) == 0x28);
static_assert(offsetof(BFile, buffer_used) == 0x2c);
static_assert(offsetof(BFile, buffer_size) == 0x30);
static_assert(offsetof(BFile, buffer) == 0x34);
using FileHandle = BFile;
using bFile = BFile;

}  // namespace nfs::file
