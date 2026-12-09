#pragma once
#include <cstddef>

namespace nfs::anim {
struct SymbolInsertionEntries;
struct SymbolTableEntries;
struct SymbolResolverEntries;
struct __attribute__((may_alias)) AnimationSymbol {
    unsigned volatile value;
    char text[];
};
using ResolveAnimationSymbol = unsigned(const char*, unsigned char*);
struct __attribute__((may_alias)) AnimationSymbolResolver {
    ResolveAnimationSymbol* volatile resolve;
    AnimationSymbolResolver* volatile previous;
    AnimationSymbolResolver* volatile next;
};
struct __attribute__((may_alias)) AnimationSymbolTable {
    unsigned volatile count;
    unsigned volatile capacity;
    AnimationSymbol* volatile* volatile buckets;
    unsigned unknown0c;
    AnimationSymbolResolver* volatile resolvers;

    unsigned BucketFor(const char* name) const;
    unsigned Find(const char* name, unsigned char* found);
    void Remove(const char* name);
    void Clear();
    void Destroy();
    void Insert(const char* name, AnimationSymbol* entry);
    char* Add(const char* name, unsigned value);
    AnimationSymbolResolver* RegisterResolver(ResolveAnimationSymbol* resolve);
    void UnregisterResolver(ResolveAnimationSymbol* resolve);

private:
    friend struct SymbolInsertionEntries;
    void InsertArguments(const volatile unsigned* words);
    char* AddArguments(const volatile unsigned* words);
    friend struct SymbolTableEntries;
    friend struct SymbolResolverEntries;
    AnimationSymbolResolver* RegisterResolverArgument(const volatile unsigned* word);
    void UnregisterResolverArgument(const volatile unsigned* word);
    unsigned FindArguments(const volatile unsigned* words);
    void RemoveArguments(const volatile unsigned* words);
};
static_assert(offsetof(AnimationSymbol, text) == 4);
static_assert(sizeof(AnimationSymbolResolver) == 0xc);
static_assert(offsetof(AnimationSymbolResolver, next) == 8);
static_assert(sizeof(AnimationSymbolTable) == 0x14);
static_assert(offsetof(AnimationSymbolTable, capacity) == 4);
static_assert(offsetof(AnimationSymbolTable, buckets) == 8);
static_assert(offsetof(AnimationSymbolTable, resolvers) == 0x10);
}  // namespace nfs::anim
