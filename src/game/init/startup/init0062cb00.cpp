#include "game/containers/ordered_tree_cursor.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Event MakeEvent callbacks and event destructors of zMain.

namespace nfs::init {
// 0x00643880, 52 bytes. for_each over a tree range: bumps the counter
// behind the third argument once per node from `first` to `last`, the
// iterator being the first argument's own slot stepped by 0x00629990.
// Nobody reads the answer (0x00647635). Cdecl, three words, bare `ret`.
void CountNodes_643880(void* first, void* last, unsigned* counter) {
    void* iterator = first;
    while (iterator != last) {
        ++*counter;
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&iterator)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    }
}

}  // namespace nfs::init
NFS_BIND_CODE(0x00643880, nfs::init::CountNodes_643880);
NFS_DIAGNOSTIC_CODE(0x00643880, nfs::init::CountNodes_643880);
