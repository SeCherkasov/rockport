#include "game/net/legacy/cweboffer.h"
#include "game/string/formatting/formatter.h"
#include "game/net/transport/socketrecordprefix.h"
#include "game/net/transport/transport_stream.h"
#include "game/net/sessions/channel_record_table.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/containers/record_cell.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/string/escaped_fields.h"
#include "game/memory/allocation/network_heap.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/transport/session_lock.h"
#include "game/string/byte_string.h"
#include "game/string/numbers/integer_parser.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/net/transport/network_word_order.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/win32/strmtrap.h"
#include "game/net/save/realmciface_memcardinterfaceimpl.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Reset_851aa0(void* record);;
using Reset_851aa0Fn = int(void* record);;
}  // namespace nfs::net


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void TearDownSession_847850(void* session);
}  // namespace nfs::audio
namespace nfs::net {
void NFS_THISCALL ProcessFindEntries_7f492d(void* self, unsigned);
void NFS_THISCALL ProcessSetAutosave_7f4b65(void* self, unsigned);
void NFS_THISCALL Reset_7f4869(void* self, unsigned);
void NFS_THISCALL Tick_83f200(void* self);
void* Alloc_78af00(unsigned size);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::sweep11 {
void NFS_THISCALL ResetSeven_f3d26(void* self);
}  // namespace nfs::sweep11
namespace nfs::sweep49 {
char* CaseFind_846040(const char* haystack, const char* needle);
}  // namespace nfs::sweep49
namespace nfs::video {
void NFS_THISCALL ReleaseHeld_7f5c07(void* self);
}  // namespace nfs::video

namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// A string that lives in the image, named by its address as the original
// pushes it.
const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// The event 0x00848C80 hands its listener: kind, state, a zero, two words
// the original leaves as they were on the stack, and a trailing zero.
struct Event848c80 {
    unsigned kind;
    unsigned state;
    unsigned zero;
    unsigned unset[2];
    unsigned tail;
};

}  // namespace

// 0x0083F3A0, 117 bytes. Driver callback registered by 0x0083F4D1: take the
// connection from driver +0x44 and try its lock at +0x1A0 (0x0084BD10). On
// success refresh it (0x0083F200) and, when +0x198 and +0x1D0 are positive
// and a handler sits at +0x1CC, clear +0x1D0 and call the handler with
// (+0x1C8, 1); then release the lock (0x0084BDF0), whose answer stays in eax.
// When the lock is busy, count the miss in +0x1C4 and answer the new count.
// cdecl, `ret`.
int Poll_83f3a0(void* driver) {
    using TryFn = int(void*);
    using RefreshFn = void NFS_THISCALL(void*);
    using HandlerFn = void(unsigned, int);
    using ReleaseFn = int(void*);

    void* const self = At<void*>(driver, 0x44);
    void* const lock = static_cast<unsigned char*>(self) + 0x1a0;
    if (::nfs::net::SessionLock::TryAcquire(lock) == 0) {
        const int misses = At<int>(self, 0x1c4) + 1;
        At<int>(self, 0x1c4) = misses;
        return misses;
    }
    ::nfs::Named<RefreshFn>(&::nfs::net::Tick_83f200)(self);
    if (At<int>(self, 0x198) > 0) {
        HandlerFn* const handler = At<HandlerFn*>(self, 0x1cc);
        if (handler != nullptr && At<int>(self, 0x1d0) > 0) {
            const unsigned context = At<unsigned>(self, 0x1c8);
            At<int>(self, 0x1d0) = 0;
            handler(context, 1);
        }
    }
    return __builtin_bit_cast(int, ::nfs::net::SessionLock::Release(lock));
}

