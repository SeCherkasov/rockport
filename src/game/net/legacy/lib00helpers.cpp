#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/time/clock.h"
#include "game/string/string.h"
#include "game/net/sessions/reporting_sessions.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/legacy/cwebofferug2.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
int PutPromo_843f10(void* handle, void* record);;
using PutPromo_843f10Fn = int(void* handle, void* record);;
}  // namespace nfs::net
namespace nfs::sweep49 {
void WriteBilling_843c60(void* parser, const void* record);;
using WriteBilling_843c60Fn = void(void* parser, const void* record);;
}  // namespace nfs::sweep49

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void RewriteActionLine_842cf0(void* buffer, int index);
}  // namespace nfs::audio
namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend
namespace nfs::net {
void NFS_THISCALL CountRecordKinds_78c9e0(void* self);
void NFS_THISCALL CountThrees_78c490(void* self);
void NFS_THISCALL DeliverHttp_78d370(void* self);
void NFS_THISCALL DrainIfFilled_78c580(void* self);
void NFS_THISCALL Refresh_78d330(void* self);
void NFS_THISCALL Refresh_78d3c0(void* self);
void ParseForm_8438f0(void* document, void* record);
void* Refresh_83f560(void* link);
}  // namespace nfs::net
namespace nfs::race {
void NFS_THISCALL SetOffset_735860(void* self, unsigned stamp);
}  // namespace nfs::race
namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str
namespace nfs::sweep49 {
void ReadOffer_843dd0(void* parser, void* out);
}  // namespace nfs::sweep49
namespace nfs::time {
long double TickerDifference_45ce70(unsigned start, unsigned end);
}  // namespace nfs::time
namespace nfs::world {
void NFS_THISCALL StepSlot_75f4f0(void* self, unsigned index, void* stream, unsigned flags);
}  // namespace nfs::world


// Bodies of EA library unit 00 that have no file of their own yet.

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// A thiscall body with no stack words and a bare `ret`.
using Plain7808c0Fn = void NFS_THISCALL(void* self);

// Import slots 0x0089009C EnterCriticalSection and 0x008900A0
// LeaveCriticalSection: stdcall, one word.
using Section78b190Fn = void NFS_STDCALL(void* section);
// 0x0045CE40 bGetTicker: cdecl, no words.
// 0x0045CE70 bGetTickerDifference: cdecl, two words, the answer in st(0).
using Span78b190Fn = long double(unsigned start, unsigned end);

}  // namespace

// 0x0078B190, 118 bytes. With a non-null first argument: takes the mutex at
// 0x009B42B8 (0x007EC1BD) and the critical section at 0x009B42D4, then
// pumps 0x006DF8E0 until the ticker span since entry times [0x00890D60]
// is strictly greater than [0x0089096C] (`test ah,0x41; jne` at
// 0x0078B1E6 loops on "not greater", NaN included) or a millionth round
// has passed, and releases both. The second word is not read. Stdcall,
// `ret 0x8`.
void NFS_THISCALL Drain_78b190(void* /*self*/, void* wanted, void* /*unused*/) {
    if (wanted == nullptr) {
        return;
    }
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B42B8));
    void* const section = reinterpret_cast<void*>(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(section);
    const unsigned start = ::nfs::time::ReadTicker();
    int round = 0;
    for (;;) {
        ::nfs::CodeAt<void()>(0x006df8e0u)();
        const unsigned now = ::nfs::time::ReadTicker();
        const long double span =
            ::nfs::Named<Span78b190Fn>(&::nfs::time::TickerDifference_45ce70)(start, now) *
            static_cast<long double>(Global<const float>(NFS_AT(earlySharedFloat0p001)));
        ++round;
        if (round > 1000000) {
            break;
        }
        if (span > static_cast<long double>(
                       Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))) {
            break;
        }
    }
    ::nfs::platform::InterlockedDecrement(section);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
// 0x00837690: cdecl, two words -- a record lookup.
using Lookup78c7c0Fn = void*(void* holder, const void* key);
// 0x00837220: cdecl, two words.
// 0x0078C730: cdecl, no words -- answers the state object.
using State78cb00Fn = void*();
// 0x00839770: cdecl, three words.

