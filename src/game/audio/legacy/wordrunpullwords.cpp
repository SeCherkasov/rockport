#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/audio/banks/message_bank_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void ZeroFill_822050(void*, int);
}  // namespace nfs::audio
namespace nfs::net {
}  // namespace nfs::net



// Remaining session teardown from EA library unit 21.

// Batch 15, third file. Five bodies, three of which share one property worth
// stating once: the database record that carries them holds more than one
// function. MSVC packed this whole band without `cc` padding and without
// alignment, so a `ret` followed immediately by a prologue is a boundary and
// not a branch. Each such case is named in the comment above the body, and
// only the first function of the record is replaced.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00847850 -- tear a session's live list down and let go of the two tables
// behind it.
//
// cdecl, one argument, `ret` with no operand, nothing answered.
//
// A null table at +0x8CC ends the function at once. Otherwise 0x00852CF0 is
// asked for the first key still in the table at +0x8C8 and the loop runs until
// it answers zero:
//
//   * 0x0083E360 turns the key into the object,
//   * the notifier at +0x8EC, when there is one, is called as
//     (session, object, +0x8F0),
//   * the session's own release at +0x04 is given the object.
//
// The release and the next lookup share one `add esp,8`, which is what says
// both are cdecl with a single argument.
//
// After the list, the handler at +0x8DC -- when there is one -- is called as
// (session, &record, +0x8D8) with a three-word record whose first field is the
// tag 0x726F7374 and whose other two are zero.
//
// The original also writes [esi+0x8CC] into a fourth frame slot at 0x008478D8
// and never reads it back; the slot is not part of the record it passes, which
// starts twenty bytes lower. It is dropped here.
//
// The two tables are then released -- 0x00852BF0 for +0x8C8, 0x0083E190 for
// +0x8CC -- and all four fields are cleared. Note the order: +0x8C8 is nulled
// BEFORE 0x0083E190 runs, which matters if that call re-enters.
// ---------------------------------------------------------------------------
namespace {

struct TeardownRecord {
    unsigned tag;
    unsigned first;
    unsigned second;
};

}  // namespace

void TearDownSession_847850(void* session) {
    if (At<void*>(session, 0x8cc) == nullptr) {
        return;
    }

    void* key = reinterpret_cast<void*>(::nfs::net::NetworkNameTable::PopAny(
        ::nfs::net::NetworkNameTable::Borrow(At<void*>(session, 0x8c8))));
    while (key != nullptr) {
        void* object = reinterpret_cast<void*>(::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(At<void*>(session, 0x8cc)), reinterpret_cast<::nfs::net::FilteredList::Node*>(key)));

        void* notify = At<void*>(session, 0x8ec);
        if (notify != nullptr) {
            reinterpret_cast<void (*)(void*, void*, void*)>(notify)(
                session, object, At<void*>(session, 0x8f0));
        }
        reinterpret_cast<void (*)(void*)>(At<void*>(session, 0x04))(object);

        key = reinterpret_cast<void*>(::nfs::net::NetworkNameTable::PopAny(
            ::nfs::net::NetworkNameTable::Borrow(At<void*>(session, 0x8c8))));
    }

    void* handler = At<void*>(session, 0x8dc);
    if (handler != nullptr) {
        TeardownRecord record;
        record.tag = 0x726f7374u;
        record.first = 0u;
        record.second = 0u;
        reinterpret_cast<void (*)(void*, TeardownRecord*, void*)>(handler)(
            session, &record, At<void*>(session, 0x8d8));
    }

    ::nfs::net::NetworkNameTable::Destroy(
        ::nfs::net::NetworkNameTable::Borrow(At<void*>(session, 0x8c8)));
    void* const filteredList = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(session) + 0x8cc);
    *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(session) + 0x8c8) = nullptr;
    ::nfs::net::FilteredList::Destroy(static_cast<::nfs::net::FilteredList*>(filteredList));
    At<void*>(session, 0x8cc) = nullptr;
    At<void*>(session, 0x8d8) = nullptr;
    At<void*>(session, 0x8dc) = nullptr;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00847850, nfs::audio::TearDownSession_847850);
NFS_DIAGNOSTIC_CODE(0x00847850, nfs::audio::TearDownSession_847850);
