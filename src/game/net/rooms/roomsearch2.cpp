#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// The room search beside net/roomsearch.cpp: its sort order -- the same
// channel at +0xC and setting at +0xF0 that SendRoomSearch_79c470 hands
// to the sort with the comparator 0x0079BB20.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0083E3E0 Store3, cdecl, four words: the channel and three settings.

// 0x0079C210, 65 bytes. With a channel at +0xC and a column that is not
// negative, the setting -- the column, its top bit raised when `descending`
// is exactly 1 (only the low byte of that word is read) -- is stored at
// +0xF0 and handed to the channel with the comparator 0x0079BB20
// (0x0083E3E0). Thiscall, `ret 0x8`.
void NFS_THISCALL SetSortOrder_79c210(void* self, int column,
                                      unsigned descending) {
    void* const channel = At<void*>(self, 0xc);
    if (channel == nullptr || column < 0) {
        return;
    }
    const unsigned top = (descending & 0xffu) == 1u ? 0x80000000u : 0u;
    const unsigned setting = top | static_cast<unsigned>(column);
    At<unsigned>(self, 0xf0) = setting;
    ::nfs::net::FilteredList::SetSort(channel, nullptr, reinterpret_cast<void*>(setting),
        reinterpret_cast<FilteredList::ValueCompare*>(CodeAddress(0x0079bb20u)));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079C210, nfs::net::SetSortOrder_79c210);
NFS_DIAGNOSTIC_CODE(0x0079C210, nfs::net::SetSortOrder_79c210);
