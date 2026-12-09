#pragma once

namespace nfs::attrib {
struct CollectionHandle;
struct EntryCursor;

// Level reads, eligibility and capped transfer of the seven junkman upgrade slots.
class JunkmanSlotOperations final {
public:
    // The table row names the level attribute; the returned word outlives the cursor.
    static unsigned ReadLevel(void* handle, unsigned slot)
        __attribute__((force_align_arg_pointer));
    // The ceiling is the signed first word of the separate row+0C attribute.
    static int ReadMaxLevel(void* handle, int kind)
        __attribute__((force_align_arg_pointer));
    static bool __attribute__((naked)) HasPart(CollectionHandle* handle, unsigned slot);
    static bool __attribute__((naked)) TransferCapped(CollectionHandle* destination,
                                                    CollectionHandle* source);

private:
    static bool FindCeilingAttribute(int kind, unsigned& attributeKey);
    static int ReadCeilingValue(void* handle, EntryCursor& cursor,
                                unsigned attributeKey);
    static bool FindLevelAttribute(unsigned slot, unsigned& attributeKey);
    static const unsigned* ResolveLevelValue(void* handle, EntryCursor& cursor,
                                             unsigned attributeKey);
    struct PartQuery;
    struct CappedTransfer;
    static bool HasPartArguments(volatile unsigned* arguments);
    static bool TransferArguments(volatile unsigned* arguments);
    static void QueryPart(void* payload);
    static void TransferSlots(void* payload);
    static bool BindJunkmanPart(PartQuery& query);
    static bool CarrySlot(CappedTransfer& transfer, unsigned descriptor,
                          unsigned slot, int cap);
    static void ReleasePartResources(void* payload);
    static void ReleaseTransferResources(void* payload);
};
}  // namespace nfs::attrib
