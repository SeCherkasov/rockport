#include "game/net/documents/web_offer_control_text.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/transport/protocol_ascii.h"
#include "game/string/formatting/formatter.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/time/clock.h"
#include "game/net/containers/record_cell.h"
#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "game/net/transport/stream_cipher_state.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/session_lock.h"
#include "game/string/byte_string.h"
#include "game/runtime/locale/characters.h"
#include "game/memory/byte_memory.h"
#include "platform/threads.h"
#include "platform/files.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/legacy/cweboffer.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
void PumpDocument_843290(void* self);
}  // namespace nfs::net



namespace nfs::time {

unsigned TickCount();

}  // namespace nfs::time


namespace nfs::net {

unsigned Retain_83e460(void* self, int raise);

}  // namespace nfs::net

namespace nfs::net {

void* Alloc_78af00(unsigned size);

}  // namespace nfs::net


namespace nfs::leaf {

// Two of the neighbours are template shapes rather than plain functions. The
// declarations below are the definitions' heads copied word for word; the
// specialisations themselves are emitted by the files that register them --
// leafshapes.cpp and shapes19.cpp -- because taking their address in
// NFS_BIND_CODE instantiates them there.

template <unsigned Off>
void StoreInto(void* object, unsigned value);

}  // namespace nfs::leaf

namespace nfs::sweep49 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A string constant of the image. It is only ever read, and the address is
// exactly the one the original names.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The block moves below are written as the string operations the original uses
// rather than as loops: at -O3 any loop over bytes turns into a call to memcpy
// or memset, and there is no C runtime of ours beside the game.
void MoveBytes(void* destination, const void* source, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(dwords)
                     :
                     : "memory");
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(tail)
                     :
                     : "memory");
}

void FillDwords(void* destination, unsigned value, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory");
}

void FillWords(void* destination, unsigned short value, unsigned count) {
    __asm__ volatile("rep stosw"
                     : "+D"(destination), "+c"(count)
                     : "a"(value)
                     : "memory");
}

void ZeroBytes(void* destination, unsigned count) {
    unsigned dwords = count >> 2;
    unsigned tail = count & 3u;
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(dwords)
                     : "a"(0u)
                     : "memory");
    __asm__ volatile("rep stosb"
                     : "+D"(destination), "+c"(tail)
                     : "a"(0u)
                     : "memory");
}

// The original spells its own string walks out; the barrier keeps GCC from
// recognising them and calling strlen or strcpy, which do not exist here.
__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
unsigned Length(const char* text) {
    const char* cursor = text;
    while (*cursor != '\0') {
        ++cursor;
        __asm__("" : "+r"(cursor));
    }
    return static_cast<unsigned>(cursor - text);
}

__attribute__((optimize("no-tree-loop-distribute-patterns")))
void CopyText(char* destination, const char* source) {
    char character;
    do {
        character = *source;
        *destination = character;
        ++source;
        ++destination;
        __asm__("" : "+r"(source), "+r"(destination));
    } while (character != '\0');
}

// The key comparison of the slot table. It is written as the string operation
// the original uses: sixteen words, and the answer is the flag it leaves.
bool SameKey(const void* left, const void* right) {
    const void* first = left;
    const void* second = right;
    unsigned count = 0x10;
    unsigned char equal;
    __asm__ volatile("repe cmpsl\n\tsete %0"
                     : "=&q"(equal), "+S"(first), "+D"(second), "+c"(count)
                     :
                     : "cc", "memory");
    return equal != 0;
}

// A comparison of a fixed run of bytes, written the way the original wrote it
// -- `repe cmpsb` and the flag it leaves. Written as a loop it would become a
// call to `memcmp`, and there is no library beside the game.
bool SameBytes(const void* left, const void* right, unsigned count) {
    const void* first = left;
    const void* second = right;
    unsigned char equal;
    __asm__ volatile("repe cmpsb\n\tsete %0"
                     : "=&q"(equal), "+S"(first), "+D"(second), "+c"(count)
                     :
                     : "cc", "memory");
    return equal != 0;
}

}  // namespace

void Release_8443d0(void* table);
unsigned NFS_THISCALL PickWidest_844280(void* table);
int Insert_844710(void* table, const void* key, void* function, void* context);
int Remove_844800(void* table, const void* key);
char* CaseFind_846040(const char* haystack, const char* needle);
void Destroy_856340(void* self);

// ---------------------------------------------------------------------------
// The session: a handler table at +0x18A0 and a name table at +0x04.
// ---------------------------------------------------------------------------