// Whether the profile at 0x0091CF90 has reached level 2 at +0x19C.
bool Online_78c7c0() {
    return At<int>(NFS_OBJ(bss_0091CF90, .field_00), 0x19c) >= 2;
}

}  // namespace

// 0x0078CB00, 101 bytes. Online (+0xF8 handle, profile level >= 2) a key
// whose record (0x00837690) already answers the mask (0x00837220) is left
// alone; otherwise the object is refreshed (0x0078C9E0) and the key and
// mask are sent on the state's handle at +0xF8 (0x0078C730, 0x00839770).
// Thiscall, `ret 0x8`.
void NFS_THISCALL Request_78cb00(void* self, void* key, unsigned mask) {
    void* const handle = At<void*>(self, 0xf8);
    if (handle != nullptr && Online_78c7c0()) {
        void* const record =
            ::nfs::CodeAt<Lookup78c7c0Fn>(0x00837690u)(handle, key);
        if (record != nullptr &&
            ::nfs::net::DocumentPendingEntries::HasRequestMask(static_cast<::nfs::net::DocumentPendingEntries*>(record), mask) != 0) {
            return;
        }
    }
    ::nfs::Named<Plain7808c0Fn>(&::nfs::net::CountRecordKinds_78c9e0)(self);
    void* const state = ::nfs::Named<State78cb00Fn>(&::nfs::frontend::SingletonAt9b4c08)();
    ::nfs::net::RequestCompletionSession::SendPayloadRequest(
        static_cast<::nfs::net::RequestCompletionSession*>(At<void*>(state, 0xf8)), key,
        reinterpret_cast<void*>(mask));
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00843DD0 and 0x00843F10: cdecl, two words (handle, 0x600-byte frame
// record); 0x00842CF0: cdecl, two words.
using Read78d430Fn = void (void* handle, void* record);
// 0x00843F10 answers in eax; the named seats drop it.
using Read843f10Fn = int(void* handle, void* record);
using Close78d430Fn = void(void* handle, int count);
// The object's own slots: +0x1C a count, +0x40 a check on a text of 0xC8,
// +0x30 a notification; all thiscall.
using Count78d430Fn = int NFS_THISCALL(void* self);
using Check78d430Fn = unsigned char NFS_THISCALL(void* self, char* text,
                                                 int capacity);

}  // namespace

// 0x0078D430, 178 bytes. With fewer than ten entries (slot +0x1C) the
// 0x600-byte record of the handle at +0x04 is read (0x00843DD0); for a
// count of 1..4 the marker byte at +0x444, +0x471, +0x49E or +0x4CB must
// be '^' and the check at slot +0x40 accept the text at +0x4F8 (0xC8
// bytes) before the record is written back (0x00843F10). The handle is
// then closed with the count (0x00842CF0), +0xF0 cleared and slot +0x30
// told. Thiscall, `ret`.
void NFS_THISCALL Save_78d430(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    const int count = Slot<Count78d430Fn>(self, 0x1c)(self);
    if (count >= 10) {
        return;
    }
    alignas(4) char record[0x600];
    ::nfs::Named<Read78d430Fn>(&::nfs::sweep49::ReadOffer_843dd0)(At<void*>(self, 0x4), record);
    unsigned offset = 0u;
    if (count == 1) {
        offset = 0x444u;
    } else if (count == 2) {
        offset = 0x471u;
    } else if (count == 3) {
        offset = 0x49eu;
    } else if (count == 4) {
        offset = 0x4cbu;
    }
    if (offset != 0u && record[offset] == 0x5e &&
        Slot<Check78d430Fn>(self, 0x40)(self, record + 0x4f8, 0xc8) != 0u) {
        ::nfs::Named<::nfs::net::PutPromo_843f10Fn>(&::nfs::net::PutPromo_843f10)(At<void*>(self, 0x4),
                                                 record);
    }
    ::nfs::Named<Close78d430Fn>(&::nfs::audio::RewriteActionLine_842cf0)(At<void*>(self, 0x4), count);
    obj->field_f0 = 0u;
    Slot<Plain7808c0Fn>(self, 0x30)(self);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// 0x0078D4F0's slot +0x44: thiscall, one word (the frame record).
using CheckRecord78d4f0Fn = unsigned char NFS_THISCALL(void* self,
                                                       void* record);

}  // namespace

// 0x0078D4F0, 170 bytes. The load twin of 0x0078D430 with a 0x924-byte
// frame record: with fewer than ten entries (slot +0x20) the record is read
// (0x008438F0); for a count of 1..4 the marker byte at +0x444, +0x471,
// +0x49E or +0x4CB must be '^' and slot +0x44 accept the record before it
// is applied (0x00843C60). The handle at +0x04 is closed with the count
// (0x00842CF0), +0xF0 cleared and slot +0x34 told. Thiscall, `ret`.
void NFS_THISCALL Load_78d4f0(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    const int count = Slot<Count78d430Fn>(self, 0x20)(self);
    if (count >= 10) {
        return;
    }
    alignas(4) char record[0x924];
    ::nfs::Named<Read78d430Fn>(&::nfs::net::ParseForm_8438f0)(At<void*>(self, 0x4), record);
    unsigned offset = 0u;
    if (count == 1) {
        offset = 0x444u;
    } else if (count == 2) {
        offset = 0x471u;
    } else if (count == 3) {
        offset = 0x49eu;
    } else if (count == 4) {
        offset = 0x4cbu;
    }
    if (offset != 0u && record[offset] == 0x5e &&
        Slot<CheckRecord78d4f0Fn>(self, 0x44)(self, record) != 0u) {
        ::nfs::Named<::nfs::sweep49::WriteBilling_843c60Fn>(&::nfs::sweep49::WriteBilling_843c60)(At<void*>(self, 0x4),
                                                 record);
    }
    ::nfs::Named<Close78d430Fn>(&::nfs::audio::RewriteActionLine_842cf0)(At<void*>(self, 0x4), count);
    obj->field_f0 = 0u;
    Slot<Plain7808c0Fn>(self, 0x34)(self);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x0083A670: cdecl, two words -- the named field of a text record.
// 0x00460C50 bStrLen: cdecl, one word.
// 0x00652AD0: cdecl, one word -- operator new.
// 0x00460C70 bStrCpy: cdecl, two words.


}  // namespace

// 0x007906B0, 148 bytes. Builds a peer record in place: +0x20 and +0x24
// cleared, +0x08 the "GAMEID" field of the text (0x0083A670, then
// 0x0083ABC0 with fallback 0), +0x0C the name through bStrNCpy(16) or an
// empty string when there is none, +0x24 _ftol of ((int [0x00925B14] *
// [0x00890984] + weight) * [0x00893718] + [0x008933D4]) kept wide, +0x20 a
// heap copy of the text. Answers the record. Thiscall, `ret 0xc`.
void* NFS_THISCALL Build_7906b0(void* self, const char* name, char* text,
                                float weight) {
    ::nfs::StoreWord<unsigned>(self, 0x20, 0u);
    At<unsigned>(self, 0x24) = 0u;
    const char* const field = ::nfs::net::ParameterLookup::Find(
        text, reinterpret_cast<const char*>(NFS_AT(rdata_008B6CAC)));
    At<int>(self, 0x08) = ::nfs::str::ParseInt(field, 0);
    if (name != nullptr) {
        ::nfs::str::CopyN(
            &At<char>(self, 0x0c), name, 0x10);
    } else {
        At<char>(self, 0x0c) = 0;
    }
    const long double scaled =
        (static_cast<long double>(Global<const int>(NFS_AT(publishedWallClockTicks))) *
             static_cast<long double>(Global<const float>(NFS_AT(sharedQuarterMillisecond))) +
         static_cast<long double>(weight)) *
            static_cast<long double>(Global<const float>(NFS_AT(sharedFloat4000))) +
        static_cast<long double>(Global<const float>(NFS_AT(sharedGeneralHalf)));
    At<int>(self, 0x24) = ::nfs::math::IntegerConversion::ToInt32(scaled);
    const int length = static_cast<int>(::nfs::str::Length(text));
    char* const copy = static_cast<char*>(
        ::nfs::memory::runtime::Allocate(
            static_cast<unsigned>(length + 1)));
    At<char*>(self, 0x20) = copy;
    ::nfs::str::Copy(copy, text);
    return self;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);
// 0x00460D20 bStrCmp: cdecl, two words.
using Compare7906b0Fn = int(const char* left, const char* right);

}  // namespace

