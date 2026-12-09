#pragma once
#include "game/file/bfile_records.h"
#include <cstddef>

namespace nfs::memory { struct SlotPool; }

namespace nfs::file {

struct ResourceSplitArguments;

struct ResourceFile {
    using Completion = void(unsigned context);
    ListNode link;
    unsigned char owns_data;
    unsigned char unknown_09[3];
    unsigned kind;
    unsigned flags;
    unsigned file_offset;
    unsigned size_override;
    const char* name;
    const char* unknown_20;
    const char* allocation_name;
    unsigned allocation_flags;
    unsigned pending_reads;
    unsigned loaded;
    Completion* completion;
    unsigned completion_context;
    void* data;
    unsigned size;
    unsigned unknown_44;
    unsigned unknown_48;
    unsigned unknown_4c;

    static ResourceFile* Create(const char* path, unsigned kind, unsigned flags,
                                unsigned offset, unsigned size);
    static ResourceFile* Construct(void* storage, const char* name, unsigned kind,
                                   unsigned flags, unsigned offset, unsigned size);
    void Destroy();
    void FinishLoading();
    bool SplitAndLoadData();
    static void Unload(ResourceFile* file);
    static void UnloadKind(unsigned kind);
    static unsigned SumLoadedChunkPayloads(unsigned kind, unsigned tag,
                                          unsigned* count);
    void AllocateMemory(unsigned char forced);
    void FreeMemory();
    void SetName(const char* name);
    void SetAllocation(unsigned flags, const char* label);
    void LoadData(void* chunks);
    void UnloadData();
    // The queue posts this cdecl callback with the resource as its context.
    // The compatibility entry returns that same pointer in EAX.
    static ResourceFile* CompleteRead(ResourceFile* resource);
    unsigned BeginLoad(Completion* callback, unsigned context);

private:
    friend struct ResourceFileChunkEntries;
    static bool SplitAndLoadBorrowed(ResourceSplitArguments& arguments, bool ownsOriginal);
};
static_assert(sizeof(ResourceFile) == 0x50);
static_assert(offsetof(ResourceFile, link) + offsetof(ListNode, prev) == 4);
static_assert(offsetof(ResourceFile, kind) == 0x0c);
static_assert(offsetof(ResourceFile, name) == 0x1c);
static_assert(offsetof(ResourceFile, allocation_flags) == 0x28);
static_assert(offsetof(ResourceFile, pending_reads) == 0x2c);
static_assert(offsetof(ResourceFile, loaded) == 0x30);
static_assert(offsetof(ResourceFile, completion) == 0x34);
static_assert(offsetof(ResourceFile, data) == 0x3c);
static_assert(offsetof(ResourceFile, size) == 0x40);

class ResourceLoading {
public:
    static memory::SlotPool* InitializeFilePool();
    static memory::SlotPool* FilePool();
    static int Service();

private:
    static memory::SlotPool*& FilePoolSlot();
};

}  // namespace nfs::file
