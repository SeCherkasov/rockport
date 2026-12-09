#include "game/containers/ordered_tree_navigation.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// SetDifference, zGameplay.obj.

namespace nfs::race {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline void* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x005F6990, 159 bytes. std::set_difference over two sets of signed
// shorts (key at +0x0C of a tree node, `jle`/`jge` at 0x005F69B9 and
// 0x005F69E4) into an insert iterator {container, where}: a key only in
// the first range is inserted at the hint (0x005F2DE0), the hint takes the
// new node and is stepped (0x005E6320); equal keys step both ranges. What
// is left of the first range goes through the copy 0x005F46C0, whose
// answer lands in the caller's slot `out`. cdecl, `ret`; the struct comes
// back through the hidden first argument.
struct InsertCursor_5f6990 {
    void* container;
    void* where;
};

InsertCursor_5f6990* SetDifference_5f6990(InsertCursor_5f6990* out,
                                          void* first1, void* last1,
                                          void* first2, void* last2,
                                          void* container, void* where) {
    using InsertFn = void** NFS_THISCALL(void* set, void** result,
                                         void* hint, const void* value);
    using CopyFn = InsertCursor_5f6990*(InsertCursor_5f6990* out,
                                        void* first, void* last,
                                        void* container, void* where);

    if (first1 != last1) {
        while (first2 != last2) {
            const short mine = At<short>(first1, 0xc);
            const short theirs = At<short>(first2, 0xc);
            if (theirs > mine) {
                void* placed = nullptr;
                where = *::nfs::CodeAt<InsertFn>(0x005f2de0u)(
                    container, &placed, where, Byte(first1, 0xc));
                reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&where)->Next();
                reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&first1)->Next();
            } else if (theirs < mine) {
                reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&first2)->Next();
            } else {
                reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&first1)->Next();
                reinterpret_cast<::nfs::containers::OrderedTreeCursor16*>(&first2)->Next();
            }
            if (first1 == last1) {
                break;
            }
        }
    }
    return ::nfs::CodeAt<CopyFn>(0x005f46c0u)(out, first1, last1, container,
                                              where);
}

}  // namespace nfs::race

NFS_BIND_CODE(0x005f6990, nfs::race::SetDifference_5f6990);
NFS_DIAGNOSTIC_CODE(0x005f6990, nfs::race::SetDifference_5f6990);
