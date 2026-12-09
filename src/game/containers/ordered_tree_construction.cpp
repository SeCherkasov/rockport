#include "game/containers/ordered_tree_construction.h"

#include "core/hook.h"
#include "game/containers/ordered_tree_copy.h"
#include "game/containers/ordered_tree_sentinels.h"

namespace nfs::containers {

OrderedTreeLinks* __attribute__((force_align_arg_pointer, noinline))
OrderedTreeStorage::ConstructEmpty(const OrderedTreeConstructionPolicy& policy) {
    OrderedTreeHeadFactory* const allocateHead = policy.allocateHead;
    const unsigned endMarkerOffset = policy.endMarkerOffset;
    auto* const allocated = static_cast<OrderedTreeLinks*>(allocateHead());
    head = allocated;
    reinterpret_cast<volatile unsigned char*>(allocated)[endMarkerOffset] = 1;
    OrderedTreeLinks* const parentHead = head;
    parentHead->parent = parentHead;
    OrderedTreeLinks* const leftHead = head;
    leftHead->left = leftHead;
    OrderedTreeLinks* const rightHead = head;
    rightHead->right = rightHead;
    size = 0;
    return rightHead;
}

namespace {
// Adapt only the existing typed factory result to the erased allocation policy.
void* AllocateCopyHead16() { return OrderedTreeCopy::AllocateHead16(); }

// Identity keeps each original entry address distinct. Neither native stack
// word of the two-argument form is read by the construction operation.
template <unsigned Identity, OrderedTreeHeadFactory* Allocate, unsigned EndMarker,
          bool ReturnSelf>
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
void* NFS_THISCALL ConstructNoArguments(OrderedTreeStorage* tree) {
    constexpr OrderedTreeConstructionPolicy policy{Allocate, EndMarker};
    OrderedTreeLinks* const capturedHead = tree->ConstructEmpty(policy);
    if constexpr (ReturnSelf) return tree;
    return capturedHead;
}

template <unsigned Identity, OrderedTreeHeadFactory* Allocate, unsigned EndMarker>
__attribute__((force_align_arg_pointer, no_icf,
               optimize("no-optimize-sibling-calls")))
OrderedTreeStorage* NFS_THISCALL ConstructTwoArguments(
    OrderedTreeStorage* tree, unsigned, unsigned) {
    constexpr OrderedTreeConstructionPolicy policy{Allocate, EndMarker};
    tree->ConstructEmpty(policy);
    return tree;
}
}  // namespace
}  // namespace nfs::containers

