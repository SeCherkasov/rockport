#include "core/hook.h"

#include "game/stl/legacy/nodetraits.h"
#include "game/stl/original_data/objects.h"

// The red-black tree, instantiated again for every map in the game that has no
// type of its own yet.
//
// Not a line of these is transcribed here. They are the template in
// game/stl/trees/tree.h, given the traits the disassembly names for each map: how
// wide the value is, how it is aligned, and whether the nodes carry the "STL"
// tag.
//
// What licenses that is not the shape alone. Each family below was grouped by
// normalised instruction signature, and every one of those groups already
// contains an address that was transcribed and verified by hand — erase holds
// 0x006631E0 and 0x00663570, _Insert holds 0x00661E60, 0x00662010 and
// 0x004598B0, erase(first, last) holds 0x00663A80 and 0x00663B40, and insert()
// holds 0x00663120, 0x006634B0 and 0x00459DC0. Those are the attribute
// database's own maps; they are registered against this same template in
// attrib/cache.cpp and attrib/tree.cpp, and the game has been run with them.
// So the question for every address below is not whether the template is
// right, but whether this is the same function over a different value type,
// and the signature answers that.
//
// Where the value type is derived rather than read: the width comes from the
// node size each _Buynode allocates, and it is checked twice — against the
// offset of the colour byte, and against the overflow limit _Insert compares
// the size to, which is 0xFFFFFFFF / sizeof(value) - 1 and so pins the width
// exactly. game/stl/legacy/nodetraits.h carries both checks as static_asserts.
//
// 0x004358B0 is the same function again over the two-byte value: instruction
// for instruction it is 0x005EF860, and the only numbers that differ are the
// scope table its exception frame names and the addresses of the three
// rebalance helpers, which the linker gave every translation unit its own copy
// of.
//
// Four _Insert instantiations are left out of this list — 0x005F79D0,
// 0x005F9000, 0x0061F200 and 0x006E3050 — and they are not left out of the
// module. Their _Buynode does not copy the value with a move: it copies the
// first dword and calls a copy constructor for the rest, under an exception
// frame, and a value with a non-trivial copy is not one this template can
// stand in for. What separates them is _Buynode and nothing else, so they live
// in stl/treecopyvalue.cpp with a _Buynode of their own and the same
// rebalancing. The four maps that use them keep their hand-written
// erase(first, last) and insert() in stl/treeops.cpp.

// erase(iterator): one node out, then the rebalance.
//
// The last two are the same function over a value that owns a vector; see
// Node24Vector in game/stl/legacy/nodetraits.h for what that adds and why the node is
// the same width as Node24's.
NFS_BIND_CODE(0x005f0980, nfs::stl::Erase<nfs::stl::Node24Vector>);
NFS_DIAGNOSTIC_CODE(0x005f0980, nfs::stl::Erase<nfs::stl::Node24Vector>);
NFS_BIND_CODE(0x00616de0, nfs::stl::Erase<nfs::stl::Node24Vector>);
NFS_DIAGNOSTIC_CODE(0x00616de0, nfs::stl::Erase<nfs::stl::Node24Vector>);
NFS_BIND_CODE(0x00434910, nfs::stl::Erase<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x00434910, nfs::stl::Erase<nfs::stl::Node10>);
NFS_BIND_CODE(0x0050a9a0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050a9a0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050ac60, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050ac60, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x005a9c70, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005a9c70, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005a9f40, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005a9f40, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aa210, nfs::stl::Erase<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005aa210, nfs::stl::Erase<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005f0430, nfs::stl::Erase<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005f0430, nfs::stl::Erase<nfs::stl::Node24>);
NFS_BIND_CODE(0x005f1190, nfs::stl::Erase<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x005f1190, nfs::stl::Erase<nfs::stl::Node10>);
NFS_BIND_CODE(0x005f1b10, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f1b10, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f1dd0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f1dd0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x00617360, nfs::stl::Erase<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x00617360, nfs::stl::Erase<nfs::stl::Node1c>);
NFS_BIND_CODE(0x006197b0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006197b0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x00645fb0, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00645fb0, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00662e60, nfs::stl::Erase<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x00662e60, nfs::stl::Erase<nfs::stl::Node30>);
NFS_BIND_CODE(0x006821e0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006821e0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x006824a0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006824a0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x00682ab0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00682ab0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x006bb050, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006bb050, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x006fb250, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006fb250, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0072ff30, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0072ff30, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0075dc50, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0075dc50, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077ee30, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077ee30, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077f0f0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077f0f0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077f3b0, nfs::stl::Erase<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x0077f3b0, nfs::stl::Erase<nfs::stl::Node10>);
NFS_BIND_CODE(0x0077fef0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077fef0, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x00780330, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00780330, nfs::stl::Erase<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00780600, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00780600, nfs::stl::Erase<nfs::stl::Node18>);
NFS_BIND_CODE(0x0079a720, nfs::stl::Erase<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0079a720, nfs::stl::Erase<nfs::stl::Node18>);

