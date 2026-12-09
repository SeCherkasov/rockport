#include "game/string/byte_string.h"
#include "game/net/containers/filtered_list.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/preserve.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

namespace detail {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace detail

// 0x00847B60. One field, 0x8CC deep. Plain ret, cdecl.
void* FieldAt8cc_847b60(const void* object) {
    return detail::At<void*>(object, 0x8cc);
}

// 0x0083E3B0. Element `index` of the array a container keeps at +0x40, whose
// count is at +0x18, dereferenced once more. Every rejection -- null
// container, negative index, index past the count -- answers null. Plain
// ret, cdecl.
void* FilteredList::ValueAt(const FilteredList* list, int index) {
    if (list == nullptr || index < 0 || index >= static_cast<int>(list->totalCount)) {
        return nullptr;
    }
    return list->index[index]->value;
}


}  // namespace nfs::net

NFS_BIND_CODE(0x00847b60, nfs::net::FieldAt8cc_847b60);
NFS_DIAGNOSTIC_CODE(0x00847b60, nfs::net::FieldAt8cc_847b60);
NFS_BIND_CODE(0x0083e3b0, nfs::net::FilteredList::ValueAt);
NFS_DIAGNOSTIC_CODE(0x0083e3b0, nfs::net::FilteredList::ValueAt);
NFS_BIND_CODE(0x0083a630, nfs::str::bytes::CopyTerminated);
NFS_DIAGNOSTIC_CODE(0x0083a630, nfs::str::bytes::CopyTerminated);
