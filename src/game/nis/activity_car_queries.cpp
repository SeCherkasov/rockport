#include "game/containers/ordered_tree_cursor.h"
#include "game/nis/nisactivity.h"

#include "core/original.h"


namespace nfs::nis {
namespace {
struct __attribute__((may_alias)) CarIdentity {
    unsigned unknown00;
    unsigned volatile identifier;
};
}

void* NISActivity::FindHeldCar(const volatile unsigned& key) {
    unsigned found;
    cars.Find(&found, &key);
    auto* const node = reinterpret_cast<NISCarNode*>(found);
    if (node == cars.head) return nullptr;
    return node->cell->held;
}

unsigned NISActivity::HasNoCarIdentity(void* const volatile& wantedWord) {
    NISCarNode* const initialHead = cars.head;
    void* node = initialHead->left;
    if (node == initialHead) return 1u;
    void* const wanted = wantedWord;
    do {
        void* const held = static_cast<NISCarNode*>(node)->cell->held;
        if (wanted != nullptr) {
            if (held != nullptr) {
                const unsigned heldIdentifier = static_cast<CarIdentity*>(held)->identifier;
                if (static_cast<CarIdentity*>(wanted)->identifier == heldIdentifier)
                    return 0u;
            }
        } else if (held == nullptr) {
            return 0u;
        }
        reinterpret_cast<::nfs::containers::OrderedTreeCursor*>(&node)->Next(
            ::nfs::containers::OrderedTreeNilByte::Byte15);
    } while (node != initialHead);
    return 1u;
}
}  // namespace nfs::nis
