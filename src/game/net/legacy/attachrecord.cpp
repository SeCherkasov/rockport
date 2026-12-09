#include "game/net/containers/filtered_list.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// AttachRecord, OnRosterReady, EA library unit 23.

namespace nfs::net {
int Field18_83e390(const void* self);
unsigned Retain_83e460(void* self, int raise);
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// ---------------------------------------------------------------------------
// The hooks the session hands out, and the two it registers with the transport.

using AllocFn = void*(unsigned size);
// self, kind, value, context -- raised by every path that changes the session.
using NotifyFn = void(void*, int, int, void*);
// self, attachment, flag, context.
using RecordFn = void(void*, void*, unsigned, void*);

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// 0x00836B60. The session's own twenty bytes hung off a roster entry, with a
// message list of its own and the next ordinal. An entry that already carries
// one gives it back unchanged.
void* AttachRecord_836b60(void* owner, void* entry) {
    if (entry == nullptr) {
        return nullptr;
    }
    void* const existing = At<void*>(entry, 0x100);
    if (existing != nullptr) {
        return existing;
    }

    void* const record = At<AllocFn*>(owner, 0x0)(0x14u);
    At<void*>(record, 0x0) = nullptr;
    At<void*>(record, 0x4) = nullptr;
    At<void*>(record, 0x8) = nullptr;
    At<void*>(record, 0xc) = nullptr;
    At<void*>(record, 0x10) = nullptr;

    void* const list = ::nfs::net::FilteredList::Create(5u, 5u, 0u);
    nfs::net::Retain_83e460(list, 1);

    At<void*>(record, 0x10) = owner;
    At<void*>(record, 0xc) = list;
    At<void*>(record, 0x0) = entry;
    At<void*>(entry, 0x100) = record;
    At<int>(owner, 0x54) = At<int>(owner, 0x54) + 1;
    At<int>(entry, 0x104) = At<int>(owner, 0x54);
    return record;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00836BE0. The roster has arrived: every entry gets its attachment, and the
// record hook is told about each one whose flag word carries bit 0x8000.
//
// The flag word is read whether or not the entry is there. That is the
// original: the null test guards the attaching, not the read.
void OnRosterReady_836be0(void*, void*, void* self) {
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) != nullptr) {
        const int count = static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(
            nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))));
        for (int index = 0; index < count; ++index) {
            void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
            if (entry != nullptr && At<void*>(entry, 0x100) == nullptr) {
                AttachRecord_836b60(self, entry);
            }
            const unsigned flags = At<unsigned>(entry, 0xf8);
            if ((flags & 0x8000u) != 0) {
                RecordFn* const hook = At<RecordFn*>(self, 0x58);
                if (hook != nullptr) {
                    hook(self, At<void*>(entry, 0x100), 1u,
                         At<void*>(self, 0x5c));
                }
            }
        }
    }

    NotifyFn* const update = At<NotifyFn*>(self, 0x24);
    At<int>(self, 0x3c) = 1;
    if (update != nullptr) {
        update(self, 5, 0, At<void*>(self, 0x20));
    }
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00836b60, nfs::sweep17::AttachRecord_836b60);
NFS_DIAGNOSTIC_CODE(0x00836b60, nfs::sweep17::AttachRecord_836b60);
NFS_BIND_CODE(0x00836be0, nfs::sweep17::OnRosterReady_836be0);
NFS_DIAGNOSTIC_CODE(0x00836be0, nfs::sweep17::OnRosterReady_836be0);