// 0x00840DB0 -- attach a handler under a 0x40-byte key. The session refuses
// unless its own kind at +0x08 is one of the four it serves, unless the name
// table exists, and unless fewer than eight handlers are attached already.
// The tags read 'conn', 'idle', 'auth' and 'acct' as text; the image holds the
// bytes in the reverse order, so they are written as words here.
void* Attach_840db0(void* session, const char* name, const void* key,
                    void* first, void* second) {
    const unsigned kind = At<unsigned>(session, 0x8);
    if (kind != 0x636f6e6eu && kind != 0x69646c65u && kind != 0x61757468u &&
        kind != 0x61636374u) {
        return nullptr;
    }
    if (At<void*>(session, 0x4) == nullptr) { return nullptr; }
    if (At<int>(session, 0x1d24) >= 8) { return nullptr; }

    void* const block = ::nfs::net::Alloc_78af00(0x7c);
    if (block == nullptr) { return nullptr; }
    At<int>(session, 0x1d24) += 1;

    ZeroBytes(block, 0x7c);
    MoveBytes(block, key, 0x40);
    ::nfs::str::bytes::CopyPadded(&At<char>(block, 0x50), name, 0x1f);
    At<void*>(block, 0x74) = first;
    At<void*>(block, 0x78) = second;
    At<void*>(block, 0x70) = session;

    Remove_844800(At<void*>(session, 0x4), key);
    // 0x00840220 is the dispatcher the original hands over with the handler;
    // it is still the game's code and is passed on as an address, not called.
    Insert_844710(At<void*>(session, 0x4), key,
                  CodeAddress<void*>(0x00840220u),
                  block);
    return block;
}

// 0x00840EC0 -- find the roster entry whose name at +0x08 matches. The name
// the session carries at +0x15A8 stands for "myself": asked for it, or asked
// for nothing, the answer is the session's own entry at +0x15A0.
void* FindEntry_840ec0(void* session, const char* name) {
    if (name == nullptr ||
        ::nfs::net::ProtocolAscii::CompareNameClasses(name, &At<char>(session, 0x15a8)) == 0) {
        return &At<char>(session, 0x15a0);
    }

    void* const table = ::nfs::net::ChannelRecordTable::KeyTable(session, 1);
    if (table == nullptr) { return nullptr; }
    (void)::nfs::net::ChannelRecordTable::MemberList(session, 1);

    ::nfs::net::NetworkNameTable::Rewind(::nfs::net::NetworkNameTable::Borrow(table));
    void* cursor = reinterpret_cast<void*>(
        ::nfs::net::NetworkNameTable::Next(::nfs::net::NetworkNameTable::Borrow(table), nullptr));
    void* entry = nullptr;
    while (cursor != nullptr) {
        entry = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(cursor));
        if (::nfs::net::ProtocolAscii::CompareNameClasses(name, &At<char>(entry, 0x8)) == 0) {
            break;
        }
        cursor = reinterpret_cast<void*>(
            ::nfs::net::NetworkNameTable::Next(::nfs::net::NetworkNameTable::Borrow(table), nullptr));
    }
    // neg/sbb/and: the entry only counts when the walk stopped on one.
    return cursor != nullptr ? entry : nullptr;
}