// 0x00842A20, 235 bytes. Build the web-offer command for `url` into the
// buffer at +0x0 (capacity +0x4): a URL that starts with "http://" or
// "https://" (0x007C9470 with 7 and 8, `je` to 0x00842AD0) becomes a URL-GET
// command (0x008C6AC8); one
// carrying "%{*" (0x00846040) gets the URL-FAKE command (0x008C6AFC) with
// the URL copied after its terminator and the last byte cleared; any other
// is copied as it stands when shorter than the capacity (inline strlen and
// strcpy loops at 0x00842AA4). Then hand the buffer to 0x008421C0 with
// "startup" and keep its answer at +0x1210, the buffer itself when zero;
// +0x8 cleared. Answers 0x008421C0's result, which CWebOffer::Start reads.
// cdecl, `ret`.
int Compose_842a20(void* offer, const char* url) {
    using FindFn = char*(const char*, const char*);

    At<char*>(offer, 0)[0] = '\0';
    ::nfs::StoreWord<int>(offer, 0x1210, 0);
    if (::nfs::str::bytes::ComparePrefix(url, Text(NFS_AT(rdata_008C6B40)), 7) ==
            0 ||
        ::nfs::str::bytes::ComparePrefix(url, Text(NFS_AT(rdata_008C6B34)), 8) ==
            0) {
        ::nfs::str::format::PrintfFormatter::PrintBuffer(At<char*>(offer, 0),
                                              Text(NFS_AT(rdata_008C6AC8)), url);
    } else if (::nfs::Named<FindFn>(&::nfs::sweep49::CaseFind_846040)(url, Text(NFS_AT(rdata_008C6AFC, 0x34))) !=
               nullptr) {
        const int length = ::nfs::str::format::PrintfFormatter::PrintBuffer(
            At<char*>(offer, 0), Text(NFS_AT(rdata_008C6AFC)));
        ::nfs::str::bytes::CopyPadded(
            At<char*>(offer, 0) + length + 1, url,
            At<unsigned>(offer, 4) - length - 1);
        At<char*>(offer, 0)[At<unsigned>(offer, 4) - 1] = '\0';
    } else if (::nfs::TextLength(url) < At<unsigned>(offer, 4)) {
        ::nfs::CopyText(At<char*>(offer, 0), url);
    }
    const int started = __builtin_bit_cast(int, reinterpret_cast<unsigned>(::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(offer), At<char*>(offer, 0), Text(NFS_AT(rdata_008C6A80)))));
    ::nfs::StoreWord<int>(offer, 0x1210, started);
    At<unsigned char>(offer, 0x8) = 0;
    if (started == 0) {
        At<char*>(offer, 0x1210) = At<char*>(offer, 0);
    }
    return started;
}

// 0x00843610, 193 bytes. Look up resource `name` in the offer's command
// text and fill a four-word record (`record`, or a local one when null):
// both pointers +0x121C/+0x1220 differing means a split is open, and the
// byte at +0x1220 is set to '%' for the search and cleared after. For a
// name that is present, non-empty and not starting with '$', find it
// (0x008421C0 from the text at +0x0) and then "$rsrc" after it; with both
// found, word 0 = the TYPE field (0x0083A670) read as a number (0x0083B110,
// fallback 0), word 1 = hex number at rsrc+2 (0x0085E770, base 16),
// word 2 = the name hit, word 3 = rsrc+0xC. Answers word 0. cdecl, `ret`.
int Resource_843610(void* offer, unsigned* record, const char* name) {
    // Decode the escaped four-byte type; the other seats keep their values.

    unsigned local[4];
    unsigned* const out = record != nullptr ? record : local;
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
    if (At<char*>(offer, 0x121c) != At<char*>(offer, 0x1220)) {
        *At<char*>(offer, 0x1220) = '%';
    }
    if (name != nullptr && name[0] != '\0' && name[0] != '$') {
        char* const hit = ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(offer), At<char*>(offer, 0), name);
        char* const rsrc =
            ::nfs::net::CWebOffer::FindMarker(
            static_cast<::nfs::net::CWebOffer*>(offer), hit, Text(NFS_AT(rdata_008C6A40)));
        if (hit != nullptr && rsrc != nullptr) {
            char* const type =
                const_cast<char*>(::nfs::net::ParameterLookup::Find(reinterpret_cast<const char*>(hit), Text(NFS_AT(rdata_008B6F04))));
            out[0] = static_cast<unsigned>(
                ::nfs::str::ReadEscapedQuad(type, 0));
            out[2] = reinterpret_cast<unsigned>(hit);
            const char* end;
            out[1] = ::nfs::str::numbers::IntegerParser::Parse(rsrc + 2, &end, 16, 0);
            out[3] = reinterpret_cast<unsigned>(rsrc + 0xc);
        }
    }
    if (At<char*>(offer, 0x121c) != At<char*>(offer, 0x1220)) {
        *At<char*>(offer, 0x1220) = '\0';
    }
    return static_cast<int>(out[0]);
}

