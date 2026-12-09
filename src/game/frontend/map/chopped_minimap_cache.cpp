#include "game/frontend/map/chopped_minimap_cache.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "core/opaque.h"
#include "game/frontend/original_data/objects.h"
#include "game/file/archives/block_decompression.h"
#include "game/file/archives/chunk_loader.h"

namespace nfs::memory { void HeapFree(void*); void* HeapAlloc(unsigned, unsigned); }
namespace nfs::frontend {
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef int Integer __attribute__((may_alias));
typedef short Piece __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
int Signed(unsigned value) { return static_cast<int>(value); }
const short* Wanted(volatile unsigned* incoming) {
    return reinterpret_cast<const short*>(incoming[0]);
}
}
constinit ChoppedMinimapCache* ChoppedMinimapCache::sharedCache = nullptr;

ChoppedMinimapCache* ChoppedMinimapCache::Shared() {
    ChoppedMinimapCache* volatile& slot = SharedSlot();
    return slot;
}
// Native 58BC90 releases the storage and leaves the published pointer untouched.
void ChoppedMinimapCache::ReleaseSharedStorage() {
    void* const block = SharedSlot();
    if (block == nullptr) {
        return;
    }
    auto* const bytes = static_cast<unsigned char*>(block);
    *reinterpret_cast<unsigned*>(bytes + 4u) = 0;
    // Keep the ordinary DWORD stores distinct and in native order.
    asm volatile("" ::: "memory");
    *reinterpret_cast<unsigned*>(bytes) = 0;
    memory::runtime::Release(block);
}
ChoppedMinimapCache::Resident* ChoppedMinimapCache::ResidentAt(unsigned index) {
    return reinterpret_cast<Resident*>(reinterpret_cast<unsigned>(this) + 0x148u + index * 12u);
}
void ChoppedMinimapCache::ReleaseResident(Resident* slot, void* heldData, unsigned heldSize) {
    file::ChunkRun::Unload(heldData, heldSize);
    // The unload callback may replace this slot's allocation.
    memory::HeapFree(At<Pointer>(slot, 4));
    At<Pointer>(slot, 4) = nullptr;
    At<Word>(slot, 8) = 0;
}
void ChoppedMinimapCache::DropUnwanted(volatile unsigned* incoming) {
    if (At<Integer>(this, 4) <= 0) return;
    unsigned index = 0;
    do {
        Resident* const slot = ResidentAt(index);
        if (At<Pointer>(slot, 4) != nullptr) {
            // Each resident captures this turn's count, but the pointer is late.
            const int count = Signed(incoming[1]);
            bool kept = false;
            if (count > 0) {
                const short piece = At<Piece>(slot, 0);
                for (unsigned at = 0; Signed(at) < count; ++at) {
                    if (At<Piece>(Wanted(incoming), at * 2u) == piece) {
                        kept = true;
                        break;
                    }
                }
            }
            if (!kept) {
                const unsigned size = At<Word>(slot, 8);
                void* const data = At<Pointer>(slot, 4);
                ReleaseResident(slot, data, size);
            }
        }
        ++index;
    } while (Signed(index) < At<Integer>(this, 4));
}
void ChoppedMinimapCache::LoadWantedPiece(int piece) {
    const int capacity = At<Integer>(this, 4);
    Resident* empty = nullptr;
    unsigned index = 0;
    if (capacity > 0) {
        do {
            Resident* const slot = ResidentAt(index);
            if (At<Pointer>(slot, 4) == nullptr) empty = slot;
            else if (At<Integer>(slot, 0) == piece) break;
            ++index;
        } while (Signed(index) < capacity);
    }
    if (Signed(index) != capacity || piece < 0) return;
    void* const packed = At<Pointer>(this, 0x48u + static_cast<unsigned>(piece) * 4u);
    if (packed == nullptr) return;
    // Exhaustion has the native null-slot fault; no new recovery policy.
    empty = reinterpret_cast<Resident*>(Opaque(reinterpret_cast<unsigned>(empty)));
    At<Integer>(empty, 0) = piece;
    const unsigned size = At<Word>(packed, 8);
    At<Word>(empty, 8) = size;
    void* const data = memory::HeapAlloc(size, 0x2000u);
    At<Pointer>(empty, 4) = data;
    file::BlockDecompressor::Decode(packed, data);
    const unsigned loadedSize = At<Word>(empty, 8);
    void* const loadedData = At<Pointer>(empty, 4);
    file::ChunkRun::LoadFromNativeRequest(loadedData, loadedSize,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A04C4)));
}
unsigned ChoppedMinimapCache::LoadWanted(volatile unsigned* incoming) {
    unsigned index = 0;
    const int initialCount = Signed(incoming[1]);
    if (initialCount <= 0) return index;
    do {
        const int piece = At<Piece>(Wanted(incoming), index * 2u);
        LoadWantedPiece(piece);
        const int count = Signed(incoming[1]);
        ++index;
        if (Signed(index) >= count) return index;
    } while (true);
}
unsigned ChoppedMinimapCache::ReconcileArguments(volatile unsigned* incoming) {
    DropUnwanted(incoming);
    return LoadWanted(incoming);
}
unsigned ChoppedMinimapCache::Reconcile(const short* wanted, int count) {
    volatile unsigned incoming[]{reinterpret_cast<unsigned>(wanted), static_cast<unsigned>(count)};
    return ReconcileArguments(incoming);
}
}

NFS_BIND_CODE(0x0058BC90, nfs::frontend::ChoppedMinimapCache::ReleaseSharedStorage);
NFS_DIAGNOSTIC_CODE(0x0058BC90, nfs::frontend::ChoppedMinimapCache::ReleaseSharedStorage);