// 0x00842B40 -- take the next record. The text between `$head` and `$tail` is
// copied into the scratch buffer at +0x210 and its type word read out of it;
// a record whose type reads 'goto' is not handed back but acted on, and the
// walk goes round again. Five redirects in a row is where the original stops.
void* Next_842b40(void* parser) {
    if (parser == nullptr) { return nullptr; }

    int redirects = 0;
    for (;;) {
        char* const start = At<char*>(parser, 0x1210);
        if (start == nullptr) { return nullptr; }

        char* head = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(parser), start, Text(NFS_AT(rdata_008C6A5C)));
        At<char*>(parser, 0x1214) = head;
        char* const tail = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(parser), head, Text(NFS_AT(rdata_008C6A48)));
        At<char*>(parser, 0x1218) = tail;
        head = At<char*>(parser, 0x1214);
        if (head == nullptr || tail == nullptr) { return nullptr; }

        char* const body = head + 2;
        const int span = static_cast<int>(tail - body);
        At<char*>(parser, 0x1214) = body;
        if (span <= 0 || span >= 0x1000) { return nullptr; }

        char* const scratch = &At<char>(parser, 0x210);
        MoveBytes(scratch, body, static_cast<unsigned>(span));
        scratch[span] = '\0';

        const unsigned type = ::nfs::str::ReadEscapedQuad(
            ::nfs::net::ParameterLookup::Find(scratch, ::nfs::net::WebOfferCommand()), 0);
        At<unsigned>(parser, 0x20c) = type;
        if (type == 0) { return nullptr; }

        char* const next =
            ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(parser), At<char*>(parser, 0x1214) - 2, Text(NFS_AT(rdata_008C6A64)));
        At<char*>(parser, 0x1210) = next;

        char* after = At<char*>(parser, 0x1218) + 2;
        while (static_cast<signed char>(*after) > 0 &&
               static_cast<signed char>(*after) <= ' ') {
            ++after;
        }
        At<char*>(parser, 0x121c) = after;
        At<char*>(parser, 0x1220) = next;
        if (after == next || next == nullptr) {
            At<char*>(parser, 0x1220) = nullptr;
            At<char*>(parser, 0x121c) = nullptr;
        } else {
            *next = '\0';
        }

        if (At<unsigned>(parser, 0x20c) != 0x676f746fu) {
            return &At<char>(parser, 0x20c);
        }
        // The empty string at 0x00890978 stands for "no name given"; the
        // original passes it where a text is expected and none is known.
        ::nfs::net::CWebOffer::ExpandRequestLine(
            static_cast<::nfs::net::CWebOffer*>(parser), Text(NFS_AT(rdata_008C6B48)), Text(NFS_AT(sharedZeroSentinel)),
                        ::nfs::net::WebOfferDefaultGoto());
        ++redirects;
        if (redirects >= 5) { return nullptr; }
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00844150 -- one turn of the parser's own state machine. State 4 is
// "arrived", state 5 is "refused", and a state that outlives its deadline is
// turned into a refusal. The answer is 1 when there is something left to read,
// -1 when the document is finished, and 0 while the wait goes on.
int Step_844150(void* self) {
    auto* const obj = static_cast<::nfs::net::CWebOffer*>(self);
    // Ours now (nfs::net::PumpDocument_843290) -- CodeAt, not OriginalAt.
    ::nfs::Named<void(void*)>(&::nfs::net::PumpDocument_843290)(self);

    if (At<unsigned>(self, 0x123c) == 4) {
        char* const last =
            ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(self), obj->field_0, ::nfs::net::WebOfferLast());
        At<char*>(self, 0x1228) = last;
        *last = '\n';
        ::nfs::net::CWebOffer::ExpandRequestLine(
            static_cast<::nfs::net::CWebOffer*>(self), Text(NFS_AT(rdata_008C6CE4)), Text(NFS_AT(sharedZeroSentinel)),
                        ::nfs::net::WebOfferDefaultGoto());
        At<char*>(self, 0x1228) = nullptr;
        At<unsigned>(self, 0x123c) = 0;
    }

    if (At<unsigned>(self, 0x123c) == 5) {
        ::nfs::net::CWebOffer::ExpandRequestLine(
            static_cast<::nfs::net::CWebOffer*>(self), Text(NFS_AT(rdata_008C6CD4)), Text(NFS_AT(sharedZeroSentinel)),
                        ::nfs::net::WebOfferDefaultGoto());
        At<unsigned>(self, 0x123c) = 0;
    }

    if (At<unsigned>(self, 0x123c) != 0) {
        if (::nfs::time::TickCount() > obj->field_1234) {
            ::nfs::net::CWebOffer::ExpandRequestLine(
            static_cast<::nfs::net::CWebOffer*>(self), Text(NFS_AT(rdata_008C6CC4)), Text(NFS_AT(rdata_008C6CD4)),
                            ::nfs::net::WebOfferDefaultGoto());
            At<unsigned>(self, 0x123c) = 0;
        }
        if (At<unsigned>(self, 0x123c) != 0) { return 0; }
    }

    if (::nfs::time::TickCount() > obj->field_1238) {
        const char* const cursor = obj->field_1210;
        if (cursor != nullptr && *cursor != '\0') { return 1; }
        if (obj->field_8 != '\0') { return 1; }
        return -1;
    }
    return 0;
}

// 0x00844280 -- pick the slot that has gone longest without being touched. The
// distance is taken modulo 256, which is what makes the age wrap safely.
unsigned NFS_THISCALL PickWidest_844280(void* table) {
    const unsigned used = At<unsigned>(table, 0x4);
    if (used == 0) { return 0; }

    const unsigned now = At<unsigned char>(table, 0x8);
    const unsigned char* age = &At<unsigned char>(table, 0x63);
    unsigned answer = 0;
    unsigned widest = 0;
    for (unsigned index = 0; index < used; ++index) {
        const unsigned distance = (now - *age) & 0xffu;
        if (widest < distance) {
            widest = distance;
            answer = index;
        }
        age += 0x4c;
    }
    return answer;
}

