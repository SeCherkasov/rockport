#include "game/containers/intrusive_list_disposal.h"

#include "core/hook.h"
#include "game/frontend/garage/selectable_part_record.h"

namespace nfs::containers {
namespace {
using DeletingDestructor = void* NFS_THISCALL(void*, unsigned);

// Only the vtable and hook prefix are borrowed; the destructor owns allocation.
struct __attribute__((may_alias)) DeletingObjectPrefix {
    DeletingDestructor** table;
    RingLinks links;
};
static_assert(offsetof(DeletingObjectPrefix, links) == 4);
}  // namespace

RingLinks* __attribute__((force_align_arg_pointer)) IntrusiveObjectList::Clear() {
    auto* const sentinel = static_cast<volatile RingLinks*>(&head);
    auto* node = static_cast<RingLinks*>(sentinel->next);
    while (node != &head) {
        auto* const links = static_cast<volatile RingLinks*>(node);
        auto* const next = static_cast<RingLinks*>(links->next);
        auto* const previous = static_cast<RingLinks*>(links->previous);
        static_cast<volatile RingLinks*>(previous)->next = next;
        static_cast<volatile RingLinks*>(next)->previous = previous;
        auto* const object = reinterpret_cast<DeletingObjectPrefix*>(
            reinterpret_cast<unsigned>(node) - 4u);
        if (object != nullptr) {
            auto* const table = static_cast<volatile DeletingObjectPrefix*>(object)->table;
            static_cast<DeletingDestructor* const volatile*>(table)[0](object, 1u);
        }
        node = static_cast<RingLinks*>(sentinel->next);
    }
    return node;
}

template <unsigned Identity>
RingLinks* NFS_THISCALL __attribute__((force_align_arg_pointer, no_icf,
                                    optimize("no-optimize-sibling-calls")))
ClearIntrusiveObjects(IntrusiveObjectList* list) {
    return list->Clear();
}

}  // namespace nfs::containers

