#pragma once
#include "game/anim/resources/symbol_table.h"

namespace nfs::anim {
struct SymbolRegistryEntries;
struct __attribute__((may_alias)) AnimationSymbolTables {
    AnimationSymbolTable first;
    AnimationSymbolTable second;

    static AnimationSymbolTables& ObjectRegistry();
    static AnimationSymbolTables& LoaderRegistry();

    void Initialize();
    void Remove(const char* name);
    char* Add(const char* name, unsigned firstValue, unsigned secondValue);
    unsigned Find(const char* name);
    unsigned FindSecond(const char* name);
    void Clear();
    void Destroy();

private:
    friend struct SymbolRegistryEntries;
    unsigned FindArgument(volatile unsigned& name);
    unsigned FindSecondArgument(volatile unsigned& name);
    char* AddArguments(const volatile unsigned* words);
};
struct AnimationSymbols {
    static AnimationSymbolTable& GlobalRegistry();
    static void Destroy();
    static char* Add(const char* name, unsigned value);
    static unsigned Find(const char* name, unsigned char* found);
};
static_assert(sizeof(AnimationSymbolTables) == 0x28);
static_assert(offsetof(AnimationSymbolTables, second) == 0x14);
}  // namespace nfs::anim