NFS_BIND_CODE(0x0050C080, nfs::containers::ConstructNoArguments<0x0050C080, &nfs::containers::AllocateSentinel_5047f0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0050C080, nfs::containers::ConstructNoArguments<0x0050C080, &nfs::containers::AllocateSentinel_5047f0, 0x15, true>);
NFS_BIND_CODE(0x0050C0B0, nfs::containers::ConstructNoArguments<0x0050C0B0, &nfs::containers::AllocateSentinel_5048f0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0050C0B0, nfs::containers::ConstructNoArguments<0x0050C0B0, &nfs::containers::AllocateSentinel_5048f0, 0x15, true>);
NFS_BIND_CODE(0x0050C4B0, nfs::containers::ConstructNoArguments<0x0050C4B0, &nfs::containers::AllocateSentinel_5047f0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0050C4B0, nfs::containers::ConstructNoArguments<0x0050C4B0, &nfs::containers::AllocateSentinel_5047f0, 0x15, true>);
NFS_BIND_CODE(0x0050C4E0, nfs::containers::ConstructNoArguments<0x0050C4E0, &nfs::containers::AllocateSentinel_5048f0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0050C4E0, nfs::containers::ConstructNoArguments<0x0050C4E0, &nfs::containers::AllocateSentinel_5048f0, 0x15, true>);
NFS_BIND_CODE(0x005ABB30, nfs::containers::ConstructNoArguments<0x005ABB30, &nfs::containers::AllocateSentinel_594520, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005ABB30, nfs::containers::ConstructNoArguments<0x005ABB30, &nfs::containers::AllocateSentinel_594520, 0x15, true>);
NFS_BIND_CODE(0x005ABB60, nfs::containers::ConstructNoArguments<0x005ABB60, &nfs::containers::AllocateSentinel_594570, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005ABB60, nfs::containers::ConstructNoArguments<0x005ABB60, &nfs::containers::AllocateSentinel_594570, 0x15, true>);
NFS_BIND_CODE(0x005ABB90, nfs::containers::ConstructNoArguments<0x005ABB90, &nfs::containers::AllocateSentinel_5945c0, 0x11, true>);
NFS_DIAGNOSTIC_CODE(0x005ABB90, nfs::containers::ConstructNoArguments<0x005ABB90, &nfs::containers::AllocateSentinel_5945c0, 0x11, true>);
NFS_BIND_CODE(0x005F67C0, nfs::containers::ConstructNoArguments<0x005F67C0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005F67C0, nfs::containers::ConstructNoArguments<0x005F67C0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, true>);
NFS_BIND_CODE(0x005F67F0, nfs::containers::ConstructNoArguments<0x005F67F0, &nfs::containers::AllocateSentinel_5e6b90, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x005F67F0, nfs::containers::ConstructNoArguments<0x005F67F0, &nfs::containers::AllocateSentinel_5e6b90, 0x21, true>);
NFS_BIND_CODE(0x005F6820, nfs::containers::ConstructNoArguments<0x005F6820, &nfs::containers::AllocateSentinel_5e6c40, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005F6820, nfs::containers::ConstructNoArguments<0x005F6820, &nfs::containers::AllocateSentinel_5e6c40, 0x15, true>);
NFS_BIND_CODE(0x005F6890, nfs::containers::ConstructNoArguments<0x005F6890, &nfs::containers::AllocateCopyHead16, 0xf, true>);
NFS_DIAGNOSTIC_CODE(0x005F6890, nfs::containers::ConstructNoArguments<0x005F6890, &nfs::containers::AllocateCopyHead16, 0xf, true>);
NFS_BIND_CODE(0x005F6DC0, nfs::containers::ConstructNoArguments<0x005F6DC0, &nfs::containers::AllocateCopyHead16, 0xf, true>);
NFS_DIAGNOSTIC_CODE(0x005F6DC0, nfs::containers::ConstructNoArguments<0x005F6DC0, &nfs::containers::AllocateCopyHead16, 0xf, true>);
NFS_BIND_CODE(0x005F6EE0, nfs::containers::ConstructNoArguments<0x005F6EE0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005F6EE0, nfs::containers::ConstructNoArguments<0x005F6EE0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, true>);
NFS_BIND_CODE(0x005F6F50, nfs::containers::ConstructNoArguments<0x005F6F50, &nfs::containers::AllocateSentinel_5e6b90, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x005F6F50, nfs::containers::ConstructNoArguments<0x005F6F50, &nfs::containers::AllocateSentinel_5e6b90, 0x21, true>);
NFS_BIND_CODE(0x005F6FC0, nfs::containers::ConstructNoArguments<0x005F6FC0, &nfs::containers::AllocateSentinel_5e6c40, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x005F6FC0, nfs::containers::ConstructNoArguments<0x005F6FC0, &nfs::containers::AllocateSentinel_5e6c40, 0x15, true>);
NFS_BIND_CODE(0x005F79A0, nfs::containers::ConstructNoArguments<0x005F79A0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x005F79A0, nfs::containers::ConstructNoArguments<0x005F79A0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, true>);
NFS_BIND_CODE(0x005F7BA0, nfs::containers::ConstructNoArguments<0x005F7BA0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x005F7BA0, nfs::containers::ConstructNoArguments<0x005F7BA0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, true>);
NFS_BIND_CODE(0x005FA880, nfs::containers::ConstructNoArguments<0x005FA880, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, true>);
NFS_DIAGNOSTIC_CODE(0x005FA880, nfs::containers::ConstructNoArguments<0x005FA880, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, true>);
NFS_BIND_CODE(0x005FA8B0, nfs::containers::ConstructNoArguments<0x005FA8B0, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, true>);
NFS_DIAGNOSTIC_CODE(0x005FA8B0, nfs::containers::ConstructNoArguments<0x005FA8B0, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, true>);
NFS_BIND_CODE(0x0061E3D0, nfs::containers::ConstructNoArguments<0x0061E3D0, &nfs::containers::AllocateSentinel_60cac0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0061E3D0, nfs::containers::ConstructNoArguments<0x0061E3D0, &nfs::containers::AllocateSentinel_60cac0, 0x15, true>);
NFS_BIND_CODE(0x0061E440, nfs::containers::ConstructNoArguments<0x0061E440, &nfs::containers::AllocateSentinel_60cd30, 0x19, true>);
NFS_DIAGNOSTIC_CODE(0x0061E440, nfs::containers::ConstructNoArguments<0x0061E440, &nfs::containers::AllocateSentinel_60cd30, 0x19, true>);
NFS_BIND_CODE(0x0061E570, nfs::containers::ConstructNoArguments<0x0061E570, &nfs::containers::AllocateSentinel_60cac0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0061E570, nfs::containers::ConstructNoArguments<0x0061E570, &nfs::containers::AllocateSentinel_60cac0, 0x15, true>);
NFS_BIND_CODE(0x0061F100, nfs::containers::ConstructNoArguments<0x0061F100, &nfs::containers::AllocateSentinel_60cd30, 0x19, true>);
NFS_DIAGNOSTIC_CODE(0x0061F100, nfs::containers::ConstructNoArguments<0x0061F100, &nfs::containers::AllocateSentinel_60cd30, 0x19, true>);
NFS_BIND_CODE(0x0061F1D0, nfs::containers::ConstructNoArguments<0x0061F1D0, &nfs::containers::AllocateSentinel_60cc50, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x0061F1D0, nfs::containers::ConstructNoArguments<0x0061F1D0, &nfs::containers::AllocateSentinel_60cc50, 0x21, true>);
NFS_BIND_CODE(0x0061F520, nfs::containers::ConstructNoArguments<0x0061F520, &nfs::containers::AllocateSentinel_60cc50, 0x21, true>);
NFS_DIAGNOSTIC_CODE(0x0061F520, nfs::containers::ConstructNoArguments<0x0061F520, &nfs::containers::AllocateSentinel_60cc50, 0x21, true>);
NFS_BIND_CODE(0x006654C0, nfs::containers::ConstructNoArguments<0x006654C0, &nfs::containers::AllocateSentinel_65cfa0, 0x29, true>);
NFS_DIAGNOSTIC_CODE(0x006654C0, nfs::containers::ConstructNoArguments<0x006654C0, &nfs::containers::AllocateSentinel_65cfa0, 0x29, true>);
NFS_BIND_CODE(0x00665550, nfs::containers::ConstructNoArguments<0x00665550, &nfs::containers::AllocateSentinel_65cfa0, 0x29, true>);
NFS_DIAGNOSTIC_CODE(0x00665550, nfs::containers::ConstructNoArguments<0x00665550, &nfs::containers::AllocateSentinel_65cfa0, 0x29, true>);
NFS_BIND_CODE(0x00685060, nfs::containers::ConstructNoArguments<0x00685060, &nfs::containers::AllocateSentinel_675a10, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00685060, nfs::containers::ConstructNoArguments<0x00685060, &nfs::containers::AllocateSentinel_675a10, 0x15, true>);
NFS_BIND_CODE(0x00685090, nfs::containers::ConstructNoArguments<0x00685090, &nfs::containers::AllocateSentinel_675ab0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00685090, nfs::containers::ConstructNoArguments<0x00685090, &nfs::containers::AllocateSentinel_675ab0, 0x15, true>);
NFS_BIND_CODE(0x006850C0, nfs::containers::ConstructNoArguments<0x006850C0, &nfs::containers::AllocateSentinel_675b80, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006850C0, nfs::containers::ConstructNoArguments<0x006850C0, &nfs::containers::AllocateSentinel_675b80, 0x15, true>);
NFS_BIND_CODE(0x006850F0, nfs::containers::ConstructNoArguments<0x006850F0, &nfs::containers::AllocateSentinel_675b80, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006850F0, nfs::containers::ConstructNoArguments<0x006850F0, &nfs::containers::AllocateSentinel_675b80, 0x15, true>);
NFS_BIND_CODE(0x00685160, nfs::containers::ConstructNoArguments<0x00685160, &nfs::containers::AllocateSentinel_675ab0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00685160, nfs::containers::ConstructNoArguments<0x00685160, &nfs::containers::AllocateSentinel_675ab0, 0x15, true>);
NFS_BIND_CODE(0x00686720, nfs::containers::ConstructNoArguments<0x00686720, &nfs::containers::AllocateSentinel_675a10, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00686720, nfs::containers::ConstructNoArguments<0x00686720, &nfs::containers::AllocateSentinel_675a10, 0x15, true>);
NFS_BIND_CODE(0x006BBA40, nfs::containers::ConstructNoArguments<0x006BBA40, &nfs::containers::AllocateSentinel_6a63a0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006BBA40, nfs::containers::ConstructNoArguments<0x006BBA40, &nfs::containers::AllocateSentinel_6a63a0, 0x15, true>);
NFS_BIND_CODE(0x006BBA70, nfs::containers::ConstructNoArguments<0x006BBA70, &nfs::containers::AllocateSentinel_6a63a0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006BBA70, nfs::containers::ConstructNoArguments<0x006BBA70, &nfs::containers::AllocateSentinel_6a63a0, 0x15, true>);
NFS_BIND_CODE(0x006E5640, nfs::containers::ConstructNoArguments<0x006E5640, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, true>);
NFS_DIAGNOSTIC_CODE(0x006E5640, nfs::containers::ConstructNoArguments<0x006E5640, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, true>);
NFS_BIND_CODE(0x006E5670, nfs::containers::ConstructNoArguments<0x006E5670, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, true>);
NFS_DIAGNOSTIC_CODE(0x006E5670, nfs::containers::ConstructNoArguments<0x006E5670, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, true>);
NFS_BIND_CODE(0x006FC9E0, nfs::containers::ConstructNoArguments<0x006FC9E0, &nfs::containers::AllocateSentinel_6efef0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006FC9E0, nfs::containers::ConstructNoArguments<0x006FC9E0, &nfs::containers::AllocateSentinel_6efef0, 0x15, true>);
NFS_BIND_CODE(0x006FCDA0, nfs::containers::ConstructNoArguments<0x006FCDA0, &nfs::containers::AllocateSentinel_6efef0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x006FCDA0, nfs::containers::ConstructNoArguments<0x006FCDA0, &nfs::containers::AllocateSentinel_6efef0, 0x15, true>);
NFS_BIND_CODE(0x00731720, nfs::containers::ConstructNoArguments<0x00731720, &nfs::containers::AllocateSentinel_72b5c0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00731720, nfs::containers::ConstructNoArguments<0x00731720, &nfs::containers::AllocateSentinel_72b5c0, 0x15, true>);
NFS_BIND_CODE(0x00731800, nfs::containers::ConstructNoArguments<0x00731800, &nfs::containers::AllocateSentinel_72b5c0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00731800, nfs::containers::ConstructNoArguments<0x00731800, &nfs::containers::AllocateSentinel_72b5c0, 0x15, true>);
NFS_BIND_CODE(0x0075EF70, nfs::containers::ConstructNoArguments<0x0075EF70, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0075EF70, nfs::containers::ConstructNoArguments<0x0075EF70, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_BIND_CODE(0x0075EFE0, nfs::containers::ConstructNoArguments<0x0075EFE0, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0075EFE0, nfs::containers::ConstructNoArguments<0x0075EFE0, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_BIND_CODE(0x0075F1D0, nfs::containers::ConstructNoArguments<0x0075F1D0, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0075F1D0, nfs::containers::ConstructNoArguments<0x0075F1D0, &nfs::containers::AllocateSentinel_74cd10, 0x15, true>);
NFS_BIND_CODE(0x00785080, nfs::containers::ConstructNoArguments<0x00785080, &nfs::containers::AllocateSentinel_771d20, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00785080, nfs::containers::ConstructNoArguments<0x00785080, &nfs::containers::AllocateSentinel_771d20, 0x15, true>);
NFS_BIND_CODE(0x007850B0, nfs::containers::ConstructNoArguments<0x007850B0, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007850B0, nfs::containers::ConstructNoArguments<0x007850B0, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_BIND_CODE(0x007850E0, nfs::containers::ConstructNoArguments<0x007850E0, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007850E0, nfs::containers::ConstructNoArguments<0x007850E0, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_BIND_CODE(0x00785110, nfs::containers::ConstructNoArguments<0x00785110, &nfs::containers::AllocateSentinel_771f50, 0xf, true>);
NFS_DIAGNOSTIC_CODE(0x00785110, nfs::containers::ConstructNoArguments<0x00785110, &nfs::containers::AllocateSentinel_771f50, 0xf, true>);
NFS_BIND_CODE(0x00785140, nfs::containers::ConstructNoArguments<0x00785140, &nfs::containers::AllocateSentinel_77a230, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00785140, nfs::containers::ConstructNoArguments<0x00785140, &nfs::containers::AllocateSentinel_77a230, 0x15, true>);
NFS_BIND_CODE(0x00785170, nfs::containers::ConstructNoArguments<0x00785170, &nfs::containers::AllocateSentinel_772030, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00785170, nfs::containers::ConstructNoArguments<0x00785170, &nfs::containers::AllocateSentinel_772030, 0x15, true>);
NFS_BIND_CODE(0x007851D0, nfs::containers::ConstructNoArguments<0x007851D0, &nfs::containers::AllocateSentinel_771d20, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007851D0, nfs::containers::ConstructNoArguments<0x007851D0, &nfs::containers::AllocateSentinel_771d20, 0x15, true>);
NFS_BIND_CODE(0x007852D0, nfs::containers::ConstructNoArguments<0x007852D0, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007852D0, nfs::containers::ConstructNoArguments<0x007852D0, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_BIND_CODE(0x00785340, nfs::containers::ConstructNoArguments<0x00785340, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00785340, nfs::containers::ConstructNoArguments<0x00785340, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_BIND_CODE(0x00785990, nfs::containers::ConstructNoArguments<0x00785990, &nfs::containers::AllocateSentinel_771f50, 0xf, true>);
NFS_DIAGNOSTIC_CODE(0x00785990, nfs::containers::ConstructNoArguments<0x00785990, &nfs::containers::AllocateSentinel_771f50, 0xf, true>);
NFS_BIND_CODE(0x007866F0, nfs::containers::ConstructNoArguments<0x007866F0, &nfs::containers::AllocateSentinel_77a230, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007866F0, nfs::containers::ConstructNoArguments<0x007866F0, &nfs::containers::AllocateSentinel_77a230, 0x15, true>);
NFS_BIND_CODE(0x00786880, nfs::containers::ConstructNoArguments<0x00786880, &nfs::containers::AllocateSentinel_772030, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00786880, nfs::containers::ConstructNoArguments<0x00786880, &nfs::containers::AllocateSentinel_772030, 0x15, true>);
NFS_BIND_CODE(0x00787670, nfs::containers::ConstructNoArguments<0x00787670, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x00787670, nfs::containers::ConstructNoArguments<0x00787670, &nfs::containers::AllocateSentinel_771e00, 0x15, true>);
NFS_BIND_CODE(0x007876A0, nfs::containers::ConstructNoArguments<0x007876A0, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x007876A0, nfs::containers::ConstructNoArguments<0x007876A0, &nfs::containers::AllocateSentinel_771eb0, 0x15, true>);
NFS_BIND_CODE(0x0079B920, nfs::containers::ConstructNoArguments<0x0079B920, &nfs::containers::AllocateSentinel_792860, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0079B920, nfs::containers::ConstructNoArguments<0x0079B920, &nfs::containers::AllocateSentinel_792860, 0x15, true>);
NFS_BIND_CODE(0x0079B950, nfs::containers::ConstructNoArguments<0x0079B950, &nfs::containers::AllocateSentinel_792860, 0x15, true>);
NFS_DIAGNOSTIC_CODE(0x0079B950, nfs::containers::ConstructNoArguments<0x0079B950, &nfs::containers::AllocateSentinel_792860, 0x15, true>);
NFS_BIND_CODE(0x005093C0, nfs::containers::ConstructTwoArguments<0x005093C0, &nfs::containers::AllocateSentinel_5047f0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005093C0, nfs::containers::ConstructTwoArguments<0x005093C0, &nfs::containers::AllocateSentinel_5047f0, 0x15>);
NFS_BIND_CODE(0x005093F0, nfs::containers::ConstructTwoArguments<0x005093F0, &nfs::containers::AllocateSentinel_5048f0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005093F0, nfs::containers::ConstructTwoArguments<0x005093F0, &nfs::containers::AllocateSentinel_5048f0, 0x15>);
NFS_BIND_CODE(0x005A6440, nfs::containers::ConstructTwoArguments<0x005A6440, &nfs::containers::AllocateSentinel_594520, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005A6440, nfs::containers::ConstructTwoArguments<0x005A6440, &nfs::containers::AllocateSentinel_594520, 0x15>);
NFS_BIND_CODE(0x005A6470, nfs::containers::ConstructTwoArguments<0x005A6470, &nfs::containers::AllocateSentinel_594570, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005A6470, nfs::containers::ConstructTwoArguments<0x005A6470, &nfs::containers::AllocateSentinel_594570, 0x15>);
NFS_BIND_CODE(0x005A64A0, nfs::containers::ConstructTwoArguments<0x005A64A0, &nfs::containers::AllocateSentinel_5945c0, 0x11>);
NFS_DIAGNOSTIC_CODE(0x005A64A0, nfs::containers::ConstructTwoArguments<0x005A64A0, &nfs::containers::AllocateSentinel_5945c0, 0x11>);
NFS_BIND_CODE(0x005EE540, nfs::containers::ConstructTwoArguments<0x005EE540, &nfs::containers::AllocateSentinel_5e6a30, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005EE540, nfs::containers::ConstructTwoArguments<0x005EE540, &nfs::containers::AllocateSentinel_5e6a30, 0x15>);
NFS_BIND_CODE(0x005EE570, nfs::containers::ConstructTwoArguments<0x005EE570, &nfs::containers::AllocateSentinel_5e6b90, 0x21>);
NFS_DIAGNOSTIC_CODE(0x005EE570, nfs::containers::ConstructTwoArguments<0x005EE570, &nfs::containers::AllocateSentinel_5e6b90, 0x21>);
NFS_BIND_CODE(0x005EE5A0, nfs::containers::ConstructTwoArguments<0x005EE5A0, &nfs::containers::AllocateSentinel_5e6c40, 0x15>);
NFS_DIAGNOSTIC_CODE(0x005EE5A0, nfs::containers::ConstructTwoArguments<0x005EE5A0, &nfs::containers::AllocateSentinel_5e6c40, 0x15>);
NFS_BIND_CODE(0x005EE5D0, nfs::containers::ConstructTwoArguments<0x005EE5D0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21>);
NFS_DIAGNOSTIC_CODE(0x005EE5D0, nfs::containers::ConstructTwoArguments<0x005EE5D0, &nfs::containers::AllocateSentinel_5e6dc0, 0x21>);
NFS_BIND_CODE(0x005EE600, nfs::containers::ConstructTwoArguments<0x005EE600, &nfs::containers::AllocateCopyHead16, 0xf>);
NFS_DIAGNOSTIC_CODE(0x005EE600, nfs::containers::ConstructTwoArguments<0x005EE600, &nfs::containers::AllocateCopyHead16, 0xf>);
NFS_BIND_CODE(0x005EE630, nfs::containers::ConstructTwoArguments<0x005EE630, &nfs::containers::AllocateSentinel_5e6e80, 0x1d>);
NFS_DIAGNOSTIC_CODE(0x005EE630, nfs::containers::ConstructTwoArguments<0x005EE630, &nfs::containers::AllocateSentinel_5e6e80, 0x1d>);
NFS_BIND_CODE(0x00613570, nfs::containers::ConstructTwoArguments<0x00613570, &nfs::containers::AllocateSentinel_60cac0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x00613570, nfs::containers::ConstructTwoArguments<0x00613570, &nfs::containers::AllocateSentinel_60cac0, 0x15>);
NFS_BIND_CODE(0x006135A0, nfs::containers::ConstructTwoArguments<0x006135A0, &nfs::containers::AllocateSentinel_60cc50, 0x21>);
NFS_DIAGNOSTIC_CODE(0x006135A0, nfs::containers::ConstructTwoArguments<0x006135A0, &nfs::containers::AllocateSentinel_60cc50, 0x21>);
NFS_BIND_CODE(0x006135D0, nfs::containers::ConstructTwoArguments<0x006135D0, &nfs::containers::AllocateSentinel_60cd30, 0x19>);
NFS_DIAGNOSTIC_CODE(0x006135D0, nfs::containers::ConstructTwoArguments<0x006135D0, &nfs::containers::AllocateSentinel_60cd30, 0x19>);
NFS_BIND_CODE(0x00644760, nfs::containers::ConstructTwoArguments<0x00644760, &nfs::containers::AllocateSentinel_63fe90, 0x15>);
NFS_DIAGNOSTIC_CODE(0x00644760, nfs::containers::ConstructTwoArguments<0x00644760, &nfs::containers::AllocateSentinel_63fe90, 0x15>);
NFS_BIND_CODE(0x0065FC00, nfs::containers::ConstructTwoArguments<0x0065FC00, &nfs::containers::AllocateSentinel_65cfa0, 0x29>);
NFS_DIAGNOSTIC_CODE(0x0065FC00, nfs::containers::ConstructTwoArguments<0x0065FC00, &nfs::containers::AllocateSentinel_65cfa0, 0x29>);
NFS_BIND_CODE(0x006804D0, nfs::containers::ConstructTwoArguments<0x006804D0, &nfs::containers::AllocateSentinel_675a10, 0x15>);
NFS_DIAGNOSTIC_CODE(0x006804D0, nfs::containers::ConstructTwoArguments<0x006804D0, &nfs::containers::AllocateSentinel_675a10, 0x15>);
NFS_BIND_CODE(0x00680500, nfs::containers::ConstructTwoArguments<0x00680500, &nfs::containers::AllocateSentinel_675ab0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x00680500, nfs::containers::ConstructTwoArguments<0x00680500, &nfs::containers::AllocateSentinel_675ab0, 0x15>);
NFS_BIND_CODE(0x00680530, nfs::containers::ConstructTwoArguments<0x00680530, &nfs::containers::AllocateSentinel_675b80, 0x15>);
NFS_DIAGNOSTIC_CODE(0x00680530, nfs::containers::ConstructTwoArguments<0x00680530, &nfs::containers::AllocateSentinel_675b80, 0x15>);
NFS_BIND_CODE(0x006B7540, nfs::containers::ConstructTwoArguments<0x006B7540, &nfs::containers::AllocateSentinel_6a63a0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x006B7540, nfs::containers::ConstructTwoArguments<0x006B7540, &nfs::containers::AllocateSentinel_6a63a0, 0x15>);
NFS_BIND_CODE(0x006E27E0, nfs::containers::ConstructTwoArguments<0x006E27E0, &nfs::containers::AllocateSentinel_6dd6f0, 0x25>);
NFS_DIAGNOSTIC_CODE(0x006E27E0, nfs::containers::ConstructTwoArguments<0x006E27E0, &nfs::containers::AllocateSentinel_6dd6f0, 0x25>);
NFS_BIND_CODE(0x006F7AB0, nfs::containers::ConstructTwoArguments<0x006F7AB0, &nfs::containers::AllocateSentinel_6efef0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x006F7AB0, nfs::containers::ConstructTwoArguments<0x006F7AB0, &nfs::containers::AllocateSentinel_6efef0, 0x15>);
NFS_BIND_CODE(0x0072ECC0, nfs::containers::ConstructTwoArguments<0x0072ECC0, &nfs::containers::AllocateSentinel_72b5c0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0072ECC0, nfs::containers::ConstructTwoArguments<0x0072ECC0, &nfs::containers::AllocateSentinel_72b5c0, 0x15>);
NFS_BIND_CODE(0x0075AA00, nfs::containers::ConstructTwoArguments<0x0075AA00, &nfs::containers::AllocateSentinel_74cd10, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0075AA00, nfs::containers::ConstructTwoArguments<0x0075AA00, &nfs::containers::AllocateSentinel_74cd10, 0x15>);
NFS_BIND_CODE(0x0077CFC0, nfs::containers::ConstructTwoArguments<0x0077CFC0, &nfs::containers::AllocateSentinel_771d20, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0077CFC0, nfs::containers::ConstructTwoArguments<0x0077CFC0, &nfs::containers::AllocateSentinel_771d20, 0x15>);
NFS_BIND_CODE(0x0077CFF0, nfs::containers::ConstructTwoArguments<0x0077CFF0, &nfs::containers::AllocateSentinel_771e00, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0077CFF0, nfs::containers::ConstructTwoArguments<0x0077CFF0, &nfs::containers::AllocateSentinel_771e00, 0x15>);
NFS_BIND_CODE(0x0077D020, nfs::containers::ConstructTwoArguments<0x0077D020, &nfs::containers::AllocateSentinel_771eb0, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0077D020, nfs::containers::ConstructTwoArguments<0x0077D020, &nfs::containers::AllocateSentinel_771eb0, 0x15>);
NFS_BIND_CODE(0x0077D050, nfs::containers::ConstructTwoArguments<0x0077D050, &nfs::containers::AllocateSentinel_771f50, 0xf>);
NFS_DIAGNOSTIC_CODE(0x0077D050, nfs::containers::ConstructTwoArguments<0x0077D050, &nfs::containers::AllocateSentinel_771f50, 0xf>);
NFS_BIND_CODE(0x0077D080, nfs::containers::ConstructTwoArguments<0x0077D080, &nfs::containers::AllocateSentinel_77a230, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0077D080, nfs::containers::ConstructTwoArguments<0x0077D080, &nfs::containers::AllocateSentinel_77a230, 0x15>);
NFS_BIND_CODE(0x0077D0B0, nfs::containers::ConstructTwoArguments<0x0077D0B0, &nfs::containers::AllocateSentinel_772030, 0x15>);
NFS_DIAGNOSTIC_CODE(0x0077D0B0, nfs::containers::ConstructTwoArguments<0x0077D0B0, &nfs::containers::AllocateSentinel_772030, 0x15>);
NFS_BIND_CODE(0x007975D0, nfs::containers::ConstructTwoArguments<0x007975D0, &nfs::containers::AllocateSentinel_792860, 0x15>);
NFS_DIAGNOSTIC_CODE(0x007975D0, nfs::containers::ConstructTwoArguments<0x007975D0, &nfs::containers::AllocateSentinel_792860, 0x15>);
NFS_BIND_CODE(0x00506710, nfs::containers::ConstructNoArguments<0x00506710, &nfs::containers::AllocateSentinel_5047f0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00506710, nfs::containers::ConstructNoArguments<0x00506710, &nfs::containers::AllocateSentinel_5047f0, 0x15, false>);
NFS_BIND_CODE(0x00506740, nfs::containers::ConstructNoArguments<0x00506740, &nfs::containers::AllocateSentinel_5048f0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00506740, nfs::containers::ConstructNoArguments<0x00506740, &nfs::containers::AllocateSentinel_5048f0, 0x15, false>);
NFS_BIND_CODE(0x0059C530, nfs::containers::ConstructNoArguments<0x0059C530, &nfs::containers::AllocateSentinel_594520, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0059C530, nfs::containers::ConstructNoArguments<0x0059C530, &nfs::containers::AllocateSentinel_594520, 0x15, false>);
NFS_BIND_CODE(0x0059C570, nfs::containers::ConstructNoArguments<0x0059C570, &nfs::containers::AllocateSentinel_594570, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0059C570, nfs::containers::ConstructNoArguments<0x0059C570, &nfs::containers::AllocateSentinel_594570, 0x15, false>);
NFS_BIND_CODE(0x0059C5B0, nfs::containers::ConstructNoArguments<0x0059C5B0, &nfs::containers::AllocateSentinel_5945c0, 0x11, false>);
NFS_DIAGNOSTIC_CODE(0x0059C5B0, nfs::containers::ConstructNoArguments<0x0059C5B0, &nfs::containers::AllocateSentinel_5945c0, 0x11, false>);
NFS_BIND_CODE(0x005EA8D0, nfs::containers::ConstructNoArguments<0x005EA8D0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x005EA8D0, nfs::containers::ConstructNoArguments<0x005EA8D0, &nfs::containers::AllocateSentinel_5e6a30, 0x15, false>);
NFS_BIND_CODE(0x005EA900, nfs::containers::ConstructNoArguments<0x005EA900, &nfs::containers::AllocateSentinel_5e6b90, 0x21, false>);
NFS_DIAGNOSTIC_CODE(0x005EA900, nfs::containers::ConstructNoArguments<0x005EA900, &nfs::containers::AllocateSentinel_5e6b90, 0x21, false>);
NFS_BIND_CODE(0x005EA930, nfs::containers::ConstructNoArguments<0x005EA930, &nfs::containers::AllocateSentinel_5e6c40, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x005EA930, nfs::containers::ConstructNoArguments<0x005EA930, &nfs::containers::AllocateSentinel_5e6c40, 0x15, false>);
NFS_BIND_CODE(0x005EA970, nfs::containers::ConstructNoArguments<0x005EA970, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, false>);
NFS_DIAGNOSTIC_CODE(0x005EA970, nfs::containers::ConstructNoArguments<0x005EA970, &nfs::containers::AllocateSentinel_5e6dc0, 0x21, false>);
NFS_BIND_CODE(0x005EA9D0, nfs::containers::ConstructNoArguments<0x005EA9D0, &nfs::containers::AllocateCopyHead16, 0xf, false>);
NFS_DIAGNOSTIC_CODE(0x005EA9D0, nfs::containers::ConstructNoArguments<0x005EA9D0, &nfs::containers::AllocateCopyHead16, 0xf, false>);
NFS_BIND_CODE(0x005EAA00, nfs::containers::ConstructNoArguments<0x005EAA00, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, false>);
NFS_DIAGNOSTIC_CODE(0x005EAA00, nfs::containers::ConstructNoArguments<0x005EAA00, &nfs::containers::AllocateSentinel_5e6e80, 0x1d, false>);
NFS_BIND_CODE(0x00610000, nfs::containers::ConstructNoArguments<0x00610000, &nfs::containers::AllocateSentinel_60cac0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00610000, nfs::containers::ConstructNoArguments<0x00610000, &nfs::containers::AllocateSentinel_60cac0, 0x15, false>);
NFS_BIND_CODE(0x00610060, nfs::containers::ConstructNoArguments<0x00610060, &nfs::containers::AllocateSentinel_60cc50, 0x21, false>);
NFS_DIAGNOSTIC_CODE(0x00610060, nfs::containers::ConstructNoArguments<0x00610060, &nfs::containers::AllocateSentinel_60cc50, 0x21, false>);
NFS_BIND_CODE(0x006100A0, nfs::containers::ConstructNoArguments<0x006100A0, &nfs::containers::AllocateSentinel_60cd30, 0x19, false>);
NFS_DIAGNOSTIC_CODE(0x006100A0, nfs::containers::ConstructNoArguments<0x006100A0, &nfs::containers::AllocateSentinel_60cd30, 0x19, false>);
NFS_BIND_CODE(0x006437F0, nfs::containers::ConstructNoArguments<0x006437F0, &nfs::containers::AllocateSentinel_63fe90, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x006437F0, nfs::containers::ConstructNoArguments<0x006437F0, &nfs::containers::AllocateSentinel_63fe90, 0x15, false>);
NFS_BIND_CODE(0x0065E110, nfs::containers::ConstructNoArguments<0x0065E110, &nfs::containers::AllocateSentinel_65cfa0, 0x29, false>);
NFS_DIAGNOSTIC_CODE(0x0065E110, nfs::containers::ConstructNoArguments<0x0065E110, &nfs::containers::AllocateSentinel_65cfa0, 0x29, false>);
NFS_BIND_CODE(0x0067A9E0, nfs::containers::ConstructNoArguments<0x0067A9E0, &nfs::containers::AllocateSentinel_675a10, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0067A9E0, nfs::containers::ConstructNoArguments<0x0067A9E0, &nfs::containers::AllocateSentinel_675a10, 0x15, false>);
NFS_BIND_CODE(0x0067AA10, nfs::containers::ConstructNoArguments<0x0067AA10, &nfs::containers::AllocateSentinel_675ab0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0067AA10, nfs::containers::ConstructNoArguments<0x0067AA10, &nfs::containers::AllocateSentinel_675ab0, 0x15, false>);
NFS_BIND_CODE(0x0067AA60, nfs::containers::ConstructNoArguments<0x0067AA60, &nfs::containers::AllocateSentinel_675b80, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0067AA60, nfs::containers::ConstructNoArguments<0x0067AA60, &nfs::containers::AllocateSentinel_675b80, 0x15, false>);
NFS_BIND_CODE(0x006B1080, nfs::containers::ConstructNoArguments<0x006B1080, &nfs::containers::AllocateSentinel_6a63a0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x006B1080, nfs::containers::ConstructNoArguments<0x006B1080, &nfs::containers::AllocateSentinel_6a63a0, 0x15, false>);
NFS_BIND_CODE(0x006E1AB0, nfs::containers::ConstructNoArguments<0x006E1AB0, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, false>);
NFS_DIAGNOSTIC_CODE(0x006E1AB0, nfs::containers::ConstructNoArguments<0x006E1AB0, &nfs::containers::AllocateSentinel_6dd6f0, 0x25, false>);
NFS_BIND_CODE(0x006F3C30, nfs::containers::ConstructNoArguments<0x006F3C30, &nfs::containers::AllocateSentinel_6efef0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x006F3C30, nfs::containers::ConstructNoArguments<0x006F3C30, &nfs::containers::AllocateSentinel_6efef0, 0x15, false>);
NFS_BIND_CODE(0x0072D240, nfs::containers::ConstructNoArguments<0x0072D240, &nfs::containers::AllocateSentinel_72b5c0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0072D240, nfs::containers::ConstructNoArguments<0x0072D240, &nfs::containers::AllocateSentinel_72b5c0, 0x15, false>);
NFS_BIND_CODE(0x00754870, nfs::containers::ConstructNoArguments<0x00754870, &nfs::containers::AllocateSentinel_74cd10, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00754870, nfs::containers::ConstructNoArguments<0x00754870, &nfs::containers::AllocateSentinel_74cd10, 0x15, false>);
NFS_BIND_CODE(0x00779FD0, nfs::containers::ConstructNoArguments<0x00779FD0, &nfs::containers::AllocateSentinel_771d20, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00779FD0, nfs::containers::ConstructNoArguments<0x00779FD0, &nfs::containers::AllocateSentinel_771d20, 0x15, false>);
NFS_BIND_CODE(0x0077A050, nfs::containers::ConstructNoArguments<0x0077A050, &nfs::containers::AllocateSentinel_771e00, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0077A050, nfs::containers::ConstructNoArguments<0x0077A050, &nfs::containers::AllocateSentinel_771e00, 0x15, false>);
NFS_BIND_CODE(0x0077A080, nfs::containers::ConstructNoArguments<0x0077A080, &nfs::containers::AllocateSentinel_771eb0, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0077A080, nfs::containers::ConstructNoArguments<0x0077A080, &nfs::containers::AllocateSentinel_771eb0, 0x15, false>);
NFS_BIND_CODE(0x0077A0C0, nfs::containers::ConstructNoArguments<0x0077A0C0, &nfs::containers::AllocateSentinel_771f50, 0xf, false>);
NFS_DIAGNOSTIC_CODE(0x0077A0C0, nfs::containers::ConstructNoArguments<0x0077A0C0, &nfs::containers::AllocateSentinel_771f50, 0xf, false>);
NFS_BIND_CODE(0x0077A100, nfs::containers::ConstructNoArguments<0x0077A100, &nfs::containers::AllocateSentinel_772030, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0077A100, nfs::containers::ConstructNoArguments<0x0077A100, &nfs::containers::AllocateSentinel_772030, 0x15, false>);
NFS_BIND_CODE(0x0077C8B0, nfs::containers::ConstructNoArguments<0x0077C8B0, &nfs::containers::AllocateSentinel_77a230, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x0077C8B0, nfs::containers::ConstructNoArguments<0x0077C8B0, &nfs::containers::AllocateSentinel_77a230, 0x15, false>);
NFS_BIND_CODE(0x00794630, nfs::containers::ConstructNoArguments<0x00794630, &nfs::containers::AllocateSentinel_792860, 0x15, false>);
NFS_DIAGNOSTIC_CODE(0x00794630, nfs::containers::ConstructNoArguments<0x00794630, &nfs::containers::AllocateSentinel_792860, 0x15, false>);
