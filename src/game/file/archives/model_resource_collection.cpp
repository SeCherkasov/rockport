#include "game/car/original_data/car_resource_slots.h"
#include "game/car/render/car_part_name_resolver.h"
#include "game/file/archives/stream_pack_loader_state.h"
#include "game/file/archives/model_resource_collection.h"

#include <cstddef>
#include "core/opaque.h"
#include "game/file/archives/stream_pack_registry.h"
#include "game/render/geometry/buffer_allocation.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void* NFS_THISCALL CarPartDatabase_NewGetCarPart(
    void* self, int model, int slot, unsigned key, void* cursor, int variant);
}  // namespace nfs::frontend

namespace nfs::sweep03 {
int NFS_THISCALL RideInfo_GetSpecialLODRangeForCarSlot(
    void* self, unsigned code, int* outFirst, int* outLast, unsigned char extra);
}  // namespace nfs::sweep03

namespace nfs::file {

// These name the caller's physical cells, including those reread after output
// stores or enumeration callbacks. They are never copied wholesale.
struct __attribute__((may_alias)) ModelKindAppendArguments {
    void* source;
    unsigned* output;
    int count;
    int capacity;
    int firstKind;
    int lastKind;
};
struct __attribute__((may_alias)) ModelSlotCollectArguments {
    unsigned* output;
    int capacity;
};
struct __attribute__((may_alias)) ModelAddressAppendArguments {
    void* record;
    unsigned* output;
    int written;
};
static_assert(sizeof(ModelKindAppendArguments) == 24);
static_assert(offsetof(ModelKindAppendArguments, lastKind) == 20);
static_assert(sizeof(ModelSlotCollectArguments) == 8);
static_assert(sizeof(ModelAddressAppendArguments) == 12);

namespace {
template<class T> volatile T& Cell(const void* object, unsigned offset) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(Opaque(
        static_cast<unsigned char*>(const_cast<void*>(object)) + offset));
}

int NextIndex(int index) {
    return static_cast<int>(static_cast<unsigned>(index) + 1u);
}

struct ResourceWordArray {
    unsigned* words;
    volatile unsigned& At(int index) const {
        const unsigned address = reinterpret_cast<unsigned>(words) +
                                 static_cast<unsigned>(index) * 4u;
        return Cell<unsigned>(reinterpret_cast<void*>(address), 0);
    }
};

struct BoundedResourceWords {
    const void* arguments;
    unsigned outputOffset;
    unsigned capacityOffset;
    int produced;

    void Append(unsigned word) {
        if (produced < Cell<int>(arguments, capacityOffset)) {
            ResourceWordArray output{Cell<unsigned*>(arguments, outputOffset)};
            output.At(produced) = word;
        }
        // Capacity limits stores, not the number of words enumerated.
        produced = NextIndex(produced);
    }
};

struct IndexRange {
    int first;
    int last;
};

struct ModelSelectionView {
    void* source;
    int ModelId() const { return Cell<int>(source, 0); }
    int FirstIndex() const { return Cell<int>(source, 8); }
    int LastIndex() const { return Cell<int>(source, 0xc); }
};

void* FindModelForKind(void* source, int kind, void* cursor) {
    const int model = ModelSelectionView{source}.ModelId();
    return frontend::CarPartDatabase_NewGetCarPart(
        Opaque(reinterpret_cast<void*>(NFS_AT(carPartTableCatalog))),
        model, kind, 0u, cursor, -1);
}

void AppendSlotRange(void* slot, const volatile IndexRange& range, BoundedResourceWords& output) {
    int index = range.first;
    if (index > range.last) return;
    do {
        // A null slot still advances through the native inclusive range.
        if (slot != nullptr) {
            const unsigned item = ::nfs::car::CarPartNameResolver::ForPart(
                static_cast<const ::nfs::car::CarPart*>(slot), 0u, static_cast<unsigned>(index));
            if (item != 0u) output.Append(item);
        }
        const int last = range.last;
        index = NextIndex(index);
        if (index > last) break;
    } while (true);
}

void ClearWords(void* destination, unsigned count) {
    asm volatile("rep stosl" : "+D"(destination), "+c"(count)
                 : "a"(0u) : "memory", "cc");
}

struct ModelSlotSelection {
    void* model;
    void* owner;
    int first;
    int last;