// 0x008443D0 -- give the shared table back. Only the last holder tears it down.
void Release_8443d0(void* table) {
    const int left = static_cast<int>(NFS_OBJ(bss_009C36E8)) - 1;
    NFS_OBJ(bss_009C36E8) = static_cast<unsigned>(left);
    if (left > 0) { return; }

    Destroy_856340(At<void*>(table, 0x1c));
    ::nfs::memory::HeapFree(table);
    Global<void*>(NFS_AT(bss_009C36E4)) = nullptr;
    NFS_OBJ(bss_009C36E8) = 0;
}

// 0x00844710 -- take the slot that holds this key, or make one. A full table
// is made room in by dropping the slot that has gone longest untouched. The
// answer is the flag word with its top nibble cleared, or -2 when the slot is
// marked with 0x2000, or -1 when nothing is left of the word.
int Insert_844710(void* table, const void* key, void* function, void* context) {
    unsigned char* slot = nullptr;

    unsigned index = 0;
    while (index < At<unsigned>(table, 0x4)) {
        unsigned char* const candidate = &At<unsigned char>(table, 0x20 + index * 0x4c);
        if (SameKey(candidate, key)) {
            slot = candidate;
            break;
        }
        ++index;
    }

    if (slot != nullptr) {
        At<unsigned char>(slot, 0x43) =
            static_cast<unsigned char>(At<unsigned char>(table, 0x8) - 1);
    } else {
        const unsigned used = At<unsigned>(table, 0x4);
        if (used == At<unsigned>(table, 0x0)) {
            slot = &At<unsigned char>(table, 0x20 + PickWidest_844280(table) * 0x4c);
        } else {
            slot = &At<unsigned char>(table, 0x20 + used * 0x4c);
            At<unsigned>(table, 0x4) = used + 1;
        }
        MoveBytes(slot, key, 0x40);
        At<void*>(slot, 0x44) = function;
        At<void*>(slot, 0x48) = context;
        At<unsigned short>(slot, 0x40) = 0x8000u;
        const unsigned char age =
            static_cast<unsigned char>(At<unsigned char>(table, 0x8) - 1);
        At<unsigned char>(slot, 0x43) = age;
        At<unsigned char>(slot, 0x42) = age;
    }

    unsigned flags = At<unsigned short>(slot, 0x40);
    if ((flags & 0x2000u) != 0) { return -2; }
    flags &= 0xffff0fffu;
    return flags != 0 ? static_cast<int>(flags) : -1;
}