// _Insert: the node is built, hung on, then the rebalance.
NFS_BIND_CODE(0x004358b0, nfs::stl::Insert<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x004358b0, nfs::stl::Insert<nfs::stl::Node10>);
NFS_BIND_CODE(0x0050a640, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050a640, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050a7f0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050a7f0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x005aa4e0, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aa4e0, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aa690, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aa690, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aa840, nfs::stl::Insert<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005aa840, nfs::stl::Insert<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005ef860, nfs::stl::Insert<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x005ef860, nfs::stl::Insert<nfs::stl::Node10>);
NFS_BIND_CODE(0x005efa80, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005efa80, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x005efc30, nfs::stl::Insert<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005efc30, nfs::stl::Insert<nfs::stl::Node24>);
NFS_BIND_CODE(0x005efde0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005efde0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x006168c0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006168c0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x00616b90, nfs::stl::Insert<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x00616b90, nfs::stl::Insert<nfs::stl::Node1c>);
NFS_BIND_CODE(0x00646280, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00646280, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x006621c0, nfs::stl::Insert<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x006621c0, nfs::stl::Insert<nfs::stl::Node30>);
NFS_BIND_CODE(0x00681870, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00681870, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x00681a20, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00681a20, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x00681c70, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00681c70, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x006ba330, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006ba330, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x006fa770, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006fa770, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0072f230, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0072f230, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0075c9c0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0075c9c0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077d6d0, nfs::stl::Insert<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x0077d6d0, nfs::stl::Insert<nfs::stl::Node10>);
NFS_BIND_CODE(0x0077d880, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x0077d880, nfs::stl::Insert<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x0077e250, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077e250, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077e540, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077e540, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077e6f0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077e6f0, nfs::stl::Insert<nfs::stl::Node18>);
NFS_BIND_CODE(0x0079ae70, nfs::stl::Insert<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0079ae70, nfs::stl::Insert<nfs::stl::Node18>);

