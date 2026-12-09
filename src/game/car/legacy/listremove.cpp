#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/audiomem.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/legacy/memory.h"
#include "game/string/string.h"

namespace nfs::sweep28 {

// A node of the intrusive list: next, prev, and the value the searches match.
struct ListNode {
    ListNode* next;
    ListNode* prev;
    void* value;
};

// ---------------------------------------------------------------------------
// 0x0070B5E0  73 bytes. The first node in [first, last) whose value is the one
// the last argument points at, and then the remove_copy that closes the gap
// over it. Nothing found means the answer is `last`.
//
// 0x0067DD40 is the same body against the other copy of the remove_copy, and
// that copy is registered to the same implementation as this one's.
template <unsigned RemoveCopyAt>
ListNode** ListRemove(ListNode** out, ListNode* first, ListNode* last,
                      void** value) {
    if (first == last) {
        *out = first;
        return out;
    }

    const void* const wanted = *value;
    while (first->value != wanted) {
        first = first->next;
        if (first == last) {
            *out = first;
            return out;
        }
    }

    if (first == last) {
        *out = first;
        return out;
    }

    ::nfs::CodeAt<ListNode**(ListNode**, ListNode*, ListNode*, ListNode*,
                             void**)>(RemoveCopyAt)(
        out, first->next, last, first, value);
    return out;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x0067dd40, nfs::sweep28::ListRemove<0x0067af40u>);
NFS_DIAGNOSTIC_CODE(0x0067dd40, nfs::sweep28::ListRemove<0x0067af40u>);