// 0x00844800 -- drop the slot that holds this key. The key itself is wiped and
// the flag word set back to 0x8000, which is what makes the slot free again.
int Remove_844800(void* table, const void* key) {
    unsigned index = 0;
    const unsigned used = At<unsigned>(table, 0x4);
    while (index < used) {
        unsigned char* const slot = &At<unsigned char>(table, 0x20 + index * 0x4c);
        if (SameKey(slot, key)) {
            At<unsigned short>(slot, 0x40) = 0x8000u;
            const unsigned char age =
                static_cast<unsigned char>(At<unsigned char>(table, 0x8) - 1);
            At<unsigned char>(slot, 0x43) = age;
            At<unsigned char>(slot, 0x42) = age;
            FillDwords(slot, 0, 0x10);
            return 1;
        }
        ++index;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// The channel registry: twenty-nine descriptors of twenty bytes hanging off
// the session at +0x1834. A descriptor is {table, pool, function, context}.
// Index 2 is the one that holds plain names; five through twenty-two hold
// records of 0xA0 bytes whose own name starts at +0x0C.
// ---------------------------------------------------------------------------

// 0x00844A50 -- build the table and the pool of one channel.
void* Take_844a50(void* session, int index, void* function, void* context) {
    void* const base = At<void*>(session, 0x1834);
    if (base == nullptr) { return nullptr; }
    if (index < 0 || index >= 0x1d) { return nullptr; }

    void* const slot = &At<char>(base, static_cast<unsigned>(index) * 0x14);
    At<void*>(slot, 0x8) = function;
    At<void*>(slot, 0xc) = context;
    ::nfs::StoreWord<void*>(slot, 0x0,
                            ::nfs::net::NetworkNameTable::Create(0x3e8, 0x7d0));
    At<void*>(slot, 0x4) =
        ::nfs::net::FilteredList::Create(0x64, 0x64, 0);
    ::nfs::leaf::StoreInto<0x34u>(At<void*>(slot, 0x4),
                                  At<unsigned>(slot, 0x0));
    return At<void*>(slot, 0x4);
}

// 0x00844BA0 -- add a record to a channel. Index 2 takes a bare name and keeps
// 0x244 bytes for it; the other channels take a record of 0xA0 bytes and key
// it by the name at its +0x0C. An entry that is already there is left alone.
int Add_844ba0(void* session, int index, const void* record) {
    unsigned char* const base =
        static_cast<unsigned char*>(At<void*>(session, 0x1834));
    if (index < 0 || index >= 0x1d) { return -1; }
    if (base == nullptr) { return -1; }

    void* const slot = base + static_cast<unsigned>(index) * 0x14;
    void* const table = At<void*>(slot, 0x0);
    if (table == nullptr) { return -1; }

    if (index == 2) {
        const char* const name = static_cast<const char*>(record);
        if (::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(At<void*>(base, 0x28)), name) != nullptr) {
            return 0;
        }
        void* const block = ::nfs::net::Alloc_78af00(0x244);
        FillDwords(block, 0, 0x91);
        char* const kept = &At<char>(block, 0x8);
        CopyText(kept, name);
        const unsigned cell = reinterpret_cast<unsigned>(::nfs::net::FilteredList::Append(
            static_cast<::nfs::net::FilteredList*>(At<void*>(base, 0x2c)), block));
        ::nfs::net::NetworkNameTable::Insert(
            ::nfs::net::NetworkNameTable::Borrow(At<void*>(base, 0x28)), kept, cell);
        return 1;
    }

    if (index < 5 || index > 0x16) { return -1; }
    if (::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(table), &At<char>(record, 0xc)) != nullptr) {
        return 0;
    }
    void* const block = ::nfs::net::Alloc_78af00(0xa0);
    MoveBytes(block, record, 0xa0);
    const unsigned cell = reinterpret_cast<unsigned>(::nfs::net::FilteredList::Append(
        static_cast<::nfs::net::FilteredList*>(At<void*>(slot, 0x4)), block));
    ::nfs::net::NetworkNameTable::Insert(
        ::nfs::net::NetworkNameTable::Borrow(At<void*>(slot, 0x0)), &At<char>(block, 0xc), cell);
    return 1;
}

// 0x00844CC0 -- drop the record a name stands for. The answer is 1 when one
// was dropped, 0 when the name was not there and -1 when the channel is not
// one that holds names.
int Drop_844cc0(void* session, int index, const char* name) {
    void* const base = At<void*>(session, 0x1834);
    if (index < 0 || index >= 0x1d) { return -1; }
    if (base == nullptr) { return -1; }

    void* const slot = &At<char>(base, static_cast<unsigned>(index) * 0x14);
    void* const table = At<void*>(slot, 0x0);
    if (table == nullptr) { return -1; }
    if (!((index >= 5 && index <= 0x16) || index == 2)) { return -1; }

    void* const record =
        ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(table), name);
    if (record == nullptr) { return 0; }

    ::nfs::net::NetworkNameTable::RemoveName(::nfs::net::NetworkNameTable::Borrow(At<void*>(slot, 0x0)), name);
    ::nfs::memory::HeapFree(reinterpret_cast<void*>(
        ::nfs::net::FilteredList::RemoveNode(::nfs::net::FilteredList::Borrow(At<void*>(slot, 0x4)), reinterpret_cast<::nfs::net::FilteredList::Node*>(record))));
    return 1;
}