// 0x00790BC0, 186 bytes. Refuses when the owner at +0x00 is absent. Under
// the lock at 0x009B42B8 and the counter at 0x009B42D4, finds the owner's
// table (0x0085CE00); none -- releases and leaves. Entry zero, or an entry
// (0xB0 bytes each, name at +0x50) whose name equals the local member
// (0x0056E340 on [0x0091CF90]+0x134), runs 0x0078C580; any other entry is
// dropped from the owner (0x0085CD00 with a null name and the index) and
// 0x0078C490 runs. Thiscall, `ret 0x4`.
void NFS_THISCALL Remove_790bc0(void* self, int index) {
    if (At<void*>(self, 0x00) == nullptr) {
        return;
    }
    void* const mutex = reinterpret_cast<void*>(NFS_AT(bss_009B42B8));
    long* const counter = reinterpret_cast<long*>(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    char* const table = reinterpret_cast<char*>(ReportingSessionRoster::LocateTable(At<void*>(self, 0x00)));
    if (table == nullptr) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        return;
    }
    bool drop = false;
    if (index != 0) {
        const char* const member =
            ::nfs::frontend::SelectedIdentityStorage(
                Global<char*>(NFS_AT(bss_0091CF90)) + 0x134);
        drop = ::nfs::Named<Compare7906b0Fn>(&::nfs::str::Compare)(
                   table + index * 0xb0 + 0x50, member) != 0;
    }
    if (drop) {
        ReportingSessions::DropPeer(
            static_cast<unsigned char*>(At<void*>(self, 0x00)), nullptr, index);
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::CountThrees_78c490)(self);
    } else {
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::DrainIfFilled_78c580)(self);
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00842B40: cdecl, one word -- the next message of a channel, or null.
using Next791700Fn = unsigned*(void* channel);
// 0x00842B10: cdecl, three words -- the channel's status number.
using Status791700Fn = unsigned (void* channel, int first, int second);
// Slot +0x48 of the object's own table: thiscall, one word.
using Fail791700Fn = void NFS_THISCALL(void* self, int status);

