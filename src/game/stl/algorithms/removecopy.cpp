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
// 0x00708F50  184 bytes. remove_copy over the intrusive list: everything whose
// value is not the one the last argument points at is written forward over the
// destination run, and where the destination stopped is the answer.
ListNode** RemoveCopy_708f50(ListNode** out, ListNode* first, ListNode* last,
                             ListNode* dest, void** skip) {
    if (first == last) {
        *out = dest;
        return out;
    }

    for (; first != last; first = first->next) {
        void* const value = first->value;
        if (value != *skip) {
            ListNode* const at = dest;
            dest = dest->next;
            at->value = value;
        }
    }
    *out = dest;
    return out;
}

}  // namespace nfs::sweep28

NFS_BIND_CODE(0x00708f50, nfs::sweep28::RemoveCopy_708f50);
NFS_DIAGNOSTIC_CODE(0x00708f50, nfs::sweep28::RemoveCopy_708f50);
NFS_BIND_CODE(0x0067af40, nfs::sweep28::RemoveCopy_708f50);
NFS_DIAGNOSTIC_CODE(0x0067af40, nfs::sweep28::RemoveCopy_708f50);
