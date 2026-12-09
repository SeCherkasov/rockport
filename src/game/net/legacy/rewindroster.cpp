#include "game/net/containers/filtered_list.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// RewindRoster, EA library unit 23.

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

// 0x008377B0. The roster asked for again, this time with the session named as
// the receiver and its +0x40 handed along.
int RewindRoster_8377b0(void* self) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return 0;
    }
    nfs::net::FilteredList::SetSort(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)),
        self, nullptr,
        reinterpret_cast<nfs::net::FilteredList::ValueCompare*>(At<unsigned>(self, 0x40)));
    nfs::net::FilteredList::MarkHeavy(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)), 1);
    ::nfs::net::FilteredList::Refresh(
        static_cast<::nfs::net::FilteredList*>(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))));
    return 0;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x008377b0, nfs::sweep17::RewindRoster_8377b0);
NFS_DIAGNOSTIC_CODE(0x008377b0, nfs::sweep17::RewindRoster_8377b0);
