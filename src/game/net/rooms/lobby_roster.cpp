#include "game/net/rooms/lobby_session.h"
#include "game/net/rooms/lobby_roster.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {

// 846260: the first six public cells are unread. Keep the reply block's stack
// shape at the original boundary while decoding ATTR from its sixth cell.
unsigned LobbySession::ReadRosterFlags(LobbySession*, LobbyReplyWords words) {
    const char* const text = reinterpret_cast<const char*>(words.word[5]);
    const char* const found = ParameterLookup::Find(
        text, reinterpret_cast<const char*>(NFS_AT(rdata_008B6E64)));
    const unsigned mask = ParameterValueReader::ParseFlagMask(found, 0u);
    return ((mask & 0x100000u) << 4) | (mask & 0xc0000u);
}

// 847450: return the complete record pointer in EAX, or zero without a roster.
// Insert the list node before publishing it under the borrowed record name.
LobbyRosterRecord* LobbySession::MergeRosterRecord(
    LobbySession* session, const LobbyRosterRecord* record) {
    if (session->roster == nullptr) {
        return nullptr;
    }
    LobbyRosterRecord* entry;
    void* const hit = NetworkNameTable::FindName(session->names, record->name);
    if (hit == nullptr) {
        entry = LobbyRosterRecord::Borrow(session->allocate(0x11cu));
        ::nfs::CopyWords(entry, record, 0x47u);
        void* const cell = FilteredList::Append(session->roster, entry);
        NetworkNameTable::Insert(session->names, entry->name,
                                 reinterpret_cast<unsigned>(cell));
    } else {
        entry = LobbyRosterRecord::Borrow(RecordCell::Read(RecordCell::Borrow(hit)));
    }
    entry->flags |= record->flags;
    return entry;
}

// 8474E0: EAX is the full intersection of the old flags with the mask. The
// remaining flags decide retirement; they are not the returned word.
unsigned LobbySession::RetireRosterFlags(
    LobbySession* session, const char* name, unsigned mask) {
    void* const handle = NetworkNameTable::FindName(session->names, name);
    if (handle == nullptr) {
        return 0u;
    }

    LobbyRosterRecord* const record =
        LobbyRosterRecord::Borrow(RecordCell::Read(RecordCell::Borrow(handle)));
    const unsigned flags = record->flags;
    const unsigned cleared = flags & mask;
    const unsigned left = flags ^ cleared;
    record->flags = left;
    if ((left & 0x001c0204u) != 0u) {
        return cleared;
    }

    NetworkNameTable::RemoveName(session->names, name);
    void* const retired = reinterpret_cast<void*>(FilteredList::RemoveNode(
        session->roster, static_cast<FilteredList::Node*>(handle)));
    RetireNotice* const notify = session->retireNotice;
    if (notify != nullptr) {
        notify(session, retired, session->retireContext);
    }
    // The callback above may change the session's free function.
    session->freeRecord(retired);
    return cleared;
}

} // namespace nfs::net

NFS_BIND_CODE(0x00846260, nfs::net::LobbySession::ReadRosterFlags);
NFS_DIAGNOSTIC_CODE(0x00846260, nfs::net::LobbySession::ReadRosterFlags);
NFS_BIND_CODE(0x00847450, nfs::net::LobbySession::MergeRosterRecord);
NFS_DIAGNOSTIC_CODE(0x00847450, nfs::net::LobbySession::MergeRosterRecord);
NFS_BIND_CODE(0x008474e0, nfs::net::LobbySession::RetireRosterFlags);
NFS_DIAGNOSTIC_CODE(0x008474e0, nfs::net::LobbySession::RetireRosterFlags);
