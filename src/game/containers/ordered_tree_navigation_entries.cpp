#include "game/containers/ordered_tree_navigation.h"
#include "core/hook.h"

namespace nfs::containers {
void NFS_THISCALL OrderedTreeNavigationEntries::RotateLeft(
    OrderedTreeStorage* tree, OrderedTreeLinks* node) {
    OrderedTreeNavigation16::RotateLeft(tree, node);
}
void NFS_THISCALL OrderedTreeNavigationEntries::RotateRight(
    OrderedTreeStorage* tree, OrderedTreeLinks* node) {
    OrderedTreeNavigation16::RotateRight(tree, node);
}
void NFS_THISCALL OrderedTreeNavigationEntries::Next(OrderedTreeCursor16* cursor) {
    cursor->Next();
}
void NFS_THISCALL OrderedTreeNavigationEntries::Previous(OrderedTreeCursor16* cursor) {
    cursor->Previous();
}
}  // namespace nfs::containers

NFS_BIND_CODE(0x005e6720, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_DIAGNOSTIC_CODE(0x005e6720, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_BIND_CODE(0x00771a80, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_DIAGNOSTIC_CODE(0x00771a80, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_BIND_CODE(0x0041c570, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_DIAGNOSTIC_CODE(0x0041c570, nfs::containers::OrderedTreeNavigationEntries::RotateLeft);
NFS_BIND_CODE(0x005e6780, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_DIAGNOSTIC_CODE(0x005e6780, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_BIND_CODE(0x00771ae0, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_DIAGNOSTIC_CODE(0x00771ae0, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_BIND_CODE(0x0041c5d0, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_DIAGNOSTIC_CODE(0x0041c5d0, nfs::containers::OrderedTreeNavigationEntries::RotateRight);
NFS_BIND_CODE(0x005e6320, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_DIAGNOSTIC_CODE(0x005e6320, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_BIND_CODE(0x0076ba80, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_DIAGNOSTIC_CODE(0x0076ba80, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_BIND_CODE(0x0041c690, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_DIAGNOSTIC_CODE(0x0041c690, nfs::containers::OrderedTreeNavigationEntries::Next);
NFS_BIND_CODE(0x005e6ec0, nfs::containers::OrderedTreeNavigationEntries::Previous);
NFS_DIAGNOSTIC_CODE(0x005e6ec0, nfs::containers::OrderedTreeNavigationEntries::Previous);
NFS_BIND_CODE(0x00771f90, nfs::containers::OrderedTreeNavigationEntries::Previous);
NFS_DIAGNOSTIC_CODE(0x00771f90, nfs::containers::OrderedTreeNavigationEntries::Previous);
NFS_BIND_CODE(0x0041c8e0, nfs::containers::OrderedTreeNavigationEntries::Previous);
NFS_DIAGNOSTIC_CODE(0x0041c8e0, nfs::containers::OrderedTreeNavigationEntries::Previous);
