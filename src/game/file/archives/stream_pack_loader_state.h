#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::file {

struct StreamPackPrefix;
struct StreamPackHeaderRangeQuery;
struct StreamPackHeaderTables;

using StreamPackHeaderRangeFn = unsigned(StreamPackHeaderRangeQuery*);
using StreamPackHeaderTablesFn = void*(StreamPackHeaderTables*);
// Retirement calls slot +0x14 with one cdecl stack word and ignores EAX.
using StreamPackUnloadHeaderFn = void(StreamPackPrefix*);

// The two per-entry slots have different solid and texture signatures.
// The three pack-header slots share the same contracts across loaders.
struct __attribute__((may_alias)) StreamPackLoaderConfiguration {
    unsigned alignment;
    unsigned loadEntry;
    unsigned unloadEntry;
    StreamPackHeaderRangeFn* queryHeaderRange;
    StreamPackHeaderTablesFn* queryHeaderTables;
    StreamPackUnloadHeaderFn* unloadPack;
};
static_assert(sizeof(StreamPackLoaderConfiguration) == 0x18);
static_assert(offsetof(StreamPackLoaderConfiguration, loadEntry) == 4);
static_assert(offsetof(StreamPackLoaderConfiguration, queryHeaderRange) == 0xc);
static_assert(offsetof(StreamPackLoaderConfiguration, queryHeaderTables) == 0x10);
static_assert(offsetof(StreamPackLoaderConfiguration, unloadPack) == 0x14);

// 5068D0 initializes both static loaders with this layout. The embedded pack
// ring is also addressed independently by the car-memory scan.
struct __attribute__((packed, may_alias)) StreamPackLoader {
    struct __attribute__((packed)) PackRing {
        void* next;
        void* previous;
    };

    StreamPackLoaderConfiguration configuration;
    PackRing packs;
    unsigned unk_20;
    unsigned char unk_24[8];
    int packCount;
    int unk_30;
    int unk_34;
};
static_assert(sizeof(StreamPackLoader) == 0x38);
static_assert(offsetof(StreamPackLoader, configuration) == 0);
static_assert(offsetof(StreamPackLoader, packs) == 0x18);
static_assert(offsetof(StreamPackLoader, packs) +
              offsetof(StreamPackLoader::PackRing, previous) == 0x1c);
static_assert(offsetof(StreamPackLoader, unk_20) == 0x20);
static_assert(offsetof(StreamPackLoader, unk_24) == 0x24);
static_assert(offsetof(StreamPackLoader, packCount) == 0x2c);
static_assert(offsetof(StreamPackLoader, unk_30) == 0x30);
static_assert(offsetof(StreamPackLoader, unk_34) == 0x34);

class StreamPackLoaderState final {
public:
    static __attribute__((always_inline)) inline StreamPackLoader* Solid() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &solid_;
#else
        return reinterpret_cast<StreamPackLoader*>(0x0091a060u);
#endif
    }

    // The native texture release thunk needs an immediate, not a getter call.
    static constexpr auto TextureAddressOperand() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return &texture_;
#else
        return 0x0091a098u;
#endif
    }
    static __attribute__((always_inline)) inline StreamPackLoader* Texture() {
        return reinterpret_cast<StreamPackLoader*>(TextureAddressOperand());
    }

    static int InitializeSolid();
    static int InitializeTexture();

    static int NFS_THISCALL IsLoading(void* loader, const char* name);
    static int IsSolidLoading(const char* name);
    static int IsTextureLoading(const char* name);

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    alignas(4) static StreamPackLoader solid_;
    alignas(4) static StreamPackLoader texture_;
#endif
};

}  // namespace nfs::file
