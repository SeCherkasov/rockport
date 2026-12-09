#pragma once

namespace nfs::file {
// Allocation tags are linked records consumed by the installed file allocator.
// They carry original resource names, flags and allocation-site diagnostics.
struct FileAllocationNote {
    unsigned kind;
    unsigned value;
    const FileAllocationNote* next;
};
static_assert(sizeof(FileAllocationNote) == 12);

// The installed allocator may change in callbacks. Each operation obtains it
// again; clients never retain a pointer across allocation or release.
class FileAllocator {
public:
    static void* Allocate(unsigned bytes, const FileAllocationNote* notes);
    static void Release(void* block);
};
}  // namespace nfs::file