// 0x008477D0, 128 bytes. Set a session up: copy `name` into +0x4E8 (at
// most 0x40, 0x0083A630), clear +0x1B0, and read up to four two-letter
// codes from `codes`: each pair whose both bytes are at least 'a' (signed
// `jl` at 0x00847804/0x0084780B) becomes the word (first << 8) | second at
// +0x52C + 2*i, and the count of accepted pairs goes to +0x528. Stores
// `first` at +0x20 and `second` at +0x1A8; answers zero. The third
// argument is not read. cdecl, `ret`.
int Setup_8477d0(void* session, const char* name, unsigned, const char* codes,
                 unsigned first, unsigned second) {
    ::nfs::str::bytes::CopyTerminated(
        static_cast<char*>(session) + 0x4e8, 0x40, name);
    At<unsigned>(session, 0x1b0) = 0;
    const signed char* const letters =
        reinterpret_cast<const signed char*>(codes);
    int count = 0;
    for (; count < 4; ++count) {
        const signed char high = letters[count * 2];
        const signed char low = letters[count * 2 + 1];
        if (high < 0x61 || low < 0x61) {
            break;
        }
        At<unsigned short>(session, 0x52c + count * 2) =
            static_cast<unsigned short>((high << 8) | low);
    }
    At<int>(session, 0x528) = count;
    At<unsigned>(session, 0x20) = first;
    At<unsigned>(session, 0x1a8) = second;
    return 0;
}

// 0x00848C80, 215 bytes. Drop a session's connection: release the object at
// +0x8 through its own field +0xC (flat, object first) and clear +0x8; send
// "CSID" with an empty text (0x008521B0, length -1) on the link at +0xC and
// close it (0x00851AA0). A session in state 5 moves to 6 and tells the
// listener at +0x8E8 ('conn', 6); any non-zero state then drops to 0 and
// the listener, reread, hears ('conn', 0). Tear the store down (0x00847850)
// and forget the listener when +0x1A8 is clear. Answers zero. cdecl, `ret`.
int Disconnect_848c80(void* session) {
    using ReleaseFn = void(void*);
    using CloseFn = int (void*);
    using ListenerFn = void(void*, Event848c80*, unsigned);
    using TearDownFn = void(void*);

    void* const object = At<void*>(session, 0x8);
    if (object != nullptr) {
        At<ReleaseFn*>(object, 0xc)(object);
        At<void*>(session, 0x8) = nullptr;
    }
    OutgoingMessageStream::Append(OutgoingMessageStream::Borrow(At<void*>(session, 0xc)), 0x44495343u,
                                        0, Text(NFS_AT(sharedZeroSentinel)), -1);
    ::nfs::Named<::nfs::net::Reset_851aa0Fn>(&::nfs::net::Reset_851aa0)(At<void*>(session, 0xc));

    Event848c80 event;
    if (At<int>(session, 0x10) == 5) {
        At<int>(session, 0x10) = 6;
        ListenerFn* const listener = At<ListenerFn*>(session, 0x8e8);
        if (listener != nullptr) {
            event.state = 6;
            event.kind = 0x636f6e6eu;
            event.zero = 0;
            event.tail = 0;
            listener(session, &event, At<unsigned>(session, 0x8e4));
        }
    }
    if (At<int>(session, 0x10) != 0) {
        At<int>(session, 0x10) = 0;
        ListenerFn* const listener = At<ListenerFn*>(session, 0x8e8);
        if (listener != nullptr) {
            event.kind = 0x636f6e6eu;
            event.state = 0;
            event.zero = 0;
            event.tail = 0;
            listener(session, &event, At<unsigned>(session, 0x8e4));
        }
    }
    ::nfs::Named<TearDownFn>(&::nfs::audio::TearDownSession_847850)(session);
    if (At<void*>(session, 0x1a8) == nullptr) {
        At<void*>(session, 0x8e8) = nullptr;
    }
    return 0;
}

