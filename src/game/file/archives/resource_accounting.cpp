#include "game/file/archives/resource_file.h"
#include "game/file/archives/chunk_loader.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
namespace {
// Borrowed prefixes: these rings and chunk spans share the native data image.
struct __attribute__((may_alias)) ResourceAccountingRecord {
    ResourceAccountingRecord* next;
    ResourceAccountingRecord* previous;
    unsigned unknown08;
    unsigned kind;
    unsigned char unknown10[0x2c];
    void* data;
    unsigned size;
};
struct __attribute__((may_alias)) ChunkAccountingRecord {
    unsigned id;
    unsigned payload_bytes;
};
static_assert(offsetof(ResourceAccountingRecord, previous) ==
              offsetof(ResourceFile, link) + offsetof(ListNode, prev));
static_assert(offsetof(ResourceAccountingRecord, kind) == offsetof(ResourceFile, kind));
static_assert(offsetof(ResourceAccountingRecord, data) == offsetof(ResourceFile, data));
static_assert(offsetof(ResourceAccountingRecord, size) == offsetof(ResourceFile, size));
static_assert(sizeof(ChunkAccountingRecord) == sizeof(ChunkHeader));
static_assert(offsetof(ChunkAccountingRecord, id) == offsetof(ChunkHeader, id));
static_assert(offsetof(ChunkAccountingRecord, payload_bytes) ==
              offsetof(ChunkHeader, payload_bytes));

struct PayloadTotals {
    unsigned bytes = 0;
    unsigned count = 0;
};

PayloadTotals CountPayloads(const volatile ResourceAccountingRecord& file, unsigned tag) {
    PayloadTotals result;
    const unsigned data = reinterpret_cast<unsigned>(file.data);
    if (data == 0) return result;
    const unsigned end = data + file.size;
    unsigned cursor = data;
    while (cursor != end) {
        const auto* const chunk =
            reinterpret_cast<const volatile ChunkAccountingRecord*>(cursor);
        if (tag == 0 || chunk->id == tag) {
            result.bytes += chunk->payload_bytes;
            ++result.count;
        }
        cursor += chunk->payload_bytes + sizeof(ChunkHeader);
    }
    return result;
}
}  // namespace

unsigned ResourceFile::SumLoadedChunkPayloads(unsigned kind, unsigned tag,
                                             unsigned* count) {
    PayloadTotals total;
    auto* const head = reinterpret_cast<const volatile ResourceAccountingRecord*>(
        NFS_AT(bss_009259A4));
    auto* current = reinterpret_cast<const volatile ResourceAccountingRecord*>(
        head->previous);
    while (current != head) {
        const unsigned actualKind = current->kind;
        // Native6590B7..BE: zero selects every kind, including nonzero kinds.
        if (actualKind == kind || kind == 0) {
            const PayloadTotals file = CountPayloads(*current, tag);
            total.bytes += file.bytes;
            total.count += file.count;
        }
        current = reinterpret_cast<const volatile ResourceAccountingRecord*>(
            current->previous);
    }
    if (count != nullptr) *count = total.count;
    return total.bytes;
}

unsigned SumChunks_659130(unsigned tag, unsigned* count) {
    return ResourceFile::SumLoadedChunkPayloads(0, tag, count);
}
}  // namespace nfs::file

namespace nfs::sweep23 {
unsigned SumBlocks_659090(unsigned kind, unsigned tag, unsigned* count) {
    return file::ResourceFile::SumLoadedChunkPayloads(kind, tag, count);
}
}

NFS_BIND_CODE(0x00659090, nfs::sweep23::SumBlocks_659090);
NFS_DIAGNOSTIC_CODE(0x00659090, nfs::sweep23::SumBlocks_659090);
NFS_BIND_CODE(0x00659130, nfs::file::SumChunks_659130);
NFS_DIAGNOSTIC_CODE(0x00659130, nfs::file::SumChunks_659130);
