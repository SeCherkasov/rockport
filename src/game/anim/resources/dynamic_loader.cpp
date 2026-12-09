#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/dynamic_loader.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using RawWord = unsigned __attribute__((may_alias));
bool SameText(const volatile unsigned char* left, const volatile unsigned char* right) {
    for (;;) {
        const unsigned char letter = *left;
        if (letter != *right) return false;
        if (letter == 0) return true;
        ++left;
        ++right;
    }
}
}
DynamicAnimationLoader* DynamicAnimationLoader::Initialize(unsigned source, unsigned size, unsigned context) {
    volatile unsigned words[3] = {source, size, context};
    return InitializeArguments(words);
}
DynamicAnimationLoader* DynamicAnimationLoader::InitializeArguments(const volatile unsigned* words) {
    const unsigned size = words[1];
    const unsigned payload = words[0];
    source = payload;
    const unsigned context = words[2];
    loadContext = context;
    image = nullptr;
    unknown04 = 0;
    unknown08 = 0;
    unknown0c = 0;
    sourceSize = size;
    options = 0;
    unknown20 = 0;
    storageSize = 0;
    storage = nullptr;
    unknown2c = 0;
    Load(context);
    ResolveImports();
    return this;
}
DynamicAnimationLoader* DynamicAnimationLoader::InitializeDeferred(unsigned source, unsigned size, unsigned options,
                                                                   unsigned char deferred, unsigned context) {
    volatile unsigned words[5] = {source, size, options, deferred, context};
    return InitializeDeferredArguments(words);
}
DynamicAnimationLoader* DynamicAnimationLoader::InitializeDeferredArguments(const volatile unsigned* words) {
    const unsigned payload = words[0];
    const unsigned flags = words[2];
    const unsigned size = words[1];
    source = payload;
    const unsigned context = words[4];
    sourceSize = size;
    image = nullptr;
    unknown04 = 0;
    unknown08 = 0;
    unknown0c = 0;
    options = flags;
    loadContext = context;
    unknown20 = 0;
    storageSize = 0;
    storage = nullptr;
    unknown2c = 0;
    Load(context);
    // This is the original argument byte, observed after the load callback.
    const auto* const deferred = reinterpret_cast<const volatile unsigned char*>(words + 3);
    if (*deferred == 0) ResolveImports();
    return this;
}
void DynamicAnimationLoader::Cleanup() {
    ReleaseImage();
    RunDestructors();
    void* const held = storage;
    if (held != nullptr) {
        const unsigned size = storageSize;
        using Free = void(void*, unsigned);
        (::nfs::anim::ReadAnimationReleaser<Free, true>())(held, size);
    }
    storage = nullptr;
}
bool DynamicAnimationLoader::FindNextSymbol(const char* name, int* cursor, void* result) {
    volatile unsigned words[3] = {reinterpret_cast<unsigned>(name), reinterpret_cast<unsigned>(cursor), reinterpret_cast<unsigned>(result)};
    return FindNextSymbolArguments(words);
}
bool DynamicAnimationLoader::FindNextSymbolArguments(const volatile unsigned* words) {
    for (;;) {
        void* const list = image;
        const int count = list != nullptr
            ? static_cast<int>(*reinterpret_cast<volatile RawWord*>(reinterpret_cast<unsigned>(list) + 0x10u)) : 0;
        auto* const cursor = reinterpret_cast<volatile RawWord*>(words[1]);
        const unsigned taken = *cursor;
        if (static_cast<int>(taken) >= count) return false;
        volatile unsigned record[4];
        ReadSymbol(const_cast<unsigned*>(record), static_cast<int>(taken));
        const unsigned foundName = record[1];
        const auto* const name = reinterpret_cast<const volatile unsigned char*>(words[0]);
        if (!SameText(name, reinterpret_cast<const volatile unsigned char*>(foundName))) {
            auto* const currentCursor = reinterpret_cast<volatile RawWord*>(words[1]);
            *currentCursor = taken + 1u;
            continue;
        }
        const unsigned first = record[0];
        auto* const output = reinterpret_cast<volatile RawWord*>(words[2]);
        const unsigned object = record[2];
        output[0] = first;
        const unsigned fourth = record[3];
        output[1] = foundName;
        output[2] = object;
        auto* const currentCursor = reinterpret_cast<volatile RawWord*>(words[1]);
        output[3] = fourth;
        *currentCursor = *currentCursor + 1u;
        return true;
    }
}
bool DynamicAnimationLoader::FindNextAddress(const char* name, int* cursor, unsigned* result) {
    volatile unsigned words[3] = {reinterpret_cast<unsigned>(name), reinterpret_cast<unsigned>(cursor), reinterpret_cast<unsigned>(result)};
    return FindNextAddressArguments(words);
}
bool DynamicAnimationLoader::FindNextAddressArguments(const volatile unsigned* words) {
    const unsigned cursor = words[1];
    const unsigned name = words[0];
    unsigned record[4];
    record[2] = 0;
    volatile unsigned search[3] = {name, cursor, reinterpret_cast<unsigned>(record)};
    if (!FindNextSymbolArguments(search)) return false;
    auto* const output = reinterpret_cast<volatile RawWord*>(words[2]);
    const unsigned address = record[2];
    *output = address;
    return true;
}
}  // namespace nfs::anim
