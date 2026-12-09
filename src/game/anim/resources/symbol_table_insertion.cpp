#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/symbol_table.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/dead/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Allocate = void*(unsigned, const char*);
void* AllocateSymbols(unsigned bytes, const char* label) {
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<Allocate, true>();
    return allocate(bytes, label);
}
void ClearBuckets(AnimationSymbolTable* table, unsigned size) {
    unsigned index = 0;
    while (index < size) {
        auto* const buckets = table->buckets;
        buckets[index] = nullptr;
        size = table->capacity;
        ++index;
    }
}
}  // namespace

void AnimationSymbolTable::Insert(const char* name, AnimationSymbol* entry) {
    const volatile unsigned words[2] = {reinterpret_cast<unsigned>(name), reinterpret_cast<unsigned>(entry)};
    InsertArguments(words);
}
void AnimationSymbolTable::InsertArguments(const volatile unsigned* words) {
    const char* const label = reinterpret_cast<const char*>(NFS_AT(rdata_008956E4));
    if (buckets == nullptr) {
        const unsigned size = *reinterpret_cast<const volatile unsigned*>(NFS_AT(data_008EE4E0));
        capacity = size;
        auto* const allocated = static_cast<AnimationSymbol* volatile*>(AllocateSymbols(size << 2, label));
        const unsigned currentSize = capacity;
        buckets = allocated;
        ClearBuckets(this, currentSize);
    }
    const char* const name = reinterpret_cast<const char*>(words[0]);
    auto* cursor = reinterpret_cast<const volatile unsigned char*>(name);
    unsigned hash = 0;
    unsigned char letter = *cursor;
    while (letter != 0) {
        const unsigned mixed = (hash << 5) ^ static_cast<unsigned>(static_cast<signed char>(letter));
        letter = *++cursor;
        hash ^= mixed;
    }
    const unsigned room = capacity;
    unsigned index = hash % room;
    auto* const heldBuckets = buckets;
    while (heldBuckets[index] != nullptr) {
        ++index;
        if (index >= room) index = 0;
    }
    heldBuckets[index] = reinterpret_cast<AnimationSymbol*>(words[1]);
    const unsigned total = count + 1u;
    const unsigned oldSize = capacity;
    count = total;
    if (total < oldSize) return;
    auto* const old = buckets;
    capacity = oldSize * 2u;
    auto* const allocated = static_cast<AnimationSymbol* volatile*>(AllocateSymbols(oldSize << 3, label));
    const unsigned currentSize = capacity;
    buckets = allocated;
    ClearBuckets(this, currentSize);
    count = 0;
    for (int slot = 0; slot < static_cast<int>(oldSize); ++slot) {
        AnimationSymbol* const entry = old[slot];
        // The original rehash visits empty slots too, using address 4 as the name.
        const char* const key = reinterpret_cast<const char*>(reinterpret_cast<unsigned>(entry) + 4u);
        Insert(key, entry);
    }
    if (old != nullptr) {
        using Release = void(void*, unsigned);
        auto* const release = ::nfs::anim::ReadAnimationReleaser<Release, true>();
        release(const_cast<AnimationSymbol**>(old), oldSize);
    }
}

char* AnimationSymbolTable::Add(const char* name, unsigned value) {
    const volatile unsigned words[2] = {reinterpret_cast<unsigned>(name), value};
    return AddArguments(words);
}
char* AnimationSymbolTable::AddArguments(const volatile unsigned* words) {
    const unsigned name = words[0];
    unsigned cursor = name;
    while (*reinterpret_cast<const volatile unsigned char*>(cursor) != 0) ++cursor;
    const unsigned bytes = cursor - name + 5u;
    auto* const entry = Opaque(static_cast<AnimationSymbol*>(AllocateSymbols(
        bytes, reinterpret_cast<const char*>(NFS_AT(rdata_00895708)))));
    const unsigned value = words[1];
    char* const text = reinterpret_cast<char*>(reinterpret_cast<unsigned>(entry) + 4u);
    entry->value = value;
    auto* source = reinterpret_cast<const volatile unsigned char*>(name);
    auto* destination = reinterpret_cast<volatile unsigned char*>(text);
    unsigned char letter;
    do {
        letter = *source;
        *destination = letter;
        ++source;
        ++destination;
    } while (letter != 0);
    Insert(reinterpret_cast<const char*>(name), entry);
    return text;
}
}  // namespace nfs::anim
