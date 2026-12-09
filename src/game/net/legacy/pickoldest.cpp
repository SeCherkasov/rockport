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



// HasRoom, PickOldest, EA library unit 23.

namespace nfs::net {
int Field18_83e390(const void* self);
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
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00838A90. The same walk, but it keeps the entry with the smallest ordinal
// among those that are free and do not carry bit 0x40 of the record's own
// field. The comparison is unsigned against an initial 0xFFFFFFFF.
int PickOldest_838a90(void* self) {
    unsigned best = 0xffffffffu;
    void* chosen = nullptr;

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
        void* const peer = At<void*>(record, 0x0);
        const unsigned flags = At<unsigned>(peer, 0xf8);
        const bool busy = (flags & 0xc0000u) != 0;
        const bool taken = ((flags >> 2) & 1u) != 0 || (flags & 0x200u) != 0;
        if (busy || taken) {
            continue;
        }
        if ((At<unsigned char>(record, 0xa) & 0x40u) != 0) {
            continue;
        }
        const unsigned ordinal = At<unsigned>(peer, 0x104);
        if (ordinal <= best) {
            best = ordinal;
            chosen = record;
        }
    }

    if (chosen == nullptr) {
        return -5;
    }
    ::nfs::net::RequestCompletionSession::RemoveNamedRecord(
        static_cast<::nfs::net::RequestCompletionSession*>(self),
        static_cast<const char*>(At<void*>(chosen, 0x0)), 0x100000u, nullptr, nullptr);
    return 0;
}

// 0x00838B90. Whether there is still room for one more of the kind named. The
// counting kind, 0x100000, walks the roster and stops as soon as as many
// candidates as +0x94 have been seen -- at which point 0x00838A90 is asked to
// take one, and its success is what "no room" means here.
int HasRoom_838b90(void* self, unsigned kind) {
    if (kind == 0x100000u) {
        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
            return 1;
        }
        const int count = static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(
            nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))));
        if (count <= 0) {
            return 1;
        }

        int seen = 0;
        for (int index = 0; index < count; ++index) {
            if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) != nullptr) {
                void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
                if (entry != nullptr) {
                    void* const record = At<void*>(entry, 0x100);
                    if (record != nullptr) {
                        void* const peer = At<void*>(record, 0x0);
                        if (peer != nullptr) {
                            const unsigned flags = At<unsigned>(peer, 0xf8);
                            if ((flags & 0x100000u) != 0 &&
                                (flags & 0xc0204u) == 0 &&
                                (At<unsigned char>(record, 0xa) & 0x40u) == 0) {
                                ++seen;
                            }
                        }
                    }
                }
            }
            if (seen >= At<int>(self, 0x94)) {
                return PickOldest_838a90(self) != 0 ? 0 : 1;
            }
        }
        return 1;
    }

    if (kind == 0x200u) {
        return ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0x200u) <
                       At<int>(self, 0x98)
                   ? 1
                   : 0;
    }

    if (kind == 4u) {
        return ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xc0004u) >=
                       At<int>(self, 0x90)
                   ? 0
                   : 1;
    }

    return 1;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00838a90, nfs::sweep17::PickOldest_838a90);
NFS_DIAGNOSTIC_CODE(0x00838a90, nfs::sweep17::PickOldest_838a90);
NFS_BIND_CODE(0x00838b90, nfs::sweep17::HasRoom_838b90);
NFS_DIAGNOSTIC_CODE(0x00838b90, nfs::sweep17::HasRoom_838b90);