// 0x00844E30 -- the first channel in the range that has no table yet. The
// bounds are clamped rather than refused, and the walk stops one short of the
// upper one.
int FirstFree_844e30(void* session, int from, int to) {
    void* const base = At<void*>(session, 0x1834);
    if (base == nullptr) { return -1; }
    if (from < 0) { from = 0; }
    if (to > 0x1d) { to = 0x1d; }
    if (from >= to) { return -1; }

    const unsigned char* slot = &At<unsigned char>(base, static_cast<unsigned>(from) * 0x14);
    for (int index = from; index < to; ++index) {
        if (At<unsigned>(slot, 0x0) == 0) { return index; }
        slot += 0x14;
    }
    return -1;
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00844E80 -- choose an entry of the pool. Two answers are gathered at once:
// the entry with the highest load still under the limit, and the entry with
// the lowest load of all. The first is preferred when there is one; the second
// is the answer when every entry is at or over the limit.
//
// The load is a percentage: the count at +0x10 against the capacity at +0x0C.
int Choose_844e80(void* session, int limit, unsigned mask, unsigned want,
                  const char* prefix, int fallback) {
    int best = -1;
    int underLimit = fallback;
    int lowest = fallback;
    int lowestLoad = 0x3e7;

    if (prefix == nullptr) { prefix = Text(NFS_AT(sharedZeroSentinel)); }

    void* const base = At<void*>(session, 0x1834);
    if (base == nullptr) { return fallback; }
    if (At<void*>(base, 0x0) == nullptr) { return fallback; }

    void* const pool = At<void*>(base, 0x4);
    ::nfs::net::Retain_83e460(
        pool, ::nfs::net::FilteredList::Refresh(static_cast<::nfs::net::FilteredList*>(pool)));
    int count = static_cast<int>(::nfs::net::FilteredList::CountVisible(::nfs::net::FilteredList::Borrow(pool)));
    if (count <= 0) { return lowest; }

    int index = 0;
    do {
        void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(
            base, 0x4)), index);
        if ((At<unsigned>(entry, 0x8) & mask) == want &&
            ::nfs::str::bytes::ComparePrefix(&At<char>(entry, 0x20), prefix,
                                        Length(prefix)) == 0) {
            const int load = At<int>(entry, 0x10) * 0x64 / At<int>(entry, 0xc);
            if (load < limit && load > best) {
                underLimit = index;
                best = load;
            }
            if (load < lowestLoad) {
                lowest = index;
                lowestLoad = load;
            }
        }
        count = static_cast<int>(::nfs::net::FilteredList::CountVisible(::nfs::net::FilteredList::Borrow(At<void*>(base, 0x4))));
        ++index;
    } while (index < count);

    return best >= 0 ? underLimit : lowest;
}

// 0x00845020 -- raise every channel that has a handler and a pool with
// something in it. The session's own state at +0x10 being 1 means it is not
// running yet and nothing is raised.
void NotifyAll_845020(void* session) {
    void* const base = At<void*>(session, 0x1834);
    if (base == nullptr) { return; }
    if (At<unsigned>(session, 0x10) == 1) { return; }

    unsigned char* slot = static_cast<unsigned char*>(base);
    for (int index = 0; index < 0x1d; ++index) {
        void* const table = At<void*>(slot, 0x0);
        void* const pool = At<void*>(slot, 0x4);
        void* const function = At<void*>(slot, 0x8);
        if (table != nullptr && function != nullptr &&
            ::nfs::net::FilteredList::Refresh(static_cast<::nfs::net::FilteredList*>(pool)) > 0) {
            unsigned notice[6];
            notice[0] = 0;
            notice[1] = 2;
            notice[2] = static_cast<unsigned>(index);
            notice[3] = 0;
            notice[4] = reinterpret_cast<unsigned>(pool);
            notice[5] = 0;
            At<void (*)(void*, unsigned*, void*)>(slot, 0x8)(session, notice,
                                                             At<void*>(slot, 0xc));
        }
        slot += 0x14;
    }
}

// 0x008450A0 -- a channel entry changed. Nothing is written and nobody is
// raised when both numbers are already what they are being set to; -1 for the
// second means "leave it alone". The text at +0x18 is the first number in
// decimal, which is what 0x0089D764 spells.
void Update_8450a0(void* session, int key, int value, int extra) {
    void* const base = At<void*>(session, 0x1834);
    if (base == nullptr) { return; }
    void* const table = At<void*>(base, 0x0);
    if (table == nullptr) { return; }

    void* const cell = ::nfs::net::NetworkNameTable::FindInteger(
        static_cast<const ::nfs::net::NetworkNameTable*>(table), key);
    if (cell == nullptr) { return; }
    void* const entry = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(cell));
    if (entry == nullptr) { return; }

    int second = extra;
    if (second == -1) { second = At<int>(entry, 0x14); }
    if (value == At<int>(entry, 0x10) && second == At<int>(entry, 0x14)) { return; }

    At<int>(entry, 0x10) = value;
    At<int>(entry, 0x14) = second;
    ::nfs::str::format::PrintfFormatter::PrintBuffer(
        &At<char>(entry, 0x18), Text(NFS_AT(rdata_0089D748, 0x1c)), value);
    ::nfs::net::FilteredList::Replace(static_cast<::nfs::net::FilteredList*>(At<void*>(base, 0x4)),
                                                             cell, entry);
    ::nfs::net::SessionChannelSlots::NotifyRecord(session, 0, entry, 0);
}

