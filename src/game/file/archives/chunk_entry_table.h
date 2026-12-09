#pragma once

namespace nfs::file {
struct ChunkEntryArguments;

// Dispatches the two entry-table formats carried by resolver chunks.
class ChunkEntryTable final {
public:
    __attribute__((naked)) static unsigned LoadEntries(void* chunk, void* context);
    __attribute__((naked)) static unsigned DispatchRecords(void* chunk, unsigned argument);

private:
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned LoadEntriesBorrowed(volatile ChunkEntryArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned DispatchRecordsBorrowed(volatile ChunkEntryArguments* arguments);
};
}  // namespace nfs::file
