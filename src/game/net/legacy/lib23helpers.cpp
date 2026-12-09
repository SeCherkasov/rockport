#include "game/net/containers/filtered_list.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/net/sessions/request_completion_session.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Bodies of EA library unit 23 that have no file of their own yet.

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

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00837BF0. How many of the roster's entries carry any of a mask's bits.
// Thirteen callers, and all of them ask about one bit at a time.
//
// The roster is fetched again on every hop -- once to test, once for the
// count, and twice more inside each turn of the loop. That is not caution: it
// is what MSVC emitted for a member call written out four times, and the four
// calls are what `make calls` compares against, so they are written out here
// too.
//
// Three pointers are walked before the flag word is reached, and each is
// tested: the entry, its record at +0x100, and the record's own first word.
// The mask is tested against the word at +0xF8 of that third object, and the
// original branches on `jbe` after a `test`, which is a test for nought and
// nothing else -- carry is always clear there.
int CountEntriesWithFlags_837bf0(void* self, unsigned mask) {
    int found = 0;

    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return found;
    }

    const int total = static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(
        nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))));

    for (int index = 0; index < total; ++index) {
        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
            continue;
        }
        void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
        if (entry == nullptr) {
            continue;
        }
        void* const record = At<void*>(entry, 0x100);
        if (record == nullptr) {
            continue;
        }
        void* const state = At<void*>(record, 0x0);
        if (state == nullptr) {
            continue;
        }
        if ((At<unsigned>(state, 0xf8) & mask) != 0) {
            ++found;
        }
    }
    return found;
}

}  // namespace nfs::sweep17

namespace nfs::sweep17 {
namespace {using CountFn = int(void*, unsigned);                             // 0x00837BF0

}  // namespace

// 0x008394A0. The index of the roster entry whose name matches, compared
// without regard to case.
int FindByName_8394a0(void* self, const char* name) {
    const int count = ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xffffffffu);
    if (count <= 0) {
        return -8;
    }

    for (int index = 0; index < count; ++index) {
        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
            continue;
        }
        void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
        if (entry == nullptr) {
            continue;
        }
        void* const record = At<void*>(entry, 0x100);
        if (record == nullptr) {
            continue;
        }
        if (::nfs::net::ProtocolAscii::CompareNoCase(name, At<const char*>(record, 0x0)) ==
            0) {
            return index;
        }
    }
    return -8;
}

}  // namespace nfs::sweep17

int nfs::net::RequestCompletionSession::CountFlaggedPeers(
    RequestCompletionSession* session) {
    return ::nfs::sweep17::CountEntriesWithFlags_837bf0(
        session, 0xffffffffu);
}

NFS_BIND_CODE(0x00838260, nfs::net::RequestCompletionSession::CountFlaggedPeers);
NFS_DIAGNOSTIC_CODE(0x00838260, nfs::net::RequestCompletionSession::CountFlaggedPeers);
NFS_BIND_CODE(0x00837bf0, nfs::sweep17::CountEntriesWithFlags_837bf0);
NFS_DIAGNOSTIC_CODE(0x00837bf0, nfs::sweep17::CountEntriesWithFlags_837bf0);
NFS_BIND_CODE(0x008394a0, nfs::sweep17::FindByName_8394a0);
NFS_DIAGNOSTIC_CODE(0x008394a0, nfs::sweep17::FindByName_8394a0);
