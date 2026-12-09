#include "game/net/containers/filtered_list.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// RestartRoster, EA library unit 23.

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00836DE0. The roster asked for again from the start.
void RestartRoster_836de0(void* self) {
    if (self == nullptr ||
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return;
    }
    nfs::net::FilteredList::MarkHeavy(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)), 1);
    ::nfs::net::FilteredList::Refresh(
        static_cast<::nfs::net::FilteredList*>(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))));
    nfs::net::FilteredList::SetSort(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)), nullptr, nullptr, nullptr);
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00836de0, nfs::sweep17::RestartRoster_836de0);
NFS_DIAGNOSTIC_CODE(0x00836de0, nfs::sweep17::RestartRoster_836de0);
