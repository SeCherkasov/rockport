#pragma once

#include <cstddef>

namespace nfs::sim {

// Only the four words written by the paired lifetime are identified here.
struct __attribute__((may_alias)) ContainerStoragePrefix {
    unsigned volatile table;
    unsigned volatile unk_04;
    unsigned volatile unk_08;
    unsigned volatile unk_0c;

    void Initialize();
    void ReserveOpeningCapacity();
    void DestroyNormally();
    void Unwind();
};

// An observed window, not the complete native object or an element stride.
// The gap and any bytes beyond this window do not belong to these operations.
struct __attribute__((may_alias)) PairedContainerStorageView {
    ContainerStoragePrefix first;
    unsigned char unk_10[0x140];
    ContainerStoragePrefix second;
};

static_assert(sizeof(ContainerStoragePrefix) == 0x10);
static_assert(offsetof(ContainerStoragePrefix, unk_04) == 4);
static_assert(offsetof(ContainerStoragePrefix, unk_08) == 8);
static_assert(offsetof(ContainerStoragePrefix, unk_0c) == 0xc);
static_assert(offsetof(PairedContainerStorageView, first) == 0);
static_assert(offsetof(PairedContainerStorageView, second) == 0x150);

// Manages an externally supplied storage window; it does not allocate, copy
// or free an object using the size of PairedContainerStorageView.
class PairedContainerStorage {
public:
    static PairedContainerStorageView* Initialize(PairedContainerStorageView* storage);
    static void Destroy(PairedContainerStorageView* storage);

private:
    struct Lifetime;
    static void InitializeContainers(void* payload);
    static void DestroyContainers(void* payload);
    static void ReleaseCredit(void* payload);
    static void ReleaseRemaining(void* payload);
};

} // namespace nfs::sim
