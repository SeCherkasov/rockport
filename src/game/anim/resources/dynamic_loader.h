#pragma once
#include <cstddef>

namespace nfs::anim {
struct DynamicLoaderEntries;
struct DynamicLoaderSymbolEntries;
struct DynamicLoaderImageEntries;
using DestroySymbol = void(unsigned);
using DestroyRuntimeObject = void(unsigned, unsigned);
struct __attribute__((may_alias)) DynamicDestructor {
    DestroySymbol* volatile destroy;
    unsigned volatile argument;
};
struct __attribute__((may_alias)) DynamicRuntimeObject {
    DestroyRuntimeObject* volatile destroy;
    unsigned volatile first;
    unsigned volatile second;
    DynamicRuntimeObject* volatile next;
};
static_assert(sizeof(DynamicDestructor) == 8);
static_assert(sizeof(DynamicRuntimeObject) == 0x10);

struct __attribute__((may_alias)) DynamicAnimationLoader {
    void* volatile image;
    union { volatile unsigned unknown04; volatile unsigned destructorCount; };
    union { volatile unsigned unknown08; DynamicDestructor* volatile destructors; };
    union { volatile unsigned unknown0c; DynamicRuntimeObject* volatile runtimeObjects; };
    volatile unsigned source;
    volatile unsigned sourceSize;
    volatile unsigned options;
    volatile unsigned loadContext;
    volatile unsigned unknown20;
    volatile unsigned storageSize;
    void* volatile storage;
    volatile unsigned char unknown2c;
    unsigned char unknown2d[3];

    DynamicAnimationLoader* Initialize(unsigned source, unsigned size, unsigned context);
    DynamicAnimationLoader* InitializeDeferred(unsigned source, unsigned size, unsigned options,
                                                unsigned char deferred, unsigned context);
    void Cleanup();
    void ReleaseImage();
    void RunDestructors();
    void RunConstructors();
    void ResolveImports();
    void Load(unsigned tag);
    void* ReadSymbol(void* output, int index);
    bool FindNextSymbol(const char* name, int* cursor, void* result);
    bool FindNextAddress(const char* name, int* cursor, unsigned* result);

private:
    friend struct DynamicLoaderEntries;
    friend struct DynamicLoaderSymbolEntries;
    friend struct DynamicLoaderImageEntries;
    void LoadArgument(const volatile unsigned& tag);
    void* ReadSymbolArguments(const volatile unsigned* words);
    DynamicAnimationLoader* InitializeArguments(const volatile unsigned* words);
    DynamicAnimationLoader* InitializeDeferredArguments(const volatile unsigned* words);
    bool FindNextSymbolArguments(const volatile unsigned* words);
    bool FindNextAddressArguments(const volatile unsigned* words);
};
static_assert(sizeof(DynamicAnimationLoader) == 0x30);
static_assert(offsetof(DynamicAnimationLoader, source) == 0x10);
static_assert(offsetof(DynamicAnimationLoader, storageSize) == 0x24);
static_assert(offsetof(DynamicAnimationLoader, storage) == 0x28);
}  // namespace nfs::anim