    void AppendPrimarySlots(BoundedResourceWords& output) const {
        auto* cursor = static_cast<unsigned char*>(owner) + 0x48;
        for (int kind = 0; kind < 0x4c; ++kind, cursor += 4) {
            IndexRange range;
            volatile IndexRange& stagedRange = range;
            stagedRange.first = first;
            void* const slot = Cell<void*>(cursor, 0);
            const unsigned char specialRange = Cell<unsigned>(model, 0x10) != 0;
            stagedRange.last = last;
            sweep03::RideInfo_GetSpecialLODRangeForCarSlot(
                owner, static_cast<unsigned>(kind), &range.first, &range.last, specialRange);
            AppendSlotRange(slot, range, output);
        }
    }
};

int FilterStableDuplicates(const ModelSlotCollectArguments* arguments, int produced) {
    alignas(4) unsigned char seen[512];
    ClearWords(seen, 0x80);
    int kept = 0;
    for (int index = 0; index < produced; index = NextIndex(index)) {
        const ResourceWordArray output{Cell<unsigned*>(arguments, 0)};
        const unsigned word = output.At(index);
        const unsigned bit = word & 0xfffu;
        unsigned char& cell = seen[bit >> 3];
        const unsigned char mask = static_cast<unsigned char>(1u << (bit & 7u));
        if ((cell & mask) == 0) {
            cell |= mask;
        } else {
            int scan = 0;
            while (scan < kept && output.At(scan) != word) scan = NextIndex(scan);
            if (scan != kept) continue;
        }
        output.At(kept) = word;
        kept = NextIndex(kept);
    }
    return kept;
}
}  // namespace

int ModelResourceCollection::AppendKinds(void*, unsigned*, int, int, int, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&ModelResourceCollection::AppendKindsBorrowed) : "memory");
}

int ModelResourceCollection::AppendKindsBorrowed(const ModelKindAppendArguments* arguments) {
    void* source = Opaque(Cell<void*>(arguments, 0));
    const int firstIndex = ModelSelectionView{source}.FirstIndex();
    const int lastIndex = ModelSelectionView{source}.LastIndex();
    int kind = Cell<int>(arguments, 16);
    if (kind >= Cell<int>(arguments, 20)) return Cell<int>(arguments, 8);
    BoundedResourceWords output{arguments, 4, 12, Cell<int>(arguments, 8)};
    do {
        void* cursor = FindModelForKind(source, kind, nullptr);
        if (cursor != nullptr) {
            do {
                IndexRange range{firstIndex, lastIndex};
                AppendSlotRange(cursor, range, output);
                // The physical source cell is live for continuation queries.
                cursor = FindModelForKind(Cell<void*>(arguments, 0), kind, cursor);
            } while (cursor != nullptr);
            source = Cell<void*>(arguments, 0);
        }
        const int lastKind = Cell<int>(arguments, 20);
        kind = NextIndex(kind);
        if (kind >= lastKind) break;
    } while (true);
    return output.produced;
}

int NFS_THISCALL ModelResourceCollection::CollectUnique(void*, unsigned*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $8"
                 :: "i"(&ModelResourceCollection::CollectUniqueBorrowed) : "memory");
}

int ModelResourceCollection::CollectUniqueBorrowed(
        void* model, const ModelSlotCollectArguments* arguments) {
    void* const heldModel = Opaque(model);
    const unsigned clearCount = Cell<unsigned>(arguments, 4);
    unsigned* const clearOutput = Cell<unsigned*>(arguments, 0);
    ClearWords(clearOutput, clearCount);
    void* const owner = Opaque(Cell<void*>(heldModel, 0xc));
    int first = Cell<int>(owner, 8);
    int last = Cell<int>(owner, 0xc);
    if (Cell<unsigned>(heldModel, 0x10) != 0) {
        first = Cell<int>(owner, 0x10);
        last = Cell<int>(owner, 0x14);
    }
    BoundedResourceWords output{arguments, 0, 4, 0};
    ModelSlotSelection{heldModel, owner, first, last}.AppendPrimarySlots(output);

    // These two calls share a held output/capacity snapshot. The final filter
    // resumes reading the original output cell after their callbacks.
    const int capacity = Opaque(Cell<int>(arguments, 4));
    unsigned* const supplementalOutput = Opaque(Cell<unsigned*>(arguments, 0));
    int produced = AppendKinds(owner, supplementalOutput, output.produced, capacity, 0x2e, 0x33);
    produced = AppendKinds(owner, supplementalOutput, produced, capacity, 1, 0x17);
    if (produced > capacity) produced = capacity;
    return FilterStableDuplicates(arguments, produced);
}

int NFS_STDCALL ModelResourceCollection::AppendLoadedAddresses(void*, unsigned*, int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $12"
                 :: "i"(&ModelResourceCollection::AppendLoadedBorrowed) : "memory");
}

int ModelResourceCollection::AppendLoadedBorrowed(const ModelAddressAppendArguments* arguments) {
    unsigned* const output = Opaque(Cell<unsigned*>(arguments, 4));
    void* const record = Opaque(Cell<void*>(arguments, 0));
    int written = Cell<int>(arguments, 8);
    void* const carrier = Opaque(Cell<void*>(record, 0x1c));
    auto* const child = Cell<render::BufferAllocation*>(carrier, 0xc);
    if (child != nullptr) written = child->AppendAddresses(output, written);
    void* const second = Cell<void*>(carrier, 0x10);
    if (second != nullptr) {
        ResourceWordArray{output}.At(written) = Cell<unsigned>(second, 0x3c);
        written = NextIndex(written);
    }
    unsigned resources[0x320];
    const int count = CollectUnique(record, resources, 0x320);
    return StreamPackRegistry::AppendLoadedDataByKeys(
        Opaque(StreamPackLoaderState::Solid()), resources, count,
        output, written);
}

}  // namespace nfs::file
