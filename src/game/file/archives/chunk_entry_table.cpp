#include "game/file/archives/chunk_entry_table.h"

#include "game/message/events/chunk_handlers.h"
#include <cstddef>

namespace nfs::file {
struct __attribute__((may_alias)) ChunkEntryArguments {
    void* volatile chunk;
    volatile unsigned context;
};
static_assert(sizeof(ChunkEntryArguments) == 8);
static_assert(offsetof(ChunkEntryArguments, context) == 4);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned ResolveTable(unsigned chunk) {
    const unsigned char flags =
        *reinterpret_cast<const volatile unsigned char*>(chunk + 4u);
    const unsigned stored = ReadWord(chunk + 12u);
    return (flags & 2u) != 0 ? stored + chunk : stored;
}
}

unsigned ChunkEntryTable::LoadEntriesBorrowed(volatile ChunkEntryArguments* arguments) {
    const unsigned chunk = reinterpret_cast<unsigned>(arguments->chunk);
    const unsigned table = ResolveTable(chunk);
    unsigned count = ReadWord(table);
    if (count == 0) return table;
    void* const context = reinterpret_cast<void*>(arguments->context);
    unsigned entry = table + 16u;
    unsigned reply = table;
    do {
        const unsigned id = ReadWord(entry);
        auto* const handler = message::chunk_handlers::FindLoader(id);
        reply = reinterpret_cast<unsigned>(handler);
        if (handler != nullptr) {
            const unsigned offset = ReadWord(entry + 8u);
            reply = handler(reinterpret_cast<void*>(entry + offset), context);
        }
        entry += 16u;
        --count;
    } while (count != 0);
    return reply;
}

unsigned ChunkEntryTable::DispatchRecordsBorrowed(volatile ChunkEntryArguments* arguments) {
    const unsigned chunk = reinterpret_cast<unsigned>(arguments->chunk);
    const unsigned table = ResolveTable(chunk);
    unsigned count = ReadWord(table);
    const unsigned prefix = ReadWord(table + 8u);
    const unsigned data = table + 16u + prefix + count * 20u;
    if (count == 0) return count;
    unsigned entry = table + 16u;
    unsigned index = 0;
    do {
        if (ReadWord(entry) != 0) {
            // Native reloads original S8 before reading this record's offset.
            const unsigned argument = arguments->context;
            const unsigned offset = ReadWord(entry + 16u);
            message::chunk_handlers::DispatchRecord(
                reinterpret_cast<void*>(data + offset), argument);
        }
        count = ReadWord(table);
        ++index;
        entry += 20u;
    } while (index < count);
    return count;
}
}  // namespace nfs::file
