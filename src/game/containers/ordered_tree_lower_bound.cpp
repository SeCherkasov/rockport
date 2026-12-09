#include "game/containers/ordered_tree_extrema.h"
#include "core/hook.h"

namespace nfs::containers {
namespace {
// Only the links and the unsigned key prefix are observed by this search.
// The nil byte policy does not establish the full node or payload extent.
struct __attribute__((may_alias)) OrderedTreeKeyPrefix {
    OrderedTreeLinks links;
    unsigned key;
};
static_assert(offsetof(OrderedTreeKeyPrefix, key) == 0x0c);
static_assert(sizeof(OrderedTreeKeyPrefix) == 0x10);

bool IsEnd(OrderedTreeLinks* node, OrderedTreeNilByte nil) {
    return reinterpret_cast<const volatile unsigned char*>(node)[
        static_cast<unsigned>(nil)] != 0;
}
}  // namespace

OrderedTreeLinks* OrderedTreeStorage::LowerBound(
    const unsigned* key, OrderedTreeNilByte nil) const {
    OrderedTreeLinks* bound = head;
    OrderedTreeLinks* node = bound->parent;
    if (IsEnd(node, nil)) return bound;

    // The original loads the query once, only after the nonempty-root gate.
    const unsigned wanted = *key;
    do {
        if (reinterpret_cast<const OrderedTreeKeyPrefix*>(node)->key >= wanted) {
            bound = node;
            node = node->left;
        } else {
            node = node->right;
        }
    } while (!IsEnd(node, nil));
    return bound;
}

template <unsigned Identity, OrderedTreeNilByte Nil>
struct OrderedTreeLowerBoundEntries {
    __attribute__((force_align_arg_pointer, noipa, no_icf))
    static OrderedTreeLinks* NFS_THISCALL Find(
        const OrderedTreeStorage* tree, const unsigned* key) {
        return tree->LowerBound(key, Nil);
    }
};
}  // namespace nfs::containers