// erase(first, last): the whole-tree case throws the tree away without
// rebalancing; anything narrower goes node by node.
NFS_BIND_CODE(0x00436150, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x00436150, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_BIND_CODE(0x0050b260, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b260, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050b3e0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b3e0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x005aa9f0, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aa9f0, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aaab0, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aaab0, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aab70, nfs::stl::EraseRange<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005aab70, nfs::stl::EraseRange<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005f2780, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f2780, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f2900, nfs::stl::EraseRange<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005f2900, nfs::stl::EraseRange<nfs::stl::Node24>);
NFS_BIND_CODE(0x005f2a80, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f2a80, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f2cd0, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x005f2cd0, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_BIND_CODE(0x00619ef0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00619ef0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x0061a160, nfs::stl::EraseRange<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x0061a160, nfs::stl::EraseRange<nfs::stl::Node1c>);
NFS_BIND_CODE(0x00646b20, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00646b20, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x006639c0, nfs::stl::EraseRange<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x006639c0, nfs::stl::EraseRange<nfs::stl::Node30>);
NFS_BIND_CODE(0x00683110, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683110, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00683290, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683290, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00683410, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683410, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x006bb410, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006bb410, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x007302b0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007302b0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x0075e100, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0075e100, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00780f20, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00780f20, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00780fe0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00780fe0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00781160, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00781160, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x00781220, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x00781220, nfs::stl::EraseRange<nfs::stl::Node10>);
NFS_BIND_CODE(0x00781330, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00781330, nfs::stl::EraseRange<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x007814b0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007814b0, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_BIND_CODE(0x0079b020, nfs::stl::EraseRange<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0079b020, nfs::stl::EraseRange<nfs::stl::Node18>);

// insert(value): the descent, and the node only if the key is new.
NFS_BIND_CODE(0x0050b1a0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b1a0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050b320, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b320, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x005aae30, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aae30, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aaef0, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005aaef0, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005aafb0, nfs::stl::TreeInsertUnique<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005aafb0, nfs::stl::TreeInsertUnique<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005f26c0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f26c0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f2840, nfs::stl::TreeInsertUnique<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005f2840, nfs::stl::TreeInsertUnique<nfs::stl::Node24>);
NFS_BIND_CODE(0x005f29c0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f29c0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x00619e30, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00619e30, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x0061a0a0, nfs::stl::TreeInsertUnique<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x0061a0a0, nfs::stl::TreeInsertUnique<nfs::stl::Node1c>);
NFS_BIND_CODE(0x00646ca0, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00646ca0, nfs::stl::TreeInsertUnique<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00663900, nfs::stl::TreeInsertUnique<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x00663900, nfs::stl::TreeInsertUnique<nfs::stl::Node30>);
NFS_BIND_CODE(0x00683050, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683050, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x006831d0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006831d0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x006bb350, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006bb350, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x006fb730, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006fb730, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x007301f0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007301f0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x0075db90, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0075db90, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x00780e60, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00780e60, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x007810a0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007810a0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x007813f0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007813f0, nfs::stl::TreeInsertUnique<nfs::stl::Node18>);
NFS_BIND_CODE(0x007801b0, nfs::stl::TreeInsertUnique<nfs::stl::Node10>);
NFS_DIAGNOSTIC_CODE(0x007801b0, nfs::stl::TreeInsertUnique<nfs::stl::Node10>);

// The same insert where the key is not a plain unsigned word. 0x007801B0
// above is the two-byte key and still unsigned (`setb`); these two are not.
// 0x0079B680 orders its dword key as a signed number -- `setl` and `jge`
// where its neighbours have `setb` and `jae` -- and 0x00780270 has a value of
// two words whose second one leads. Both call the very _Insert their
// unsigned neighbours call, 0x0079AE70 and 0x0077D880, which is why the
// traits stay Node18 and Node18Stl and only the comparison is handed in.
NFS_BIND_CODE(0x0079b680, nfs::stl::TreeInsertUniqueBy<nfs::stl::Node18,
                                                     nfs::stl::SignedKey>);
NFS_DIAGNOSTIC_CODE(0x0079b680, nfs::stl::TreeInsertUniqueBy<nfs::stl::Node18,
                                                     nfs::stl::SignedKey>);
NFS_BIND_CODE(0x00780270, nfs::stl::TreeInsertUniqueBy<nfs::stl::Node18Stl,
                                                     nfs::stl::PairKey>);
NFS_DIAGNOSTIC_CODE(0x00780270, nfs::stl::TreeInsertUniqueBy<nfs::stl::Node18Stl,
                                                     nfs::stl::PairKey>);

// _Tidy: the destructor's body — the range, then the sentinel itself.
NFS_BIND_CODE(0x005ab170, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab170, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab1b0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab1b0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab1f0, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab1f0, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005ab280, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab280, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab2c0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab2c0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab300, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab300, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x005ab390, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab390, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab3d0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab3d0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x005ab410, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_DIAGNOSTIC_CODE(0x005ab410, nfs::stl::Tidy<nfs::stl::Node14Stl>);
NFS_BIND_CODE(0x00646be0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00646be0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x006475c0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x006475c0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00782780, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00782780, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x007835a0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x007835a0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00784b60, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00784b60, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00784ba0, nfs::stl::Tidy<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x00784ba0, nfs::stl::Tidy<nfs::stl::Node18Stl>);

// insert(iterator, value): the hint form. The two instantiations at
// 0x005F8AC0 and 0x0061F9D0 are left out — their _Insert is one of the four
// with a copy constructor in it.
NFS_BIND_CODE(0x0050b820, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b820, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x0050b9d0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0050b9d0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f34f0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f34f0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x005f36a0, nfs::stl::InsertHint<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005f36a0, nfs::stl::InsertHint<nfs::stl::Node24>);
NFS_BIND_CODE(0x005f3850, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005f3850, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x0061c810, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0061c810, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x0061ca30, nfs::stl::InsertHint<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x0061ca30, nfs::stl::InsertHint<nfs::stl::Node1c>);
NFS_BIND_CODE(0x006476e0, nfs::stl::InsertHint<nfs::stl::Node18Stl>);
NFS_DIAGNOSTIC_CODE(0x006476e0, nfs::stl::InsertHint<nfs::stl::Node18Stl>);
NFS_BIND_CODE(0x00664e50, nfs::stl::InsertHint<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x00664e50, nfs::stl::InsertHint<nfs::stl::Node30>);
NFS_BIND_CODE(0x00683770, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683770, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x00683920, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00683920, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x006bb5c0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006bb5c0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x00730a30, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00730a30, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x00782330, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00782330, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x00782520, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00782520, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_BIND_CODE(0x007827c0, nfs::stl::InsertHint<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x007827c0, nfs::stl::InsertHint<nfs::stl::Node18>);

// find(key). The tree is descended keeping the last node it went left
// from, and that node answers only if the key is not less than it.
NFS_BIND_CODE(0x005081f0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005081f0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x00508260, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00508260, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0059c330, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0059c330, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0059c3a0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0059c3a0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0059c410, nfs::stl::Find<nfs::stl::Node14>);
NFS_DIAGNOSTIC_CODE(0x0059c410, nfs::stl::Find<nfs::stl::Node14>);
NFS_BIND_CODE(0x005ec3b0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005ec3b0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x005ec420, nfs::stl::Find<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005ec420, nfs::stl::Find<nfs::stl::Node24>);
NFS_BIND_CODE(0x005ec490, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x005ec490, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x005ec5b0, nfs::stl::Find<nfs::stl::Node24>);
NFS_DIAGNOSTIC_CODE(0x005ec5b0, nfs::stl::Find<nfs::stl::Node24>);
NFS_BIND_CODE(0x00612ab0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00612ab0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x00612bb0, nfs::stl::Find<nfs::stl::Node1c>);
NFS_DIAGNOSTIC_CODE(0x00612bb0, nfs::stl::Find<nfs::stl::Node1c>);
NFS_BIND_CODE(0x00643600, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00643600, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0065eb90, nfs::stl::Find<nfs::stl::Node30>);
NFS_DIAGNOSTIC_CODE(0x0065eb90, nfs::stl::Find<nfs::stl::Node30>);
NFS_BIND_CODE(0x0067d200, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0067d200, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0067d270, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0067d270, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0067d350, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0067d350, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0067d3c0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0067d3c0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x006b4df0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006b4df0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x006b4e60, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x006b4e60, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x006e19d0, nfs::stl::Find<nfs::stl::Node28>);
NFS_DIAGNOSTIC_CODE(0x006e19d0, nfs::stl::Find<nfs::stl::Node28>);
NFS_BIND_CODE(0x0072e480, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0072e480, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077c500, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077c500, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x0077c5b0, nfs::stl::Find<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x0077c5b0, nfs::stl::Find<nfs::stl::Node18>);
NFS_BIND_CODE(0x00794e70, nfs::stl::FindSigned<nfs::stl::Node18>);
NFS_DIAGNOSTIC_CODE(0x00794e70, nfs::stl::FindSigned<nfs::stl::Node18>);