// 0x00791700, 127 bytes. Pulls the next message of the channel at +0x04
// into +0x08 (0x00842B40) and hands it by its four-character tag: 'card'
// 0x0078D330, 'altr' 0x0078D2B0, 'http' 0x0078D370, 'prom' 0x0078D2F0,
// 'news' 0x0078D3C0 (all tail jumps), any other tag nothing. No message:
// slot +0x48 gets 0x00842B10(channel, 0, 0). Thiscall, bare `ret`.
void NFS_THISCALL Dispatch_791700(void* self) {
    auto* const obj = static_cast<CWebOfferUG2*>(self);
    unsigned* const message =
        ::nfs::CodeAt<Next791700Fn>(0x00842b40u)(At<void*>(self, 0x04));
    obj->field_8 = message;
    if (message == nullptr) {
        const int status = ::nfs::CodeAt<Status791700Fn>(0x00842b10u)(
            At<void*>(self, 0x04), 0, 0);
        Slot<Fail791700Fn>(self, 0x48)(self, status);
        return;
    }
    switch (*message) {
    case 0x63617264u:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::Refresh_78d330)(self);
        return;
    case 0x616c7274u:
        ::nfs::CodeAt<Plain7906b0Fn>(0x0078d2b0u)(self);
        return;
    case 0x68747470u:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::DeliverHttp_78d370)(self);
        return;
    case 0x70726f6du:
        ::nfs::CodeAt<Plain7906b0Fn>(0x0078d2f0u)(self);
        return;
    case 0x6e657773u:
        ::nfs::Named<Plain7906b0Fn>(&::nfs::net::Refresh_78d3c0)(self);
        return;
    default:
        return;
    }
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00735AD0 OnlineManager::GetOnlineRacer: thiscall, `ret 0x4`.
using Racer791f70Fn = void* NFS_THISCALL(void* self, unsigned index);
// 0x0075F4F0: thiscall, `ret 0xc`.
using Note791f70Fn = void NFS_THISCALL(void* self, unsigned index,
                                       void* stream, unsigned value);