NFS_BIND_CODE(0x00455280, nfs::containers::OrderedTreeLowerBoundEntries<0x00455280u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_DIAGNOSTIC_CODE(0x00455280, nfs::containers::OrderedTreeLowerBoundEntries<0x00455280u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_BIND_CODE(0x00504660, nfs::containers::OrderedTreeLowerBoundEntries<0x00504660u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x00504660, nfs::containers::OrderedTreeLowerBoundEntries<0x00504660u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x005046a0, nfs::containers::OrderedTreeLowerBoundEntries<0x005046a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x005046a0, nfs::containers::OrderedTreeLowerBoundEntries<0x005046a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0058b200, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b200u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x0058b200, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b200u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0058b360, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b360u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x0058b360, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b360u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0058b4c0, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b4c0u, nfs::containers::OrderedTreeNilByte::Byte11>::Find);
NFS_DIAGNOSTIC_CODE(0x0058b4c0, nfs::containers::OrderedTreeLowerBoundEntries<0x0058b4c0u, nfs::containers::OrderedTreeNilByte::Byte11>::Find);
NFS_BIND_CODE(0x005e6590, nfs::containers::OrderedTreeLowerBoundEntries<0x005e6590u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x005e6590, nfs::containers::OrderedTreeLowerBoundEntries<0x005e6590u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x005e65c0, nfs::containers::OrderedTreeLowerBoundEntries<0x005e65c0u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_DIAGNOSTIC_CODE(0x005e65c0, nfs::containers::OrderedTreeLowerBoundEntries<0x005e65c0u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_BIND_CODE(0x005e65f0, nfs::containers::OrderedTreeLowerBoundEntries<0x005e65f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x005e65f0, nfs::containers::OrderedTreeLowerBoundEntries<0x005e65f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x005e6650, nfs::containers::OrderedTreeLowerBoundEntries<0x005e6650u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_DIAGNOSTIC_CODE(0x005e6650, nfs::containers::OrderedTreeLowerBoundEntries<0x005e6650u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_BIND_CODE(0x0060c930, nfs::containers::OrderedTreeLowerBoundEntries<0x0060c930u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x0060c930, nfs::containers::OrderedTreeLowerBoundEntries<0x0060c930u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0060c9b0, nfs::containers::OrderedTreeLowerBoundEntries<0x0060c9b0u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_DIAGNOSTIC_CODE(0x0060c9b0, nfs::containers::OrderedTreeLowerBoundEntries<0x0060c9b0u, nfs::containers::OrderedTreeNilByte::Byte21>::Find);
NFS_BIND_CODE(0x0060ca00, nfs::containers::OrderedTreeLowerBoundEntries<0x0060ca00u, nfs::containers::OrderedTreeNilByte::Byte19>::Find);
NFS_DIAGNOSTIC_CODE(0x0060ca00, nfs::containers::OrderedTreeLowerBoundEntries<0x0060ca00u, nfs::containers::OrderedTreeNilByte::Byte19>::Find);
NFS_BIND_CODE(0x00635360, nfs::containers::OrderedTreeLowerBoundEntries<0x00635360u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x00635360, nfs::containers::OrderedTreeLowerBoundEntries<0x00635360u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0065cd60, nfs::containers::OrderedTreeLowerBoundEntries<0x0065cd60u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x0065cd60, nfs::containers::OrderedTreeLowerBoundEntries<0x0065cd60u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0065ce00, nfs::containers::OrderedTreeLowerBoundEntries<0x0065ce00u, nfs::containers::OrderedTreeNilByte::Byte1D>::Find);
NFS_DIAGNOSTIC_CODE(0x0065ce00, nfs::containers::OrderedTreeLowerBoundEntries<0x0065ce00u, nfs::containers::OrderedTreeNilByte::Byte1D>::Find);
NFS_BIND_CODE(0x006756a0, nfs::containers::OrderedTreeLowerBoundEntries<0x006756a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x006756a0, nfs::containers::OrderedTreeLowerBoundEntries<0x006756a0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x006756f0, nfs::containers::OrderedTreeLowerBoundEntries<0x006756f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x006756f0, nfs::containers::OrderedTreeLowerBoundEntries<0x006756f0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x006a6310, nfs::containers::OrderedTreeLowerBoundEntries<0x006a6310u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x006a6310, nfs::containers::OrderedTreeLowerBoundEntries<0x006a6310u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x006d9c60, nfs::containers::OrderedTreeLowerBoundEntries<0x006d9c60u, nfs::containers::OrderedTreeNilByte::Byte25>::Find);
NFS_DIAGNOSTIC_CODE(0x006d9c60, nfs::containers::OrderedTreeLowerBoundEntries<0x006d9c60u, nfs::containers::OrderedTreeNilByte::Byte25>::Find);
NFS_BIND_CODE(0x006efe60, nfs::containers::OrderedTreeLowerBoundEntries<0x006efe60u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x006efe60, nfs::containers::OrderedTreeLowerBoundEntries<0x006efe60u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x0072b530, nfs::containers::OrderedTreeLowerBoundEntries<0x0072b530u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x0072b530, nfs::containers::OrderedTreeLowerBoundEntries<0x0072b530u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x007718b0, nfs::containers::OrderedTreeLowerBoundEntries<0x007718b0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x007718b0, nfs::containers::OrderedTreeLowerBoundEntries<0x007718b0u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x00771980, nfs::containers::OrderedTreeLowerBoundEntries<0x00771980u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x00771980, nfs::containers::OrderedTreeLowerBoundEntries<0x00771980u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_BIND_CODE(0x00771c10, nfs::containers::OrderedTreeLowerBoundEntries<0x00771c10u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
NFS_DIAGNOSTIC_CODE(0x00771c10, nfs::containers::OrderedTreeLowerBoundEntries<0x00771c10u, nfs::containers::OrderedTreeNilByte::Byte15>::Find);
