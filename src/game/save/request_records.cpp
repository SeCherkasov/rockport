#include "game/string/byte_string.h"
#include "game/save/request_records.h"
#include "game/save/storage_consumers.h"
#include "game/save/requests.h"

#include "core/original.h"

namespace nfs::sweep11 {
void NFS_THISCALL ResetTriple_f3d1a(void*);
}
namespace nfs::save {
namespace {
template <class T>
volatile T& Field(void* base, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
volatile T& Cell(T& value) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(&value);
}
SaveFileEntry* EntryAt(SaveTableRecord& table, unsigned offset) {
    const unsigned storage = reinterpret_cast<unsigned>(Cell(table.records));
    return reinterpret_cast<SaveFileEntry*>(storage + offset);
}
}

unsigned SaveRequest::InitializeHeader(unsigned value) {
    auto& header = *reinterpret_cast<SaveHeaderRecord*>(payload);
    Cell(header.status) = ~0u;
    Cell(kind) = 2;
    Cell(header.value) = value;
    sweep11::ResetTriple_f3d1a(header.triple);
    return value;
}

char* SaveNameRecord::Initialize(const char* source, const unsigned* extra) {
    Clear();
    char* const reply = ::nfs::str::bytes::CopyPadded(name, source, sizeof(name));
    if (extra != nullptr) {
        // Forward DWORD copies deliberately permit source/destination overlap.
        for (unsigned index = 0; index != 4; ++index) {
            Cell(metadata[index]) = Cell(extra[index]);
        }
    }
    return reply;
}
char* SaveRequest::InitializeName(const char* name, const unsigned* metadata) {
    return reinterpret_cast<SaveNameRecord*>(payload)->Initialize(name, metadata);
}

void SaveRequest::BeginTable(unsigned count) {
    auto& table = *reinterpret_cast<SaveTableRecord*>(payload);
    Cell(kind) = 0x10;
    Cell(table.count) = count;
    Cell(table.completed) = 0;
    Cell(table.mark) = 0;
    void* const storage = StorageMemory::Allocate(count * sizeof(SaveFileEntry));
    Cell(table.records) = static_cast<SaveFileEntry*>(storage);
}
void SaveRequest::InitializeTable(unsigned count, const char* const* names,
                                  unsigned value, const unsigned* metadata) {
    BeginTable(count);
    if (count != 0) {
        auto& table = *reinterpret_cast<SaveTableRecord*>(payload);
        for (unsigned index = 0; index < count; ++index) {
            SaveFileEntry* const entry = EntryAt(table, index * sizeof(SaveFileEntry));
            entry->Initialize(Cell(names[index]), value, 0, 0, metadata);
        }
    }
}
void SaveRequest::InitializePairs(unsigned count, const SaveRequestPair* pairs,
                                  const unsigned* metadata) {
    BeginTable(count);
    auto& table = *reinterpret_cast<SaveTableRecord*>(payload);
    for (unsigned index = 0; index < count; ++index) {
        SaveFileEntry* const entry = EntryAt(table, index * sizeof(SaveFileEntry));
        const unsigned value = Cell(pairs[index].value);
        const char* const name = Cell(pairs[index].name);
        entry->Initialize(name, value, 0, 0, metadata);
    }
}

void* SaveRequest::DescribeDelete(int requestedKind, const void* handle, int extra) {
    auto& description = *reinterpret_cast<SaveDeleteRecord*>(payload);
    Cell(description.kind) = requestedKind;
    Cell(kind) = 0x20;
    Cell(description.extra) = extra;
    if (requestedKind == 1) {
        void* const inner = Field<void*>(const_cast<void*>(handle), 0);
        Cell(description.namedRecord) = inner;
        return inner;
    }
    void* const address = const_cast<void*>(handle);
    Cell(description.handle) = address;
    return address;
}

}  // namespace nfs::save
