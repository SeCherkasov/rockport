#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------- intrusive list trio --
//
// A `List` is {head; tail; count;}; a `Node` is {next; prev;} -- both
// inferred from these three bodies alone, at 0x00821BA4 / 0x00821BED /
// 0x00821C0C, which push, pop and unlink through the same two structs.

// 0x00821BA4. Push `node` onto the front of `list`. If the list was empty,
// `node` becomes the tail too; otherwise the old head's `prev` is pointed
// back at `node`. The original leaves `list` itself in eax (never
// reassigned after the first load), so the answer is `list`.
void* ListPushFront_821ba4(void* list, void* node) {
    void* const old_head = At<void*>(list, 0x00);
    At<void*>(node, 0x04) = nullptr;
    At<void*>(node, 0x00) = old_head;
    if (old_head != nullptr) {
        At<void*>(old_head, 0x04) = node;
    } else {
        At<void*>(list, 0x04) = node;
    }
    At<unsigned>(list, 0x08) += 1u;
    At<void*>(list, 0x00) = node;
    return list;
}

// 0x00821BED. Pop the front of `list` and answer it (or null if the list
// was already empty). eax carries the popped node through every path --
// it is the original head, never reassigned once loaded.
void* ListPopFront_821bed(void* list) {
    void* const head = At<void*>(list, 0x00);
    if (head == nullptr) {
        return nullptr;
    }
    void* const next = At<void*>(head, 0x00);
    At<void*>(list, 0x00) = next;
    if (next != nullptr) {
        At<void*>(next, 0x04) = nullptr;
    } else {
        At<void*>(list, 0x04) = nullptr;
    }
    At<unsigned>(list, 0x08) -= 1u;
    return head;
}

}  // namespace nfs::sweep11

NFS_BIND_CODE(0x00821ba4, nfs::sweep11::ListPushFront_821ba4);
NFS_DIAGNOSTIC_CODE(0x00821ba4, nfs::sweep11::ListPushFront_821ba4);
NFS_BIND_CODE(0x00821bed, nfs::sweep11::ListPopFront_821bed);
NFS_DIAGNOSTIC_CODE(0x00821bed, nfs::sweep11::ListPopFront_821bed);
