#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::car {
using CarCatalogWord = unsigned __attribute__((may_alias));
// Borrowed source words; the slot is read only after the name-hash callback.
struct __attribute__((may_alias)) CarSlotTypeArguments {
    volatile CarCatalogWord slot;
    volatile CarCatalogWord record;
};
struct __attribute__((may_alias)) CarResourceCostArguments {
    volatile CarCatalogWord record;
    volatile CarCatalogWord usePlayerClass;
};
static_assert(sizeof(CarSlotTypeArguments) == 8);
static_assert(sizeof(CarResourceCostArguments) == 8);
struct __attribute__((may_alias)) CarRecordReference {
    volatile CarCatalogWord recordIndex;
    static unsigned NFS_THISCALL VariantNameHash(CarRecordReference* source);
};
// Car render metadata: fixed record catalogue, slot overrides and shared fallback pair.
class CarRenderRecordCatalog {
public:
    static unsigned NFS_STDCALL NameHash(int record);
    static unsigned NFS_THISCALL FindIndex(void* unusedTable, unsigned hash);
    static unsigned* ResolveSlotTypes(int slot, int record);
    static unsigned ResourceCost(int record, unsigned char usePlayerClass);
    // Native 748230 returns the attribute byte in AL, without normalization.
    static unsigned char __attribute__((force_align_arg_pointer)) IsSkinned(int record);
    static unsigned* ResolveSlotTypesIncoming(const volatile CarSlotTypeArguments& incoming);
    static unsigned ResourceCostIncoming(const volatile CarResourceCostArguments& incoming);
private:
    static unsigned RecordAddress(unsigned index);
    static unsigned* PublishDefaultTypes(unsigned slot, unsigned recordHash);
    static unsigned FindResourceCost(unsigned classHash);
};
}  // namespace nfs::car
