#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/request_completion_session.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep17 {
int CountEntriesWithFlags_837bf0(void* self, unsigned mask);
}  // namespace nfs::sweep17



// PickAny, EA library unit 23.

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using CountFn = int(void*, unsigned);                             // 0x00837BF0

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x008389D0. The first roster entry that is neither busy nor already chosen,
// handed to 0x00837D10. The flag word is read through a pointer that the loop
// leaves null when nothing was found -- the original's own arrangement.
int PickAny_8389d0(void* self) {
    const int count = ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xffffffffu);
    if (count <= 0) {
        return -5;
    }

    for (int index = 0; index < count; ++index) {
        void* record = nullptr;
        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) != nullptr) {
            void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
            if (entry != nullptr && At<void*>(entry, 0x100) != nullptr) {
                record = At<void*>(entry, 0x100);
            }
        }
        const unsigned flags = At<unsigned>(At<void*>(record, 0x0), 0xf8);
        const bool busy = (flags & 0xc0000u) != 0;
        const bool taken = ((flags >> 2) & 1u) != 0 || (flags & 0x200u) != 0;
        if (!busy && !taken) {
            ::nfs::net::RequestCompletionSession::RemoveNamedRecord(
                static_cast<::nfs::net::RequestCompletionSession*>(self),
                static_cast<const char*>(At<void*>(record, 0x0)), 0x100000u, nullptr, nullptr);
            return 0;
        }
    }
    return -5;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x008389d0, nfs::sweep17::PickAny_8389d0);
NFS_DIAGNOSTIC_CODE(0x008389d0, nfs::sweep17::PickAny_8389d0);
