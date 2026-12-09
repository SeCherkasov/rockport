#include "game/memory/allocation/car_allocation_relocation.h"
#include "game/world/streaming/car_streaming_heap_word.h"
#include "game/memory/allocation/car_evacuation_storage.h"
#include "platform/debug_break.h"

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/byte_memory.h"
#include "game/memory/heap/general_heap.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
unsigned bGetMallocSize(const void* block);
}
namespace nfs::memory {

CarEvacuationStorage& CarEvacuationStorage::Shared() {
    static constinit CarEvacuationStorage storage{};
    return storage;
}

namespace {

struct __attribute__((may_alias)) RelocationArguments {
    void* volatile block;
};
static_assert(sizeof(RelocationArguments) == 4);

unsigned PoolSelection() {
    return *reinterpret_cast<const volatile unsigned*>(NFS_AT(carStreamingHeapWord));
}
int AddBytes(int left, unsigned right) {
    return static_cast<int>(static_cast<unsigned>(left) + right);
}
unsigned char* ByteAt(void* block, int offset) {
    return reinterpret_cast<unsigned char*>(reinterpret_cast<unsigned>(block) +
                                            static_cast<unsigned>(offset));
}

class RelocationPass {
public:
    RelocationPass(CarEvacuationStorage& storage, RelocationArguments& incoming,
                   void* heldBlock, int bytes)
        : storage_(storage), incoming_(incoming), current_(heldBlock), bytes_(bytes) {}

    void StageAndRelease() {
        if (bytes_ > 0) {
            int done = 0;
            unsigned index = 0;
            do {
                const int take = ChunkBytes(index, done);
                // Native reloads the actual incoming block before each copy.
                void* const block = incoming_.block;
                void* const staged = storage_.ReadBuffer(index);
                MoveBytes(staged, ByteAt(block, done), static_cast<unsigned>(take));
                done = AddBytes(done, static_cast<unsigned>(take));
                ++index;
            } while (done < bytes_);
            current_ = incoming_.block;
        }
        GeneralHeap::Free(current_);
        incoming_.block = nullptr;
        storage_.relocationMarker = 0;
        current_ = nullptr;
    }

    void* AllocateAndRestore(bool staged) {
        // The fresh pointer has its own native stack home. Keep it distinct
        // from the incoming word, including across copy/debug callbacks.
        void* volatile fresh = GeneralHeap::Allocate(
            static_cast<unsigned>(bytes_), (PoolSelection() & 0xfu) | 0x2000u);
        if (fresh != storage_.ArenaBase()) {
            GeneralHeap::DumpPool(static_cast<int>(PoolSelection()), 0, 0x7fffffff);
            ::nfs::platform::BreakIntoDebugger();
        }
        if (staged) {
            Restore(fresh);
        } else {
            MoveBytes(fresh, current_, static_cast<unsigned>(bytes_));
            GeneralHeap::Free(current_);
            storage_.relocationMarker = 0;
        }
        return fresh;
    }

private:
    int ChunkBytes(unsigned index, int done) {
        const int room = storage_.ReadCapacity(index);
        const int left = AddBytes(bytes_, 0u - static_cast<unsigned>(done));
        return left > room ? room : left;
    }

    void Restore(void* const volatile& fresh) {
        if (bytes_ <= 0) return;
        int done = 0;
        unsigned index = 0;
        do {
            const int take = ChunkBytes(index, done);
            void* const staged = storage_.ReadBuffer(index);
            void* const block = fresh;
            MoveBytes(ByteAt(block, done), staged, static_cast<unsigned>(take));
            done = AddBytes(done, static_cast<unsigned>(take));
            ++index;
        } while (done < bytes_);
    }

    CarEvacuationStorage& storage_;
    RelocationArguments& incoming_;
    void* current_;
    int bytes_;
};

__attribute__((noinline, used)) void* RelocateIncoming(RelocationArguments& incoming) {
    void* const heldBlock = incoming.block;
    const int bytes = static_cast<int>(bGetMallocSize(heldBlock));
    auto& storage = CarEvacuationStorage::Shared();
    if (bytes > storage.sizeCeiling) return heldBlock;

    const int distance = static_cast<int>(reinterpret_cast<unsigned>(heldBlock) -
                                         reinterpret_cast<unsigned>(storage.ArenaBase()));
    const bool close = distance < AddBytes(bytes, 0x480u);
    RelocationPass pass(storage, incoming, heldBlock, bytes);
    if (close) pass.StageAndRelease();
    return pass.AllocateAndRestore(close);
}

}  // namespace

// Native 73A7D0 borrows and clears S+4; a reference must reach that actual
// word rather than a copied formal. The body and stages remain ordinary C++.
__attribute__((naked, noipa)) void* CarAllocationRelocation::Relocate(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 :: "i"(&RelocateIncoming) : "memory");
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x0073a7d0, nfs::memory::CarAllocationRelocation::Relocate);
NFS_DIAGNOSTIC_CODE(0x0073a7d0, nfs::memory::CarAllocationRelocation::Relocate);
