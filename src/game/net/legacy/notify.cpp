#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/document_pending_entries.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

// Bodies of EA library unit 23 that have no file of their own yet.

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00835C30, 97 bytes. Callback registered by 0x008361F0 (pushed at
// 0x00836237); only the third word is read. With a handler at +0x74 and
// a pending id at +0x70 (not -1) and byte +0x8E9 clear, the kind is 3
// when the slot [+0x18 + 4*[+0x58]] no longer holds the id, else +0x5C,
// which must be 2 or 3. Kind 3, or +0x60 == -1, clears the handler and
// the id first; then the handler is called with (context, id, kind,
// +0x78). cdecl, `ret`; eax is the context on the early exits and the
// handler's answer after the call.
using Notify835c30Fn = int(void* context, int id, unsigned kind,
                           unsigned value);

int Notify_835c30(unsigned /*unused*/, unsigned /*unused*/, void* context) {
    Notify835c30Fn* const handler = At<Notify835c30Fn*>(context, 0x74);
    if (handler == nullptr) {
        return static_cast<int>(reinterpret_cast<unsigned>(context));
    }
    const int id = At<int>(context, 0x70);
    if (id == -1 || At<unsigned char>(context, 0x8e9) != 0u) {
        return static_cast<int>(reinterpret_cast<unsigned>(context));
    }
    unsigned kind;
    const unsigned slot = At<unsigned>(context, 0x58);
    if (At<int>(context, 0x18 + slot * 4u) != id) {
        kind = 3u;
    } else {
        kind = At<unsigned>(context, 0x5c);
        if (kind != 3u && kind != 2u) {
            return static_cast<int>(reinterpret_cast<unsigned>(context));
        }
    }
    if (kind == 3u || At<int>(context, 0x60) == -1) {
        At<Notify835c30Fn*>(context, 0x74) = nullptr;
        At<int>(context, 0x70) = -1;
    }
    return handler(context, id, kind, At<unsigned>(context, 0x78));
}
void* FieldAt8cc_847b60(const void* object);

}  // namespace nfs::net

namespace nfs::sweep17 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// self, kind, value, context -- raised by every path that changes the session.
using NotifyFn = void(void*, int, int, void*);

}  // namespace

// 0x00837720. Bits taken out of a record's sixteen-bit field. The update hook
// is raised only when the mask actually met something that was set.
int ClearFlags_837720(void* self, void* key, unsigned mask) {
    if (At<int>(self, 0xc) == 5) {
        return -110;
    }
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return 0;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return 0;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return 0;
    }

    const unsigned before = At<unsigned short>(record, 0xa);
    At<unsigned short>(record, 0xa) =
        static_cast<unsigned short>(~mask & before);
    if ((mask & before) == 0) {
        return 0;
    }

    NotifyFn* const update = At<NotifyFn*>(self, 0x24);
    At<int>(self, 0x3c) = 1;
    if (update != nullptr) {
        update(self, 5, 0, At<void*>(self, 0x20));
    }
    return 0;
}
namespace {

using FreeFn = void(void* block);
// 0x00837C80 and 0x008380A0. The same teardown, reached two ways: the first is
// handed the attachment, the second the roster entry that carries it. The
// entry's back pointer is cleared before the block goes back to the allocator
// the attachment remembers.

inline void ReleaseAttachment(void* record) {
    ::nfs::net::DocumentPendingEntries::Purge(
        static_cast<::nfs::net::DocumentPendingEntries*>(record), 0);
    ::nfs::net::FilteredList::Destroy(static_cast<::nfs::net::FilteredList*>(At<void*>(record, 0xc)));
    void* const entry = At<void*>(record, 0x0);
    At<void*>(record, 0xc) = nullptr;
    if (entry != nullptr) {
        At<void*>(entry, 0x100) = nullptr;
    }
    At<FreeFn*>(At<void*>(record, 0x10), 0x4)(record);
}

}  // namespace

void ReleaseEntry_8380a0(void*, void* entry) {
    if (entry == nullptr) {
        return;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return;
    }
    ReleaseAttachment(record);
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00835c30, nfs::net::Notify_835c30);
NFS_DIAGNOSTIC_CODE(0x00835c30, nfs::net::Notify_835c30);
NFS_BIND_CODE(0x00837720, nfs::sweep17::ClearFlags_837720);
NFS_DIAGNOSTIC_CODE(0x00837720, nfs::sweep17::ClearFlags_837720);
NFS_BIND_CODE(0x008380a0, nfs::sweep17::ReleaseEntry_8380a0);
NFS_DIAGNOSTIC_CODE(0x008380a0, nfs::sweep17::ReleaseEntry_8380a0);