namespace nfs::frontend {
SelectablePartLink* NFS_THISCALL __attribute__((force_align_arg_pointer,
                                             optimize("no-optimize-sibling-calls")))
ClearSelectableParts(SelectablePartList* list) {
    return list->Clear();
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00527A30, nfs::containers::ClearIntrusiveObjects<0x00527A30>);
NFS_DIAGNOSTIC_CODE(0x00527A30, nfs::containers::ClearIntrusiveObjects<0x00527A30>);
NFS_BIND_CODE(0x00527A60, nfs::containers::ClearIntrusiveObjects<0x00527A60>);
NFS_DIAGNOSTIC_CODE(0x00527A60, nfs::containers::ClearIntrusiveObjects<0x00527A60>);
NFS_BIND_CODE(0x00527A90, nfs::containers::ClearIntrusiveObjects<0x00527A90>);
NFS_DIAGNOSTIC_CODE(0x00527A90, nfs::containers::ClearIntrusiveObjects<0x00527A90>);
NFS_BIND_CODE(0x00527AC0, nfs::containers::ClearIntrusiveObjects<0x00527AC0>);
NFS_DIAGNOSTIC_CODE(0x00527AC0, nfs::containers::ClearIntrusiveObjects<0x00527AC0>);
NFS_BIND_CODE(0x00527AF0, nfs::containers::ClearIntrusiveObjects<0x00527AF0>);
NFS_DIAGNOSTIC_CODE(0x00527AF0, nfs::containers::ClearIntrusiveObjects<0x00527AF0>);
NFS_BIND_CODE(0x00527B20, nfs::containers::ClearIntrusiveObjects<0x00527B20>);
NFS_DIAGNOSTIC_CODE(0x00527B20, nfs::containers::ClearIntrusiveObjects<0x00527B20>);
NFS_BIND_CODE(0x00527B50, nfs::containers::ClearIntrusiveObjects<0x00527B50>);
NFS_DIAGNOSTIC_CODE(0x00527B50, nfs::containers::ClearIntrusiveObjects<0x00527B50>);
NFS_BIND_CODE(0x00527B80, nfs::containers::ClearIntrusiveObjects<0x00527B80>);
NFS_DIAGNOSTIC_CODE(0x00527B80, nfs::containers::ClearIntrusiveObjects<0x00527B80>);
NFS_BIND_CODE(0x00527BB0, nfs::containers::ClearIntrusiveObjects<0x00527BB0>);
NFS_DIAGNOSTIC_CODE(0x00527BB0, nfs::containers::ClearIntrusiveObjects<0x00527BB0>);
NFS_BIND_CODE(0x00527BE0, nfs::containers::ClearIntrusiveObjects<0x00527BE0>);
NFS_DIAGNOSTIC_CODE(0x00527BE0, nfs::containers::ClearIntrusiveObjects<0x00527BE0>);
NFS_BIND_CODE(0x00527C10, nfs::containers::ClearIntrusiveObjects<0x00527C10>);
NFS_DIAGNOSTIC_CODE(0x00527C10, nfs::containers::ClearIntrusiveObjects<0x00527C10>);
NFS_BIND_CODE(0x005280D0, nfs::containers::ClearIntrusiveObjects<0x005280D0>);
NFS_DIAGNOSTIC_CODE(0x005280D0, nfs::containers::ClearIntrusiveObjects<0x005280D0>);
NFS_BIND_CODE(0x0058AF50, nfs::containers::ClearIntrusiveObjects<0x0058AF50>);
NFS_DIAGNOSTIC_CODE(0x0058AF50, nfs::containers::ClearIntrusiveObjects<0x0058AF50>);
NFS_BIND_CODE(0x0058AF80, nfs::containers::ClearIntrusiveObjects<0x0058AF80>);
NFS_DIAGNOSTIC_CODE(0x0058AF80, nfs::containers::ClearIntrusiveObjects<0x0058AF80>);
NFS_BIND_CODE(0x0058B090, nfs::containers::ClearIntrusiveObjects<0x0058B090>);
NFS_DIAGNOSTIC_CODE(0x0058B090, nfs::containers::ClearIntrusiveObjects<0x0058B090>);
NFS_BIND_CODE(0x0074C8C0, nfs::containers::ClearIntrusiveObjects<0x0074C8C0>);
NFS_DIAGNOSTIC_CODE(0x0074C8C0, nfs::containers::ClearIntrusiveObjects<0x0074C8C0>);
NFS_BIND_CODE(0x00771210, nfs::containers::ClearIntrusiveObjects<0x00771210>);
NFS_DIAGNOSTIC_CODE(0x00771210, nfs::containers::ClearIntrusiveObjects<0x00771210>);
NFS_BIND_CODE(0x00771240, nfs::containers::ClearIntrusiveObjects<0x00771240>);
NFS_DIAGNOSTIC_CODE(0x00771240, nfs::containers::ClearIntrusiveObjects<0x00771240>);
NFS_BIND_CODE(0x007B3F00, nfs::frontend::ClearSelectableParts);
NFS_DIAGNOSTIC_CODE(0x007B3F00, nfs::frontend::ClearSelectableParts);
NFS_BIND_CODE(0x007B3F30, nfs::containers::ClearIntrusiveObjects<0x007B3F30>);
NFS_DIAGNOSTIC_CODE(0x007B3F30, nfs::containers::ClearIntrusiveObjects<0x007B3F30>);
NFS_BIND_CODE(0x007B3F60, nfs::containers::ClearIntrusiveObjects<0x007B3F60>);
NFS_DIAGNOSTIC_CODE(0x007B3F60, nfs::containers::ClearIntrusiveObjects<0x007B3F60>);
NFS_BIND_CODE(0x007B3F90, nfs::containers::ClearIntrusiveObjects<0x007B3F90>);
NFS_DIAGNOSTIC_CODE(0x007B3F90, nfs::containers::ClearIntrusiveObjects<0x007B3F90>);
NFS_BIND_CODE(0x007B3FC0, nfs::containers::ClearIntrusiveObjects<0x007B3FC0>);
NFS_DIAGNOSTIC_CODE(0x007B3FC0, nfs::containers::ClearIntrusiveObjects<0x007B3FC0>);
NFS_BIND_CODE(0x007B3FF0, nfs::containers::ClearIntrusiveObjects<0x007B3FF0>);
NFS_DIAGNOSTIC_CODE(0x007B3FF0, nfs::containers::ClearIntrusiveObjects<0x007B3FF0>);
NFS_BIND_CODE(0x0044C0D0, nfs::containers::ClearIntrusiveObjects<0x0044C0D0>);
NFS_DIAGNOSTIC_CODE(0x0044C0D0, nfs::containers::ClearIntrusiveObjects<0x0044C0D0>);
NFS_BIND_CODE(0x0044C180, nfs::containers::ClearIntrusiveObjects<0x0044C180>);
NFS_DIAGNOSTIC_CODE(0x0044C180, nfs::containers::ClearIntrusiveObjects<0x0044C180>);
NFS_BIND_CODE(0x0044C230, nfs::containers::ClearIntrusiveObjects<0x0044C230>);
NFS_DIAGNOSTIC_CODE(0x0044C230, nfs::containers::ClearIntrusiveObjects<0x0044C230>);
