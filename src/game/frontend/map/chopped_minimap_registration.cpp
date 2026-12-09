#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/memory/runtime_memory.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::memory { int Format_4647e0(char*, int, const char*, ...); }
namespace nfs::frontend {
namespace {
constexpr unsigned PackedPieceTag = 0x0003a100u;
typedef unsigned Word __attribute__((may_alias));
typedef int Integer __attribute__((may_alias));
typedef unsigned char Byte __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
}
void ChoppedMinimapCache::ClearResidentDescriptors() {
    for (unsigned index = 0; index != 9; ++index) {
        const unsigned offset = 0x148u + index * 12u;
        At<Word>(this, offset) = 0;
        At<Pointer>(this, offset + 4) = nullptr;
        At<Word>(this, offset + 8) = 0;
    }
}
void ChoppedMinimapCache::PublishRegistrationCapacity(int capacity) {
    At<Integer>(this, 4) = capacity;
    At<Word>(this, 0) = 0;
    for (unsigned index = 0; index != 0x40; ++index) {
        At<Pointer>(this, 0x48u + index * 4u) = nullptr;
    }
}
ChoppedMinimapCache* ChoppedMinimapCache::InitializeArguments(volatile unsigned* incoming) {
    ClearResidentDescriptors();
    // The constructor reads original S4 only after all 27 descriptor stores.
    const int capacity = static_cast<int>(incoming[0]);
    PublishRegistrationCapacity(capacity);
    return this;
}
ChoppedMinimapCache* ChoppedMinimapCache::InitializeAt(void* storage, int capacity) {
    volatile unsigned incoming[]{static_cast<unsigned>(capacity)};
    return static_cast<ChoppedMinimapCache*>(storage)->InitializeArguments(incoming);
}
void ChoppedMinimapCache::ClearMetadata() {
    At<Word>(this, 4) = 0;
    At<Word>(this, 0) = 0;
}
ChoppedMinimapCache* ChoppedMinimapCache::DeleteArguments(volatile unsigned* incoming) {
    // Flags are sampled before stores which may alias the argument cell.
    const bool freeStorage = (At<Byte>(incoming, 0) & 1u) != 0;
    ClearMetadata();
    if (freeStorage) memory::runtime::Release(this);
    return this;
}
ChoppedMinimapCache* ChoppedMinimapCache::EnsureShared() {
    ChoppedMinimapCache* const current = Shared();
    if (current != nullptr) return current;
    void* const storage = ::nfs::memory::runtime::Allocate(0x1b4u);
    ChoppedMinimapCache* const made = storage != nullptr ? InitializeAt(storage, 9) : nullptr;
    ChoppedMinimapCache* volatile& slot = SharedSlot();
    slot = made;
    return made;
}
int ChoppedMinimapCache::AppendPackedPayload(void* chunk) {
    const unsigned index = At<Word>(this, 0);
    At<Pointer>(this, 0x48u + index * 4u) = static_cast<unsigned char*>(chunk) + 8;
    // Native INC rereads count after the slot publication, including aliasing.
    At<Word>(this, 0) = At<Word>(this, 0) + 1u;
    return 1;
}
int ChoppedMinimapCache::RegisterPacked(void* chunk) {
    if (At<Word>(chunk, 0) != PackedPieceTag) return 0;
    return AppendPackedPayload(chunk);
}
int ChoppedMinimapCache::LoadPacked(void* chunk) {
    const unsigned tag = At<Word>(chunk, 0);
    ChoppedMinimapCache* const owner = Shared();
    if (tag != PackedPieceTag) return 0;
    return owner->AppendPackedPayload(chunk);
}
void ChoppedMinimapCache::ClearPackedAndRelease(unsigned index) {
    At<Pointer>(this, 0x48u + index * 4u) = nullptr;
    if (At<Word>(this, 0) == 0) Reconcile(nullptr, 0);
}
int ChoppedMinimapCache::UnregisterPacked(void* chunk) {
    if (At<Word>(chunk, 0) != PackedPieceTag) return 0;
    const unsigned top = At<Word>(this, 0) - 1u;
    At<Word>(this, 0) = top;
    ClearPackedAndRelease(top);
    return 1;
}
int ChoppedMinimapCache::UnloadPacked(void* chunk) {
    const unsigned tag = At<Word>(chunk, 0);
    ChoppedMinimapCache* const owner = Shared();
    if (tag != PackedPieceTag) return 0;
    At<Word>(owner, 0) = At<Word>(owner, 0) - 1u;
    const unsigned top = At<Word>(owner, 0);
    owner->ClearPackedAndRelease(top);
    return 1;
}
int ChoppedMinimapCache::SetTextureStem(const char* format) {
    return memory::Format_4647e0(reinterpret_cast<char*>(this) + 8, 0x40, format);
}
int ChoppedMinimapCache::FormatTextureName(char* buffer, int size, int piece) {
    return memory::Format_4647e0(buffer, size,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A04B8)),
        reinterpret_cast<const char*>(this) + 8, piece);
}
}
