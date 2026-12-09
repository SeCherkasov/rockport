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



// 0x008531E0 -- 307 bytes, cdecl, bare `ret`, two stack words: the holder at
// [esp+0x10] behind one push and the document text at [esp+0x1C] behind
// three. Nothing calls it directly; it is the '+agm' arm of the table of
// {tag, handler} pairs at 0x0090D420, where it sits at 0x0090D444.
//
// The answer is not deliberate on any path. Every exit falls out with
// whatever the last call left in eax -- 0x00844A30's on the first,
// 0x0083ABC0's on the second, 0x00844FB0's on the two that do the work --
// and MSVC puts no `xor eax,eax` anywhere, which is what a `void` body looks
// like.
//
// The holder keeps a pair of collections per kind, and this one is kind 4:
// 0x00844A30 answers the key map and 0x00844A10 the list of records. No map
// means nothing happens.
//
// 'IDENT' in the text, parsed with -1 for a fallback, is the key; a negative
// one is refused (0x00853221). Then 'NAME' decides between the two halves:
//
//   * present -- the text is parsed into a fresh 0x674-byte record by
//     0x00845290. When the key is already in the map, the record it names is
//     overwritten in place with all 0x19D words of the new one (0x00853280),
//     0x0083E290 re-files it and the parse buffer is freed; the fourth word
//     0x00844FB0 is told is then zero. When the key is new, the buffer
//     itself is appended by 0x0083E220 and the map gains the key, and the
//     fourth word is one.
//   * absent -- the key is taken out of the map and its record out of the
//     list, 0x00844FB0 is told -1, and the record is freed.

namespace nfs::net {
namespace {

// 0x00844A30 and 0x00844A10 -- cdecl, two stack words. Ours:
// ChannelRecordTable::KeyTable and ChannelRecordTable::MemberList; both are
// declared as answering a word, and both answer a collection here.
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

constexpr unsigned kKind = 4u;
constexpr unsigned kRecordWords = 0x19du;  // 0x674 bytes

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

}  // namespace

void ApplyAgentRecord_8531e0(void* holder, const char* text) {
    void* const map = ::nfs::net::ChannelRecordTable::KeyTable(holder, kKind);
    if (map == nullptr) {
        return;
    }

    const int ident = ::nfs::Named<ParseFn>(&::nfs::str::ParseInt)(
        ::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kIdentKey))), -1);
    if (ident < 0) {
        return;
    }

    void* const list = ::nfs::net::ChannelRecordTable::MemberList(holder, kKind);

    if (::nfs::net::ParameterLookup::Find(text, Text(NFS_LOCATION_ADDRESS(kNameKey))) !=
        nullptr) {
        void* const parsed = ::nfs::Named<AllocFn>(&::nfs::net::Alloc_78af00)(0x674u);
        ::nfs::Named<ReadRecordFn>(&::nfs::net::ReadSessionLine_845290)(parsed, text);

        void* const node = ::nfs::net::NetworkNameTable::FindInteger(
        static_cast<const ::nfs::net::NetworkNameTable*>(map), ident);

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
                ::nfs::net::NetworkNameTable::Borrow(map), ident, reinterpret_cast<unsigned>(value));
            record = parsed;
            answer = 1u;
        }

        ::nfs::net::SessionChannelSlots::NotifyRecord(holder, static_cast<int>(kKind), record, answer);
        return;
    }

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

NFS_BIND_CODE(0x008531e0, nfs::net::ApplyAgentRecord_8531e0);
NFS_DIAGNOSTIC_CODE(0x008531e0, nfs::net::ApplyAgentRecord_8531e0);