// 0x00791F70, 122 bytes. With 0x009B0858 set, reads two fields from the
// stream -- [0x009B4404] bits biased by [0x009B4408] (the racer index),
// then [0x009B456C] bits biased by [0x009B4570] -- and, when the online
// manager 0x009B0FA0 knows the racer (0x00735AD0), hands both with the
// stream to 0x0075F4F0. Cdecl, bare `ret`.
void Receive_791f70(void* stream) {
    if (Global<int>(NFS_AT(activeWorldInstance)) == 0) {
        return;
    }
    void* const manager = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    unsigned bits = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &bits,
        NFS_OBJ(bss_009B42D8, .bit_count));
    const unsigned index = NFS_OBJ(bss_009B42D8, .low) + bits;
    bits = 0u;
    ::nfs::net::BitStreamRecord::Read(stream, &bits,
        NFS_OBJ(bss_009B4440, .bit_count));
    const unsigned value = NFS_OBJ(bss_009B4440, .low) + bits;
    if (::nfs::CodeAt<Racer791f70Fn>(0x00735ad0u)(manager, index) !=
        nullptr) {
        ::nfs::Named<Note791f70Fn>(&::nfs::world::StepSlot_75f4f0)(manager, index, stream,
                                                 value);
    }
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00791FF0, 99 bytes. Reads a 32-bit stamp from the stream (0x0078A3A0,
// thiscall `ret 0x8`, into a local zeroed first), asks 0x0083F560 for the
// link state of [[0x009B4218]+0x9C] and, when the stamp is above the last
// one at 0x009B421C (unsigned, `jbe` skips), sets the clock 0x009B0FA0
// (0x00735860, thiscall `ret 0x4`) to state+0xC plus the stamp. The stamp
// is stored and the stream passed on to 0x00791F70. cdecl, one word; the
// caller 0x0079F7C4 ignores eax.
using Stamp791ff0StateFn = void*(void* link);
using Stamp791ff0SetFn = void NFS_THISCALL(void* self, unsigned value);
using Stamp791ff0NextFn = void(void* stream);

void Stamp_791ff0(void* stream) {
    unsigned stamp = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &stamp, 0x20);
    void* const state = ::nfs::Named<Stamp791ff0StateFn>(&::nfs::net::Refresh_83f560)(
        At<void*>(NFS_OBJ(bss_009B4218), 0x9c));
    const unsigned base = At<unsigned>(state, 0xc);
    if (stamp > NFS_OBJ(bss_009B421C)) {
        ::nfs::Named<Stamp791ff0SetFn>(&::nfs::race::SetOffset_735860)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), base + stamp);
    }
    NFS_OBJ(bss_009B421C) = stamp;
    ::nfs::Named<Stamp791ff0NextFn>(&::nfs::net::Receive_791f70)(stream);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078b190, nfs::net::Drain_78b190);
NFS_DIAGNOSTIC_CODE(0x0078b190, nfs::net::Drain_78b190);
NFS_BIND_CODE(0x0078cb00, nfs::net::Request_78cb00);
NFS_DIAGNOSTIC_CODE(0x0078cb00, nfs::net::Request_78cb00);
NFS_BIND_CODE(0x0078d430, nfs::net::Save_78d430);
NFS_DIAGNOSTIC_CODE(0x0078d430, nfs::net::Save_78d430);
NFS_BIND_CODE(0x0078d4f0, nfs::net::Load_78d4f0);
NFS_DIAGNOSTIC_CODE(0x0078d4f0, nfs::net::Load_78d4f0);
NFS_BIND_CODE(0x007906b0, nfs::net::Build_7906b0);
NFS_DIAGNOSTIC_CODE(0x007906b0, nfs::net::Build_7906b0);
NFS_BIND_CODE(0x00790bc0, nfs::net::Remove_790bc0);
NFS_DIAGNOSTIC_CODE(0x00790bc0, nfs::net::Remove_790bc0);
NFS_BIND_CODE(0x00791700, nfs::net::Dispatch_791700);
NFS_DIAGNOSTIC_CODE(0x00791700, nfs::net::Dispatch_791700);
NFS_BIND_CODE(0x00791f70, nfs::net::Receive_791f70);
NFS_DIAGNOSTIC_CODE(0x00791f70, nfs::net::Receive_791f70);
NFS_BIND_CODE(0x00791ff0, nfs::net::Stamp_791ff0);
NFS_DIAGNOSTIC_CODE(0x00791ff0, nfs::net::Stamp_791ff0);