// 0x00851AE0, 170 bytes. Open a socket record on `address`:`port`: refuse
// (-1) when +0x0 already holds one; free the buffer at +0x7C (0x0078AF60);
// fill the sockaddr at +0x4 (zeroed four words, family 2, address through
// 0x0083FA70 at +0x8, port through 0x0083FA50 at +0x6); create the socket
// (0x00859B60) into +0x0, bind it (0x00859C50, 0x10 bytes) and set it
// non-blocking (0x00859E30 with 2), answering -1 on any failure. Marks
// +0x5C = 1, clears +0x60 and the word +0x8E, answers zero. cdecl, `ret`.
int Open_851ae0(void* record, unsigned address, unsigned port) {
    using ModeFn = int(void*, int);

    if (At<void*>(record, 0) != nullptr) {
        return -1;
    }
    void* const buffer = At<void*>(record, 0x7c);
    if (buffer != nullptr) {
        ::nfs::memory::HeapFree(buffer);
        At<void*>(record, 0x7c) = nullptr;
    }
    // The original zeroes four words and then stores the family word; the
    // first word is written here as its two halves so that each offset
    // keeps one type.
    At<unsigned short>(record, 0x6) = 0;
    At<unsigned>(record, 0x8) = 0;
    At<unsigned>(record, 0xc) = 0;
    At<unsigned>(record, 0x10) = 0;
    At<unsigned short>(record, 0x4) = 2;
    At<unsigned>(record, 0x8) = NetworkWordOrder::Reverse32(address);
    At<unsigned short>(record, 0x6) =
        NetworkWordOrder::Reverse16(static_cast<unsigned short>(port));
    void* const socket = TransportStream::Create();
    At<void*>(record, 0) = socket;
    if (socket == nullptr) {
        return -1;
    }
    if (SocketRecordPrefix::ReopenBound(
            reinterpret_cast<SocketRecordPrefix**>(socket),
            static_cast<unsigned char*>(record) + 4, 0x10) < 0) {
        return -1;
    }
    if (::nfs::CodeAt<ModeFn>(0x00859e30u)(At<void*>(record, 0), 2) < 0) {
        return -1;
    }
    At<int>(record, 0x5c) = 1;
    At<int>(record, 0x60) = 0;
    At<unsigned short>(record, 0x8e) = 0;
    return 0;
}

// 0x008538A0, 235 bytes. Take a record from `packet` into the current
// channel: with the channel +0x1894 within 5..0x16 and its table present
// (0x00844A30), decode a fresh 0xA0-byte record (0x0078AF00, 0x008457B0
// with +0x15A8) and look its key at +0xC up (0x00852E60). A miss enters it
// into the channel pool (0x00844A10, 0x0083E220) and the table
// (0x00852DA0), value 1; a hit copies it over the pooled entry (`rep movs`
// of 0x28 words), touches the pool (0x0083E290), frees the fresh copy
// (0x0078AF20), value 0. Either way the listener hears it (0x00844FB0).
// Answers what is left in eax: the channel when out of range, zero without
// a table, else 0x00844FB0's answer. cdecl, `ret`.
int Take_8538a0(void* session, void* packet) {
    using AllocateFn = void*(unsigned);
    using DecodeFn = void(void*, void*, void*);

    const int channel = At<int>(session, 0x1894);
    if (channel < 5 || channel > 0x16) {
        return channel;
    }
    void* const table = ::nfs::net::ChannelRecordTable::KeyTable(session, channel);
    if (table == nullptr) {
        return 0;
    }
    void* fresh = ::nfs::Named<AllocateFn>(&::nfs::net::Alloc_78af00)(0xa0);
    ::nfs::CodeAt<DecodeFn>(0x008457b0u)(
        fresh, packet, static_cast<unsigned char*>(session) + 0x15a8);
    void* const pool = ::nfs::net::ChannelRecordTable::MemberList(
        session, At<int>(session, 0x1894));
    void* const key = static_cast<unsigned char*>(fresh) + 0xc;
    void* const hit = ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(table), static_cast<const char*>(key));
    unsigned added;
    if (hit == nullptr) {
        void* const cell = ::nfs::net::FilteredList::Append(static_cast<::nfs::net::FilteredList*>(pool), fresh);
        NetworkNameTable::Insert(NetworkNameTable::Borrow(table),
            static_cast<const char*>(key), reinterpret_cast<unsigned>(cell));
        added = 1;
    } else {
        void* const entry = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(hit));
        ::nfs::CopyWords(entry, fresh, 0x28);
        ::nfs::net::FilteredList::Replace(static_cast<::nfs::net::FilteredList*>(pool), hit, entry);
        ::nfs::memory::HeapFree(fresh);
        fresh = entry;
        added = 0;
    }
    return static_cast<int>(::nfs::net::SessionChannelSlots::NotifyRecord(
        session, At<int>(session, 0x1894), fresh, added));
}