// 0x00846040 -- find `needle` inside `haystack` without regard to case. The
// walk does not stop when it matches: the original points the scan at the
// empty string of 0x00890978 instead, and the next step off it ends the loop
// because the four bytes there are zero. Reproduced as it stands, because
// where the scan lands is what the loop then reads.
char* CaseFind_846040(const char* haystack, const char* needle) {
    const char* found = nullptr;
    if (haystack == nullptr || *haystack == '\0') { return nullptr; }
    if (needle == nullptr || *needle == '\0') { return nullptr; }

    int (*const lower)(int) = ::nfs::runtime::LocaleCharacters::ToLower;
    const int head = lower(static_cast<unsigned char>(*needle));
    if (*haystack == '\0') { return nullptr; }

    const char* scan = haystack;
    for (;;) {
        if (lower(static_cast<unsigned char>(*scan)) == head) {
            const char* rest = needle + 1;
            bool matched = *rest == '\0';
            if (!matched) {
                const int delta = static_cast<int>(scan - needle);
                for (;;) {
                    const char here = *(rest + delta);
                    if (here == '\0') { break; }
                    if (lower(static_cast<unsigned char>(here)) !=
                        lower(static_cast<unsigned char>(*rest))) {
                        break;
                    }
                    ++rest;
                    if (*rest == '\0') {
                        matched = true;
                        break;
                    }
                }
            }
            if (matched) {
                found = scan;
                scan = Text(NFS_AT(sharedZeroSentinel));
            }
        }
        if (scan[1] == '\0') { break; }
        ++scan;
    }
    return const_cast<char*>(found);
}

// 0x00856340 -- tear the channel down: the socket, then every message still
// queued on the list at +0x30, then the lock at +0x0C.
void Destroy_856340(void* self) {
    if (self == nullptr) { return; }
    ::nfs::net::SocketRecordPrefix::Close(reinterpret_cast<::nfs::net::SocketRecordPrefix*>(At<void*>(self, 0x0)));
    while (At<void*>(self, 0x30) != nullptr) {
        void* const message = At<void*>(self, 0x30);
        At<void*>(self, 0x30) = At<void*>(message, 0x0);
        ::nfs::memory::HeapFree(message);
    }
    ::nfs::net::SessionLock::Destroy(&At<char>(self, 0xc));
    ::nfs::memory::HeapFree(self);
}

// 0x0085A7A0 -- fold new material into the thirty-two byte state. Anything
// that long or longer replaces it outright; a shorter run is exclusive-ored
// in and wraps round the state as often as it needs to.
void Mix_85a7a0(unsigned char* state, const unsigned char* data,
                unsigned length) {
    if (length >= 0x20) {
        MoveBytes(state, data, 0x20);
        return;
    }
    unsigned at = 0;
    for (unsigned index = 0; index < length; ++index) {
        state[at] = static_cast<unsigned char>(state[at] ^ data[index]);
        at = (at + 1) & 0x1f;
    }
}

// 0x0085AC40 -- how much of a block is left once the header is off. A stream
// with no cipher, or a cipher with no key, keeps its length; anything shorter
// than the eight-byte header keeps it too, because there is nothing to take.
int Payload_85ac40(const void* self, int length) {
    if (At<void*>(self, 0x0) == nullptr) { return length; }
    if (At<void*>(self, 0x4) == nullptr) { return length; }
    if (length < 8) { return length; }
    return length - 8;
}

// 0x0085AC70 -- the same question the other way about: how much room a block
// of this length will want once the header is on.
int Reserve_85ac70(const void* self, int length) {
    if (At<void*>(self, 0x0) != nullptr) { return length + 8; }
    return length;
}

// 0x0085AD10 -- run the stream cipher over a block, using the state that
// hangs at +0x10A. A stream with nothing at +0x00 has no cipher and the block
// is left as it stands. The original reaches the worker by a tail jump.
void Encrypt_85ad10(void* self, unsigned char* data, int length) {
    if (At<void*>(self, 0x0) == nullptr) { return; }
    ::nfs::net::StreamCipherState::Transform(&At<char>(self, 0x10a), data, length);
}

// 0x0085B360 -- add two long numbers held as sixteen-bit limbs, most
// significant first. The count arrives in eax and the answer buffer on the
// stack; what comes back is the carry out of the top limb.

// 0x0085B3B0 -- and their difference, in the same order. The subtrahend
// arrives in eax and the count in ecx; what comes back is the borrow.

// 0x0085B5D0 -- turn a run of bytes into sixteen-bit limbs, most significant
// first, right-aligned in the room the caller gives. The count of bytes
// arrives in eax, the buffer in edx and the room in ecx; a room of less than
// nothing means "as many limbs as the bytes need". The answer is that count.

// ------------------------------------------------------------- once not taken
//
// Three bodies of this band were once left to the original; all are replaced
// since: 0x00841220 (it hands the session to 0x00841010 in edi) in
// net/sessionopen.cpp, 0x0085FF80 in dead/writewidechar.cpp, and 0x0085AF60
// (the destination in edi, live on entry) in transport/network_sha1_state.cpp.

