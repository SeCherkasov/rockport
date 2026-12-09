#pragma once

#include <cstddef>

namespace nfs::render {

struct ResourceLink {
    ResourceLink* next;
    ResourceLink* previous;
    void Unlink();
};

struct PooledInterfaceNode {
    ResourceLink links;
    void* interface;
};

struct TextureResourceNode {
    ResourceLink links;
    unsigned char unk_08[0x10];
    void* interface;
};

struct GeometryResourceEntry {
    unsigned char unk_00[0x50];
    unsigned retirementEnabled;
    void* interface;
    unsigned char unk_58[0x10];
};

struct GeometryResourceRecord {
    ResourceLink links;
    unsigned char unk_08[8];
    int entryCount;
    GeometryResourceEntry* entries;
    unsigned char unk_18[0x10];
    void* interface;
};

struct GeometryResourceHandle {
    GeometryResourceRecord* record;
};

static_assert(sizeof(ResourceLink) == 8);
static_assert(offsetof(ResourceLink, previous) == 4);
static_assert(sizeof(PooledInterfaceNode) == 12);
static_assert(offsetof(PooledInterfaceNode, interface) == 8);
static_assert(offsetof(TextureResourceNode, interface) == 0x18);
static_assert(sizeof(GeometryResourceEntry) == 0x68);
static_assert(offsetof(GeometryResourceEntry, retirementEnabled) == 0x50);
static_assert(offsetof(GeometryResourceEntry, interface) == 0x54);
static_assert(offsetof(GeometryResourceRecord, entryCount) == 0x10);
static_assert(offsetof(GeometryResourceRecord, entries) == 0x14);
static_assert(offsetof(GeometryResourceRecord, interface) == 0x28);

// The texture loader and deferred release operations share the two texture
// rings. The retirement service also borrows the geometry rings.
class ResourceRetirement {
public:
    static ResourceRetirement Current();

    static __attribute__((always_inline)) inline ResourceLink& TextureRecords() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return textureRecords_;
#else
        return *reinterpret_cast<ResourceLink*>(0x00987EC0u);
#endif
    }
    static __attribute__((always_inline)) inline ResourceLink& HeldTextureInterfaces() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return heldTextureInterfaces_;
#else
        return *reinterpret_cast<ResourceLink*>(0x00987F08u);
#endif
    }
    void RetireTexture(TextureResourceNode& node);
    unsigned UnloadGeometry(GeometryResourceHandle& handle);
    void RetireGlobalNodes();
    void DrainPendingFrame();
    void DrainHeldFrame();
    void DrainRecordsAndPending();
    void DrainOwnedAndHeld();

private:
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    static ResourceLink textureRecords_;
    static ResourceLink heldTextureInterfaces_;
#endif

    ResourceRetirement(ResourceLink& pending, ResourceLink& held,
                       ResourceLink& records, ResourceLink& owned)
        : pending_(pending), held_(held), records_(records), owned_(owned) {}

    ResourceLink& pending_;
    ResourceLink& held_;
    ResourceLink& records_;
    ResourceLink& owned_;
};

}  // namespace nfs::render