// 0x00853DD0, 193 bytes. The same take as 0x008538A0 for channel 0x17:
// with its table present (0x00844A30), decode a fresh 0xD4-byte record
// (0x0078AF00, 0x00845150), look its key at +0x28 up; a miss enters it into
// the pool (0x00844A10, 0x0083E220) and the table (0x00852DA0), value 1; a
// hit copies it over the pooled entry (`rep movs` of 0x35 words), touches
// the pool (0x0083E290) and frees the copy (0x0078AF20), value 0. The
// listener hears it (0x00844FB0). Answers zero without a table, else
// 0x00844FB0's answer. cdecl, `ret`.
int TakeKeyed_853dd0(void* session, void* packet) {
    using AllocateFn = void*(unsigned);
    using DecodeFn = void(void*, void*);

    void* const table = ::nfs::net::ChannelRecordTable::KeyTable(session, 0x17);
    if (table == nullptr) {
        return 0;
    }
    void* fresh = ::nfs::Named<AllocateFn>(&::nfs::net::Alloc_78af00)(0xd4);
    ::nfs::CodeAt<DecodeFn>(0x00845150u)(fresh, packet);
    void* const pool = ::nfs::net::ChannelRecordTable::MemberList(session, 0x17);
    void* const key = static_cast<unsigned char*>(fresh) + 0x28;
    void* const hit = ::nfs::net::NetworkNameTable::FindName(::nfs::net::NetworkNameTable::Borrow(table), static_cast<const char*>(key));
    unsigned added;
    if (hit == nullptr) {
        void* const cell = ::nfs::net::FilteredList::Append(static_cast<::nfs::net::FilteredList*>(pool), fresh);
        NetworkNameTable::Insert(NetworkNameTable::Borrow(table),
            static_cast<const char*>(key), reinterpret_cast<unsigned>(cell));
        added = 1;
    } else {
        void* const entry = ::nfs::net::RecordCell::Read(::nfs::net::RecordCell::Borrow(hit));
        ::nfs::CopyWords(entry, fresh, 0x35);
        ::nfs::net::FilteredList::Replace(static_cast<::nfs::net::FilteredList*>(pool), hit, entry);
        ::nfs::memory::HeapFree(fresh);
        fresh = entry;
        added = 0;
    }
    return static_cast<int>(::nfs::net::SessionChannelSlots::NotifyRecord(session, 0x17, fresh, added));
}

// 0x00853EA0, 199 bytes. Apply a user line to the four 0xD4-byte user
// slots at +0x1D48: the id is field "I" (0x0083A670, 0x0083ABC0 with
// fallback 0). With field "N" present, pick the slot holding the id, or
// else the last empty one scanned, and decode the line into it (0x00845150);
// without it, clear the slot holding the id (`rep stos` of 0x35 words).
// Then dispatch 'uset' (0x008405D0 with 0, 4, `carried`, the line) and
// answer its eax. cdecl, `ret`.
int ApplyUser_853ea0(void* session, char* fields, unsigned carried) {
    using NumberFn = int(const char*, int);
    using DecodeFn = void(void*, char*);

    const int id = ::nfs::Named<NumberFn>(&::nfs::str::ParseInt)(
        const_cast<char*>(::nfs::net::ParameterLookup::Find(reinterpret_cast<const char*>(fields), Text(NFS_AT(rdata_008B6FE0, 0x8)))), 0);
    unsigned char* const slots = static_cast<unsigned char*>(session) + 0x1d48;
    if (const_cast<char*>(::nfs::net::ParameterLookup::Find(reinterpret_cast<const char*>(fields), Text(NFS_AT(rdata_008B6F04, 0x8)))) !=
        nullptr) {
        int chosen = -1;
        for (int index = 0; index < 4; ++index) {
            const int held = At<int>(slots, index * 0xd4);
            if (held == 0) {
                chosen = index;
            }
            if (held == id) {
                chosen = index;
                break;
            }
        }
        if (chosen != -1) {
            ::nfs::CodeAt<DecodeFn>(0x00845150u)(slots + chosen * 0xd4,
                                                  fields);
        }
    } else {
        for (int index = 0; index < 4; ++index) {
            if (At<int>(slots, index * 0xd4) == id) {
                ::nfs::FillWords(slots + index * 0xd4, 0, 0x35);
                break;
            }
        }
    }
    return __builtin_bit_cast(int, ::nfs::net::SessionRequestQueue::Dispatch(
        static_cast<::nfs::net::SessionRequestQueue*>(session), 0u, 4,
        0x75736574u, carried, reinterpret_cast<unsigned>(fields)));
}