// ---------------------------------------------------------------------------
// The replacements, in address order.
// ---------------------------------------------------------------------------

NFS_BIND_CODE(0x00840db0, nfs::sweep49::Attach_840db0);
NFS_DIAGNOSTIC_CODE(0x00840db0, nfs::sweep49::Attach_840db0);
NFS_BIND_CODE(0x00840ec0, nfs::sweep49::FindEntry_840ec0);
NFS_DIAGNOSTIC_CODE(0x00840ec0, nfs::sweep49::FindEntry_840ec0);
NFS_BIND_CODE(0x00842b40, nfs::sweep49::Next_842b40);
NFS_DIAGNOSTIC_CODE(0x00842b40, nfs::sweep49::Next_842b40);
NFS_BIND_CODE(0x00844150, nfs::sweep49::Step_844150);
NFS_DIAGNOSTIC_CODE(0x00844150, nfs::sweep49::Step_844150);
NFS_BIND_CODE(0x00844280, nfs::sweep49::PickWidest_844280);
NFS_DIAGNOSTIC_CODE(0x00844280, nfs::sweep49::PickWidest_844280);
NFS_BIND_CODE(0x008443d0, nfs::sweep49::Release_8443d0);
NFS_DIAGNOSTIC_CODE(0x008443d0, nfs::sweep49::Release_8443d0);
NFS_BIND_CODE(0x00844710, nfs::sweep49::Insert_844710);
NFS_DIAGNOSTIC_CODE(0x00844710, nfs::sweep49::Insert_844710);
NFS_BIND_CODE(0x00844800, nfs::sweep49::Remove_844800);
NFS_DIAGNOSTIC_CODE(0x00844800, nfs::sweep49::Remove_844800);
NFS_BIND_CODE(0x00844a50, nfs::sweep49::Take_844a50);
NFS_DIAGNOSTIC_CODE(0x00844a50, nfs::sweep49::Take_844a50);
NFS_BIND_CODE(0x00844ba0, nfs::sweep49::Add_844ba0);
NFS_DIAGNOSTIC_CODE(0x00844ba0, nfs::sweep49::Add_844ba0);
NFS_BIND_CODE(0x00844cc0, nfs::sweep49::Drop_844cc0);
NFS_DIAGNOSTIC_CODE(0x00844cc0, nfs::sweep49::Drop_844cc0);
NFS_BIND_CODE(0x00844e30, nfs::sweep49::FirstFree_844e30);
NFS_DIAGNOSTIC_CODE(0x00844e30, nfs::sweep49::FirstFree_844e30);
NFS_BIND_CODE(0x00844e80, nfs::sweep49::Choose_844e80);
NFS_DIAGNOSTIC_CODE(0x00844e80, nfs::sweep49::Choose_844e80);
NFS_BIND_CODE(0x00845020, nfs::sweep49::NotifyAll_845020);
NFS_DIAGNOSTIC_CODE(0x00845020, nfs::sweep49::NotifyAll_845020);
NFS_BIND_CODE(0x008450a0, nfs::sweep49::Update_8450a0);
NFS_DIAGNOSTIC_CODE(0x008450a0, nfs::sweep49::Update_8450a0);
NFS_BIND_CODE(0x00846040, nfs::sweep49::CaseFind_846040);
NFS_DIAGNOSTIC_CODE(0x00846040, nfs::sweep49::CaseFind_846040);
NFS_BIND_CODE(0x00856340, nfs::sweep49::Destroy_856340);
NFS_DIAGNOSTIC_CODE(0x00856340, nfs::sweep49::Destroy_856340);
NFS_BIND_CODE(0x0085a7a0, nfs::sweep49::Mix_85a7a0);
NFS_DIAGNOSTIC_CODE(0x0085a7a0, nfs::sweep49::Mix_85a7a0);
NFS_BIND_CODE(0x0085ac40, nfs::sweep49::Payload_85ac40);
NFS_DIAGNOSTIC_CODE(0x0085ac40, nfs::sweep49::Payload_85ac40);
NFS_BIND_CODE(0x0085ac70, nfs::sweep49::Reserve_85ac70);
NFS_DIAGNOSTIC_CODE(0x0085ac70, nfs::sweep49::Reserve_85ac70);
NFS_BIND_CODE(0x0085ad10, nfs::sweep49::Encrypt_85ad10);
NFS_DIAGNOSTIC_CODE(0x0085ad10, nfs::sweep49::Encrypt_85ad10);

}  // namespace nfs::sweep49
