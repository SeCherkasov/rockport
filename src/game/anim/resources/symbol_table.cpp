#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/symbol_table.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using ReleaseBlock = void(void*, unsigned);

bool SameName(const volatile char* left, const volatile char* right) {
    for (;;) {
        const char letter = *left;
        if (letter != *right) return false;
        if (letter == 0) return true;
        ++left;
        ++right;
    }
}

unsigned EntryBytes(AnimationSymbol* entry) {
    const unsigned first = reinterpret_cast<unsigned>(entry) + 4u;
    unsigned cursor = first;
    while (*reinterpret_cast<const volatile unsigned char*>(cursor) != 0) ++cursor;
    return cursor - first + 5u;
}

void Release(void* block, unsigned bytes) {
    auto* const release = ::nfs::anim::ReadAnimationReleaser<ReleaseBlock, true>();
    release(block, bytes);
}
}  // namespace

unsigned AnimationSymbolTable::BucketFor(const char* name) const {
    auto* cursor = reinterpret_cast<const volatile unsigned char*>(name);
    unsigned hash = 0;
    unsigned char letter = *cursor;
    while (letter != 0) {
        const unsigned signedLetter = static_cast<unsigned>(static_cast<signed char>(letter));
        const unsigned mixed = (hash << 5) ^ signedLetter;
        letter = *++cursor;
        hash ^= mixed;
    }
    const unsigned size = capacity;
    return hash % size;
}

void AnimationSymbolTable::Remove(const char* name) {
    const volatile unsigned words[1] = {reinterpret_cast<unsigned>(name)};
    RemoveArguments(words);
}

void AnimationSymbolTable::RemoveArguments(const volatile unsigned* words) {
    auto* const heldBuckets = buckets;
    if (heldBuckets == nullptr) return;
    unsigned index = BucketFor(reinterpret_cast<const char*>(words[0]));
    unsigned probes = 0;
    for (;;) {
        AnimationSymbol* const entry = heldBuckets[index];
        if (entry != nullptr && SameName(reinterpret_cast<const char*>(words[0]), entry->text)) break;
        const unsigned size = capacity;
        if (probes > size) return;
        ++index;
        if (index >= size) index = 0;
        ++probes;
    }
    AnimationSymbol* const entry = heldBuckets[index];
    if (entry == nullptr) return;
    const unsigned bytes = EntryBytes(entry);
    Release(entry, bytes);
    auto* const currentBuckets = buckets;
    currentBuckets[index] = nullptr;
    const unsigned remaining = count;
    count = remaining - 1u;
}

unsigned AnimationSymbolTable::Find(const char* name, unsigned char* found) {
    const volatile unsigned words[2] = {reinterpret_cast<unsigned>(name), reinterpret_cast<unsigned>(found)};
    return FindArguments(words);
}

unsigned AnimationSymbolTable::FindArguments(const volatile unsigned* words) {
    auto* const heldBuckets = buckets;
    if (heldBuckets == nullptr) {
        *reinterpret_cast<volatile unsigned char*>(words[1]) = 0;
        return 0;
    }
    unsigned index = BucketFor(reinterpret_cast<const char*>(words[0]));
    unsigned probes = 0;
    for (;;) {
        AnimationSymbol* const entry = heldBuckets[index];
        if (entry != nullptr && SameName(reinterpret_cast<const char*>(words[0]), entry->text)) break;
        const unsigned size = capacity;
        if (probes > size) {
            *reinterpret_cast<volatile unsigned char*>(words[1]) = 0;
            return 0;
        }
        ++index;
        if (index >= size) index = 0;
        ++probes;
    }
    AnimationSymbol* const entry = heldBuckets[index];
    if (entry != nullptr) {
        *reinterpret_cast<volatile unsigned char*>(words[1]) = 1;
        return entry->value;
    }
    auto* const found = reinterpret_cast<unsigned char*>(words[1]);
    *reinterpret_cast<volatile unsigned char*>(found) = 0;
    AnimationSymbolResolver* node = resolvers;
    unsigned answer = 0;
    if (node != nullptr) {
        const auto* const name = reinterpret_cast<const char*>(words[0]);
        do {
            if (answer != 0) break;
            auto* const resolve = node->resolve;
            answer = resolve(name, found);
            node = node->next;
        } while (node != nullptr);
    }
    return answer;
}

void AnimationSymbolTable::Clear() {
    auto* const initialBuckets = buckets;
    if (initialBuckets != nullptr) {
        unsigned size = capacity;
        unsigned index = 0;
        while (index < size) {
            auto* const heldBuckets = buckets;
            AnimationSymbol* const entry = heldBuckets[index];
            if (entry != nullptr) {
                const unsigned bytes = EntryBytes(entry);
                Release(entry, bytes);
            }
            auto* const currentBuckets = buckets;
            currentBuckets[index] = nullptr;
            size = capacity;
            ++index;
        }
    }
    AnimationSymbolResolver* const initialResolvers = resolvers;
    count = 0;
    if (initialResolvers != nullptr) {
        do {
            AnimationSymbolResolver* const node = resolvers;
            AnimationSymbolResolver* const next = node->next;
            resolvers = next;
            Release(node, 0xcu);
        } while (resolvers != nullptr);
    }
    resolvers = nullptr;
}
}  // namespace nfs::anim
