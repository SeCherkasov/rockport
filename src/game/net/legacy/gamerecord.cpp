#include "core/original_data/shared/text_tokens.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/containers/record_cell.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void ReadSessionLine_845290(void* record, const char* line);
void* Alloc_78af00(unsigned size);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str



// 0x00853350 -- 300 bytes, cdecl, bare `ret`, two stack words: the holder at
// [esp+0x14] behind two pushes and the document text at [esp+0x28] behind
// six. Nothing calls it directly; it is the '+gam' arm of the table of
// {tag, handler} pairs at 0x0090D420, at 0x0090D44C.
//
// No deliberate answer on any path, the same as its '+agm' neighbour at
// 0x008531E0: every exit falls out with the last call's eax and there is no
// `xor eax,eax` anywhere.
//
// The collections are kind 3 rather than kind 4, and the key is not the same
// key. That is the real difference between the two bodies, and it is why
// this one is not the other written twice:
//
//   * with 'NAME' in the text, the record is parsed first and the key is its
//     own first word (`mov eax,DWORD PTR [ebx]` at 0x008533AB, read a second
//     time at 0x008533FA for the insert). There is no 'IDENT' on this half
//     at all.
//   * without 'NAME', 'IDENT' is parsed with -1 for a fallback and used as
//     the key -- and unlike 0x008531E0 nothing refuses a negative one.
//
// The rest is the same shape: a known key has its record overwritten in
// place with all 0x19D words and re-filed by 0x0083E290, the parse buffer
// freed and 0x00844FB0 told zero; a new key has the buffer itself appended
// and is told one; and the 'NAME'-less half takes the key out of the map,
// the record out of the list, tells 0x00844FB0 -1 and frees it.

namespace nfs::net {
namespace {

// 0x00844A30 and 0x00844A10 -- cdecl, two stack words. Ours:
// ChannelRecordTable::KeyTable and ChannelRecordTable::MemberList.
// 0x0083A670 -- cdecl, two stack words. Ours:
// ::nfs::net::ParameterLookup::Find.
// 0x0083ABC0 -- cdecl, two stack words. Ours: nfs::str::ParseInt.
using ParseFn = int(const char* text, int fallback);
// 0x0078AF00 and 0x0078AF20 -- cdecl, one stack word. Ours:
// nfs::net::Alloc_78af00 and nfs::memory::HeapFree.
using AllocFn = void*(unsigned size);
// 0x00845290 -- cdecl, two stack words. Ours:
// nfs::net::ReadSessionLine_845290.
using ReadRecordFn = void(void* record, const char* line);
// 0x00852FD0 -- cdecl, two stack words. Ours:
// NetworkNameTable::FindInteger.
// 0x00852F20 -- cdecl, three stack words. Ours:
// NetworkNameTable::InsertInteger.
// 0x00853010 -- cdecl, two stack words. Ours:
// NetworkNameTable::RemoveInteger.
// 0x0083E2E0 -- cdecl, two stack words. Ours:
// nfs::net::RecordCell::Read.
// 0x0083E290 -- cdecl, three stack words. Ours:
// nfs::net::FilteredList::Replace.
// 0x0083E220 -- cdecl, two stack words. Ours: nfs::net::FilteredList::Append.
// 0x0083E360 -- cdecl, two stack words. Ours: nfs::net::FilteredList::RemoveNode.

constexpr auto kIdentKey = NFS_DATA_LOCATION(rdata_008B6EB0);  // "IDENT"
constexpr auto kNameKey = NFS_DATA_LOCATION(nameFieldToken);   // "NAME"

constexpr unsigned kKind = 3u;
constexpr unsigned kRecordWords = 0x19du;  // 0x674 bytes

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void ApplyGameRecord_853350(void* holder, const char* text) {
    void* const map = ::nfs::net::ChannelRecordTable::KeyTable(holder, kKind);
    if (map == nullptr) {
        return;
    }

    void* const list = ::nfs::net::ChannelRecordTable::MemberList(holder, kKind);

    if (::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kNameKey))) !=
        nullptr) {
        void* const parsed = ::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(0x674u);
        ::nfs::Named<ReadRecordFn>(&::nfs::net::ReadSessionLine_845290)(parsed, text);

        void* const node = ::nfs::net::NetworkNameTable::FindInteger(
        static_cast<const ::nfs::net::NetworkNameTable*>(map),
            *static_cast<const int*>(parsed));

        void* record;
        unsigned answer;
        if (node != nullptr) {
            void* const held = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(node));
            ::nfs::CopyWords(held, parsed, kRecordWords);
            ::nfs::net::FilteredList::Replace(static_cast<::nfs::net::FilteredList*>(list), node, held);
            ::nfs::memory::HeapFree(parsed);
            record = held;
            answer = 0u;
        } else {
            void* const value =
                ::nfs::net::FilteredList::Append(static_cast<::nfs::net::FilteredList*>(list), parsed);
            ::nfs::net::NetworkNameTable::InsertInteger(
                ::nfs::net::NetworkNameTable::Borrow(map), *static_cast<const int*>(parsed),
                reinterpret_cast<unsigned>(value));
            record = parsed;
            answer = 1u;
        }

        ::nfs::net::SessionChannelSlots::NotifyRecord(holder, static_cast<int>(kKind), record, answer);
        return;
    }

    const int ident = ::nfs::Named<ParseFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kIdentKey))), -1);

    void* const node = ::nfs::net::NetworkNameTable::FindInteger(
        static_cast<const ::nfs::net::NetworkNameTable*>(map), ident);
    if (node == nullptr) {
        return;
    }

    ::nfs::net::NetworkNameTable::RemoveInteger(
        ::nfs::net::NetworkNameTable::Borrow(map), ident);
    void* const dropped = reinterpret_cast<void*>(
        ::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(list), reinterpret_cast<::nfs::net::FilteredList::Node*>(node)));
    ::nfs::net::SessionChannelSlots::NotifyRecord(holder, static_cast<int>(kKind), dropped, 0xffffffffu);
    ::nfs::memory::HeapFree(dropped);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00853350, nfs::net::ApplyGameRecord_853350);
NFS_DIAGNOSTIC_CODE(0x00853350, nfs::net::ApplyGameRecord_853350);