// 0x00855020, 147 bytes. Create a connection record: size at least 0x1000;
// make a socket (0x00859B60), a buffer of `size` bytes and a 0x658-byte
// record (both 0x0078AF30). With all three, zero the record (`rep stos` of
// 0x196 words) and fill socket +0x0, buffer +0x628, size +0x62C, timeout
// 30000 at +0x644. Otherwise close the socket when there was one
// (0x00859BA0) and free the buffer (0x0078AF60); the record pointer is
// answered either way, as the original leaves it in eax. cdecl, `ret`.
void* Create_855020(int size) {
    using AllocateFn = void*(int);

    if (size < 0x1000) {
        size = 0x1000;
    }
    void* const socket = TransportStream::Create();
    void* const buffer = ::nfs::memory::AllocateNetworkBlock(size);
    void* const record = ::nfs::memory::AllocateNetworkBlock(0x658);
    if (socket != nullptr) {
        if (buffer != nullptr && record != nullptr) {
            ::nfs::FillWords(record, 0, 0x196);
            At<unsigned>(record, 0x60c) = 0;
            At<void*>(record, 0) = socket;
            At<void*>(record, 0x628) = buffer;
            At<int>(record, 0x62c) = size;
            At<int>(record, 0x644) = 30000;
            return record;
        }
        TransportStream::Destroy(socket);
    }
    if (buffer != nullptr) {
        ::nfs::memory::HeapFree(buffer);
    }
    return record;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0083f3a0, nfs::net::Poll_83f3a0);
NFS_DIAGNOSTIC_CODE(0x0083f3a0, nfs::net::Poll_83f3a0);
NFS_BIND_CODE(0x00842a20, nfs::net::Compose_842a20);
NFS_DIAGNOSTIC_CODE(0x00842a20, nfs::net::Compose_842a20);
NFS_BIND_CODE(0x00843610, nfs::net::Resource_843610);
NFS_DIAGNOSTIC_CODE(0x00843610, nfs::net::Resource_843610);
NFS_BIND_CODE(0x008477d0, nfs::net::Setup_8477d0);
NFS_DIAGNOSTIC_CODE(0x008477d0, nfs::net::Setup_8477d0);
NFS_BIND_CODE(0x00848c80, nfs::net::Disconnect_848c80);
NFS_DIAGNOSTIC_CODE(0x00848c80, nfs::net::Disconnect_848c80);
NFS_BIND_CODE(0x00851ae0, nfs::net::Open_851ae0);
NFS_DIAGNOSTIC_CODE(0x00851ae0, nfs::net::Open_851ae0);
NFS_BIND_CODE(0x008538a0, nfs::net::Take_8538a0);
NFS_DIAGNOSTIC_CODE(0x008538a0, nfs::net::Take_8538a0);
NFS_BIND_CODE(0x00853dd0, nfs::net::TakeKeyed_853dd0);
NFS_DIAGNOSTIC_CODE(0x00853dd0, nfs::net::TakeKeyed_853dd0);
NFS_BIND_CODE(0x00853ea0, nfs::net::ApplyUser_853ea0);
NFS_DIAGNOSTIC_CODE(0x00853ea0, nfs::net::ApplyUser_853ea0);
NFS_BIND_CODE(0x00855020, nfs::net::Create_855020);
NFS_DIAGNOSTIC_CODE(0x00855020, nfs::net::Create_855020);
