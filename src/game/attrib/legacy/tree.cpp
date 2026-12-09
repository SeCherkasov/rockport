#include "game/attrib/database/database.h"

#include "core/hook.h"
#include "game/stl/trees/tree.h"

// The map of value types: which addresses in speed.exe belong to which part
// of the tree template.
//
// The map is built once, by the database constructor, out of the type table of
// the attribute file. Nothing erases from it and nothing else inserts into it,
// so what is registered here is the whole of the tree's mutating half plus the
// one lookup — ten functions, all of them this instantiation's own copy of
// code that src/game/stl/trees/tree.h writes once.
//
// The traits are in database.h, next to the node layout they belong to: nodes
// come from the small-block pool with the "STL" tag, and an overflow reports
// and traps rather than throwing.
//
// These ten were transcribed by hand first and checked against the original
// instruction by instruction; the template was then made out of them and the
// build compared against that one. Six of the ten came out identical. The four
// that did not are worth naming, because none of them is a change of meaning:
//
//   Insert lost sixteen instructions. The hand-written version reached the
//   colour byte through a char pointer, which may alias anything, so GCC had
//   to reload current->parent after every recolouring; as a struct field it
//   provably does not alias the links, and the reloads went. The one place
//   where the reload was not redundant — after a rotation — still works from
//   the rotation's own results, as it did before.
//
//   TreeInsertUnique gained two stores of zero to a slot of its own frame:
//   the iterator it hands to Insert, which Insert overwrites immediately.
//
//   Construct and Init lost the null test and three zero-writes from their
//   inlined copy of the sentinel allocation, because Init assigns all three
//   links two instructions later. The standalone BuynodeHead, which is what
//   0x0045B160 actually replaces, still has both.

namespace nfs::attrib {
using MapTree = stl::Tree<ValueType>;
}  // namespace nfs::attrib

// The tree proper.
NFS_BIND_CODE(0x00455370, nfs::stl::Buynode<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00455370, nfs::stl::Buynode<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x004552b0, nfs::stl::Lrotate<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x004552b0, nfs::stl::Lrotate<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x00455310, nfs::stl::Rrotate<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00455310, nfs::stl::Rrotate<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x00455440, nfs::stl::Dec<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00455440, nfs::stl::Dec<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x004598b0, nfs::stl::Insert<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x004598b0, nfs::stl::Insert<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x00459dc0, nfs::stl::TreeInsertUnique<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00459dc0, nfs::stl::TreeInsertUnique<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x00456f40, nfs::stl::Find<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00456f40, nfs::stl::Find<nfs::attrib::MapTraits>);

// The empty tree. MSVC instantiated std::map once here — there is only one map
// of value types — so unlike the list below it there are no folded twins.
NFS_BIND_CODE(0x0045b120, nfs::stl::Construct<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b120, nfs::stl::Construct<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b130, nfs::stl::Init<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b130, nfs::stl::Init<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b160, nfs::stl::BuynodeHead<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b160, nfs::stl::BuynodeHead<nfs::attrib::MapTraits>);

// Удаление. Карта типов базы разрушается только вместе с самим объектом базы:
// _Tidy зовётся из Attrib_DatabaseObject_Dtor (0x0045BDEC), а не через atexit,
// как у двух кэшей.
//
// _Min у этой инстанциации нет — MSVC развернул его прямо в теле erase и
// оставил вызовом только _Max. Наш шаблон зовёт оба; какой из них GCC
// развернёт, значения не имеет, потому что подменяется только адрес _Max.
NFS_BIND_CODE(0x00453260, nfs::stl::Max<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x00453260, nfs::stl::Max<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b960, nfs::stl::Inc<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b960, nfs::stl::Inc<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b9f0, nfs::stl::EraseSubtree<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b9f0, nfs::stl::EraseSubtree<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b9c0, nfs::stl::ClearAll<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b9c0, nfs::stl::ClearAll<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045ba40, nfs::stl::Erase<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045ba40, nfs::stl::Erase<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b900, nfs::stl::EraseRange<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b900, nfs::stl::EraseRange<nfs::attrib::MapTraits>);
NFS_BIND_CODE(0x0045b8c0, nfs::stl::Tidy<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b8c0, nfs::stl::Tidy<nfs::attrib::MapTraits>);

// A bare-jmp thunk onto the instantiation above: same body, new address.
NFS_BIND_CODE(0x0045b8b0, nfs::stl::Tidy<nfs::attrib::MapTraits>);
NFS_DIAGNOSTIC_CODE(0x0045b8b0, nfs::stl::Tidy<nfs::attrib::MapTraits>);

// --iterator, spelled as a member that answers with the iterator itself. The
// step is the template's own; the linker kept two copies of the wrapper around
// it and folded neither, and the bytes of the two differ only in the relative
// operand of the call, which is why `make twins` does not see them as one.
namespace nfs::attrib {
stl::NodeOf<MapTraits>** NFS_THISCALL MapIterDec(stl::NodeOf<MapTraits>** iter) {
    stl::Dec<MapTraits>(iter);
    return iter;
}
}  // namespace nfs::attrib

NFS_BIND_CODE(0x00456650, nfs::attrib::MapIterDec);
NFS_DIAGNOSTIC_CODE(0x00456650, nfs::attrib::MapIterDec);
NFS_BIND_CODE(0x00456fc0, nfs::attrib::MapIterDec);
NFS_DIAGNOSTIC_CODE(0x00456fc0, nfs::attrib::MapIterDec);
