#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/documents/web_offer_dispatch.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/sessions/online_persona_session_storage.h"
#include "game/net/sessions/session_ring_owner.h"
#include "platform/imports.h"
#include "game/runtime/exit_registry.h"
#include "game/net/sessions/pending_request.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/sessions/channel_classification.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/online/uionlinepersonalrankings.h"
#include "game/net/legacy/cwebofferug2.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep04 { void NFS_THISCALL ReleaseLocked_78fdd0(void* self); }
namespace nfs::net {
int UnpackFields_83b8a0(const char* text, void* buffer, int size, const char* format);;
using UnpackFields_83b8a0Fn = int(const char* text, void* buffer, int size, const char* format);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int Shut_8428e0(void* offer);
void NFS_THISCALL PopulateAlert_78e090(void* self);
void NFS_THISCALL PublishLocal_7914b0(void* self);
}  // namespace nfs::net
namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str
namespace nfs::straight {
void NFS_THISCALL ZeroHeader_78e7d0(void* self);
}  // namespace nfs::straight


// game/net/legacy/getsingleton.cpp. GCC carries the namespace in the mangled
// name, so the declaration has to stand where the definition does.


// The telemetry block of the image, 0x00791500 through 0x00795060.
//
// Everything here belongs to one subsystem: a bit-packed record is filled in
// on the stack, a handful of counters are folded into percentages, and the
// result is handed to the sink behind 0x0078C730 or to the publisher at
// 0x0078B090. The functions sit together in the image and share three shapes
// -- the "snapshot and report" family, the "once-guard around a static" family
// and the doubly linked list drains -- so each shape is written once here and
// named at the addresses that wear it.
//
// What is reached from here is called by name wherever we have restored it,
// because the first five bytes of those hold our own jump now and an
// OriginalAt on one of them would come back into this module. The
// declarations below are their definitions', copied word for word, so a
// signature that drifts is a compile error rather than a wrong call at a
// hundred and forty miles an hour.
//
// Freeing goes to 0x007C7250 and never to 0x00652B00: the latter is a
// five-byte relay whose whole body jumps to the former, and we have replaced
// it. Calling the relay by name would put our jump in front of our own code;
// its far end is where the original arrives anyway.

namespace nfs::str {
int Compare(const char* left, const char* right);
}  // namespace nfs::str

namespace nfs::math {
unsigned RandomBelow(unsigned bound);
}  // namespace nfs::math

namespace nfs::frontend {
void* SingletonAt9b4c08();
}  // namespace nfs::frontend

namespace nfs::net {
int Field18_83e390(const void* self);
int NFS_THISCALL SumGroup_791b00(const void* self, int group);
}  // namespace nfs::net

namespace nfs::net {
namespace {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit OnlinePersonaSessionStorage onlinePersonaSessionStorage{};
#endif

OnlinePersonaSessionStorage& GetOnlinePersonaSessionStorage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<OnlinePersonaSessionStorage*>(0x009b5660u);
#else
    return onlinePersonaSessionStorage;
#endif
}

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

void* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// 0x007C4B80 is the CRT's _ftol: it truncates st(0) toward zero into the
// register pair and every caller in this file keeps only eax. A conversion to
// long long spells exactly that rounding, so the call is written as the
// conversion it stands for rather than through a naked helper whose argument
// has no C++ spelling.
int TruncateToInt(long double value) {
    return static_cast<int>(static_cast<long long>(value));
}

// The two Win32 refcount imports the game reaches through its own IAT slots --
// InterlockedIncrement at 0x0089009C and InterlockedDecrement at 0x008900A0.
// Going through the slots is how the original reaches them, so make consts
// sees the same addresses on both sides and no windows.h enters src/game.
using CounterFn = long NFS_STDCALL(long*);

void CountThroughSlot(unsigned slot) {
    (*Global<CounterFn*>(slot))(reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
}

// The clearing routine at 0x0078E7D0: 0xB0 bytes of the object it is handed,
// written out as forty-four stores. It takes this in ecx and nothing else.
using ClearFn = void NFS_THISCALL(void*);

}  // namespace

// -------------------------------------------------------------- counters ----

// 0x00791A00. Take the counter at +0x730 and leave ten behind. The value
// leaves in eax and is read out of the field BEFORE the flush at 0x0078E090
// runs, which is what makes the order here load-bearing: that call is what
// consumes the counter, and reading afterwards would answer ten.
unsigned NFS_THISCALL CWebOfferUG2_ProcessAlert(void* self) {
    auto* const webOffer = static_cast<CWebOfferUG2*>(self);
    const unsigned taken = At<unsigned>(self, 0x730);
    if (webOffer->field_740 == 0) {
        ::nfs::Named<ClearFn>(&::nfs::net::PopulateAlert_78e090)(self);
    }
    At<unsigned>(self, 0x730) = 0xau;
    return taken;
}

// 0x00791B70. What share of one group's total the group's first and third
// counters make up, in percent.
//
// Three things are read from the disassembly rather than assumed. The total
// comes from 0x00791B00, which for the argument 3 sums groups zero through
// two instead of indexing one -- and this function's numerator follows it,
// summing the same two fields of all three groups. Both halves of the
// division are converted as UNSIGNED (`fild` and then `fadd 4294967296.0`
// when the sign bit is set), so a counter past two billion divides as a large
// positive number and not as a negative one. And the answer is left on the
// x87 stack at register width: every caller feeds it straight into _ftol, and
// rounding it to float on the way out would move the truncation by one at the
// integer boundaries.
long double NFS_THISCALL SharePercent_791b70(const void* self, int group) {
    // `this` is the part at +0x48 of UIOnlinePersonalRankings: 0x0053D1D0
    // calls 0x00791B70 at 0x0053D37F with ecx at +0x48 of its own `this`.
    auto* const obj =
        reinterpret_cast<const ::nfs::frontend::UIOnlinePersonalRankings*>(
            static_cast<const unsigned char*>(self) - 0x48);
    const int total = nfs::net::SumGroup_791b00(self, group);
    if (total == 0) {
        return Constant(NFS_AT(sharedFloatZero));
    }

    unsigned part;
    if (group == 3) {
        part = obj->field_e4 + obj->field_dc +
               obj->field_b4 + obj->field_ac +
               obj->field_84 + obj->field_7c;
    } else {
        const unsigned base = static_cast<unsigned>(group) * 0x30u;
        part = At<unsigned>(self, base + 0x3c) + At<unsigned>(self, base + 0x34);
    }

    return static_cast<long double>(part) /
           static_cast<long double>(static_cast<unsigned>(total)) *
           Constant(NFS_AT(earlySharedFloatHundred));
}

// 0x00791D50. The same percentage against a single field of the group, at
// +0x28 inside it, and with no all-of-them arm.
long double NFS_THISCALL SharePercent_791d50(const void* self, int group) {
    const int total = nfs::net::SumGroup_791b00(self, group);
    if (total == 0) {
        return Constant(NFS_AT(sharedFloatZero));
    }

    const unsigned base = static_cast<unsigned>(group) * 0x30u;
    return static_cast<long double>(At<unsigned>(self, base + 0x5c)) /
           static_cast<long double>(static_cast<unsigned>(total)) *
           Constant(NFS_AT(earlySharedFloatHundred));
}

// 0x00791DB0 and 0x00791E00. A millisecond counter turned into text in a
// fixed buffer: milliseconds to seconds, seconds to the formatter's own
// units, half added for the rounding the formatter does not do, and the
// buffer's address handed back. The counter is read unsigned, like the two
// above. The integer goes into a stack slot because 0x006547A0 takes the
// address of its number, not the number.
template <unsigned Offset, unsigned Buffer>
char* NFS_THISCALL FormatScaled(void* self) {
    long double scaled =
        static_cast<long double>(At<unsigned>(self, Offset)) *
        Constant(NFS_AT(earlySharedFloat0p001)) * Constant(NFS_AT(sharedFloat4000)) + Constant(NFS_AT(sharedGeneralHalf));

    int whole = TruncateToInt(scaled);
    char* output;
    if constexpr (Buffer == 0x009b558cu) {
        output = &NFS_OBJ(bss_009B558C, .text_prefix[0]);
    } else if constexpr (Buffer == 0x009b55acu) {
        output = &NFS_OBJ(bss_009B55AC, .text_prefix[0]);
    } else {
        output = reinterpret_cast<char*>(NFS_DATA(Buffer));
    }
    ::nfs::CodeAt<void NFS_THISCALL(int*, char*, int)>(0x006547a0u)(
        &whole, output, 0);
    return output;
}

// ----------------------------------------------------------- list drains ----

// 0x00792610 and 0x00794530. Empty a circular list whose head is the object
// itself: unlink the first node, run its destructor, give the block back, and
// take the new first node from the head again rather than from the node just
// freed.
template <class ReleaseField>
void ClearAndFreeNodes(void* self, ReleaseField releaseField) {
    void* node = At<void*>(self, 0);
    while (node != self) {
        void* const previous = At<void*>(node, 4);
        void* const next = At<void*>(node, 0);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        releaseField(node);
        ::nfs::memory::runtime::Release(node);
        node = At<void*>(self, 0);
    }
}

template <unsigned Destructor>
void NFS_THISCALL ClearAndFree(void* self) {
    ClearAndFreeNodes(self, [](void* node) { CodeAt<ClearFn>(Destructor)(node); });
}

void NFS_THISCALL DrainPendingRequests(void* self) {
    ClearAndFreeNodes(self, [](void* node) { PendingRequest::ReleasePayload(node); });
}

// 0x00793B50. The same drain with no destructor, and with a null test on the
// node that the unlinking above it has already made unreachable -- the
// original tests it all the same, and so does this.
void NFS_THISCALL DrainList_793b50(void* self) {
    void* node = At<void*>(self, 0);
    while (node != self) {
        void* const next = At<void*>(node, 0);
        void* const previous = At<void*>(node, 4);
        At<void*>(previous, 0) = next;
        At<void*>(next, 4) = previous;
        if (node != nullptr) {
            ::nfs::memory::runtime::Release(node);
        }
        node = At<void*>(self, 0);
    }
}

// 0x00793410. Drop the one node of bucket `slot` that carries this pair of
// words. Six buckets of eight bytes each; the bounds are tested as signed and
// nothing outside them is touched.
void NFS_THISCALL RemovePair_793410(void* self, int slot, unsigned first,
                                    unsigned second) {
    if (slot <= -1 || slot >= 6) {
        return;
    }

    void* const head = Ptr(self, static_cast<unsigned>(slot) * 8u);
    void* node = At<void*>(head, 0);
    while (node != head) {
        if (At<unsigned>(node, 8) == first && At<unsigned>(node, 0xc) == second) {
            void* const next = At<void*>(node, 0);
            void* const previous = At<void*>(node, 4);
            At<void*>(previous, 0) = next;
            At<void*>(next, 4) = previous;
            ::nfs::memory::runtime::Release(node);
            return;
        }
        node = At<void*>(node, 0);
    }
}

// ------------------------------------------------------ object lifetime ----

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00794860. The same guard around the drain at 0x007932C0.
void NFS_THISCALL DrainLocked_794860(void* self) {
    void* const lock = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    ::nfs::thread::SystemMutex::Lock(lock);
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement));

    ::nfs::net::LobbyCore::ClearRequests(static_cast<::nfs::net::LobbyCore*>(self));

    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement));
    ::nfs::thread::SystemMutex::Unlock(lock);
}

// 0x00793940. The scalar deleting destructor of the object whose vtable is at
// 0x008B68F0: put the vtable back, hand the block at +0x04 to 0x008428E0 and
// clear the slot, then free the object itself when bit zero of the flags says
// so. The slot is cleared on the freeing path ONLY -- the `je` lands past the
// store, not on it -- and the object comes back in eax either way.
void* NFS_THISCALL DeleteAt_793940(void* self, unsigned flags) {
    At<unsigned>(self, 0) = ::nfs::net::WebOfferVtableAddress();
    void* const owned = At<void*>(self, 4);
    if (owned != nullptr) {
        ::nfs::Named<int(void*)>(&::nfs::net::Shut_8428e0)(owned);
        At<void*>(self, 4) = nullptr;
    }
    if ((flags & 1u) != 0u) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

// ------------------------------------------------------------ once-guards ----

// 0x00793910, 0x007939A0 and 0x00794790. A static object and the guard bit
// that says whether its constructor has run. The guard is READ as a byte and
// WRITTEN as a word -- the other three bytes of that word belong to other
// guards, and the `or` only sets bit zero, so writing the whole word leaves
// them as they were. What follows the flag is the destructor registration
// through 0x007C5DF0, whose answer nobody looks at.

void* OnceObject_793910() {
    if ((Global<unsigned char>(NFS_AT(bss_009B5644)) & 1u) == 0u) {
        NFS_OBJ(bss_009B5644) |= 1u;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            CodeAddress<void (*)()>(0x0088efe0u));
    }
    return reinterpret_cast<void*>(NFS_AT(bss_009B55AC, 0x24));
}

__attribute__((naked, noipa)) void ResetTelemetrySnapshotFlag() {
    asm volatile("movb $0, %0\n\tret"
                 : "=m"(*reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_009B5648)))
                 :: "memory");
}

void* OnceObject_7939a0() {
    if ((Global<unsigned char>(NFS_AT(bss_009B5658)) & 1u) == 0u) {
        Global<unsigned>(NFS_AT(bss_009B5658)) |= 1u;
        Global<unsigned char>(NFS_AT(bss_009B5648)) = 0;
        ::nfs::runtime::ExitRegistry::RegisterAtExit(
            &ResetTelemetrySnapshotFlag);
    }
    return reinterpret_cast<void*>(NFS_AT(bss_009B5648));
}

// 0x00794790 initializes the same record as the member reset at 0x0078B310.
// The first byte after the directory is cleared separately from the word fill.
void* OnceObject_794790() {
    auto& storage = GetOnlinePersonaSessionStorage();
    auto& session = storage.session;
    if ((*reinterpret_cast<const volatile unsigned char*>(&storage.startupFlags) & 1u) == 0u) {
        session.parser.field_00 = nullptr;
        session.field88 = 0;
        session.fieldD0 = 0;
        session.field130 = 0;
        session.field138 = 0;
        session.field144 = 0;
        storage.startupFlags |= 1u;
        ::nfs::ZeroWordsBlock(&session.directory, sizeof(session.directory) / sizeof(std::uint32_t));
        ::nfs::runtime::ExitRegistry::RegisterAtExit([] {
            sweep04::ReleaseLocked_78fdd0(&GetOnlinePersonaSessionStorage().session.parser);
        });
    }
    return &session;
}

// ------------------------------------------------------- record and send ----

// 0x007921D0. Hand the publisher at 0x0078B090 a record, its length in bytes
// and the caller's two numbers.
//
// The length is the bit position at +0x400 divided by eight and rounded UP,
// and the rounding is the reason this is written out rather than shortened.
// The original truncates towards zero, converts the answer back and compares
// it against the product ROUNDED TO FLOAT -- the `fst` that stores it is what
// does the rounding -- and adds one when the truncation came out short. A
// comparison against the register-width product would answer differently on
// the values where the float rounds up.
void Publish_7921d0(int /* kind */, void* record, int extra) {
    const long double exact =
        static_cast<long double>(reinterpret_cast<const ::nfs::net::BitStreamRecord*>(record)->field_400) *
        Constant(NFS_AT(earlySharedFloatOneEighth));
    const float narrowed = static_cast<float>(exact);

    long double rounded = static_cast<long double>(TruncateToInt(exact));
    if (rounded < narrowed) {
        rounded += Constant(NFS_AT(sharedUnitAndBaseInterface));
    }
    const int length = TruncateToInt(rounded);

    void* const owner = NFS_OBJ(bss_009B4218);
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*, void*, int, int)>(0x0078b090u)(
        reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()), At<void*>(owner, 0x9c), record,
        length, extra);
}

namespace {

// The record the four publishers below fill in. A kilobyte of payload, the
// write position at +0x400 and the read position at +0x404 -- the two the
// bit writer at 0x0078A310 and the bit reader at 0x0078A3A0 each keep -- and
// a byte at +0x408. Nothing zeroes the payload: the original leaves it as the
// stack left it and only the first byte is cleared, because that is the one
// the first `or` of the writer merges into.
struct Record : ::nfs::net::BitStreamRecord {};
static_assert(sizeof(Record) == sizeof(::nfs::net::BitStreamRecord));

void OpenRecord(Record* record) {
    record->payload[0] = 0;
    record->field_400 = 0;
    record->field_404 = 0;
    record->field_408 = 1;
}

// The window every publisher writes first: how far the caller's mark sits
// above the low water mark at 0x009B46D8, clamped from above by 0x009B46DC,
// written with the width kept at 0x009B46D4. The publishers spell the lower
// clamp two ways -- `cmp floor,mark / jle` in three of them and
// `cmp mark,floor / jge` in 0x007940F0 -- and both are the same maximum, so
// it is written once.
void WriteWindow(Record* record, int mark) {
    const int floor = NFS_OBJ(bss_009B45A8, .low);
    int chosen = mark;
    if (chosen < floor) {
        chosen = floor;
    }
    const int ceiling = NFS_OBJ(bss_009B45A8, .high);
    if (chosen > ceiling) {
        chosen = ceiling;
    }
    ::nfs::net::BitStreamRecord::Write(record, static_cast<unsigned>(chosen - floor),
        NFS_OBJ(bss_009B45A8, .bit_count));
}

}  // namespace

// 0x00793DB0. The window, then the caller's word at full width, kind three.
void Publish_793db0(unsigned value) {
    Record record;
    OpenRecord(&record);
    WriteWindow(&record, 3);
    ::nfs::net::BitStreamRecord::Write(&record, value, 0x20);
    Publish_7921d0(3, &record, 0);
}

// 0x00793E40 and 0x00793ED0. The same with the window pinned at eleven, a
// mode word left behind at 0x009B41FC and that same word sent as the payload.
// The store to 0x009B41FC happens before the record goes out and is not part
// of it.
template <int Mode>
void Publish_793e40() {
    Record record;
    record.payload[0] = 0;
    record.field_400 = 0;
    record.field_404 = 0;
    Global<int>(NFS_AT(bss_009B41FC)) = Mode;
    record.field_408 = 1;

    WriteWindow(&record, 0xb);
    ::nfs::net::BitStreamRecord::Write(&record, static_cast<unsigned>(Mode), 0x20);
    Publish_7921d0(0xb, &record, 1);
}

// 0x007940F0 and 0x0079FFF0. The window alone -- no payload follows it -- with
// the mark taken from the low BYTE of the argument while the kind that goes out
// to the publisher is the whole word. The two are the same 112 bytes
// instruction for instruction and differ in one call target only: the first
// goes to 0x007921D0, restored just above and therefore called by name, the
// second to 0x0079FF50, which is still the game's.
template <unsigned Publisher>
void PublishWindow(unsigned kind) {
    Record record;
    OpenRecord(&record);
    WriteWindow(&record, static_cast<int>(kind & 0xffu));
    if constexpr (Publisher == 0x007921d0u) {
        Publish_7921d0(static_cast<int>(kind), &record, 1);
    } else {
        CodeAt<void(int, void*, int)>(Publisher)(static_cast<int>(kind),
                                                     &record, 1);
    }
}

// ------------------------------------------------------------- readbacks ----

// 0x00792060. Read a word off the stream and keep it if it is the largest
// seen. The comparison is unsigned.
void KeepPeak_792060(void* stream) {
    unsigned word = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &word, 0x20);
    if (word > NFS_OBJ(bss_009B4214)) {
        NFS_OBJ(bss_009B4214) = word;
    }
}

// 0x00792140. A word and a single bit off the stream into 0x00735C10. The
// original pushes the bit as `sete dl` with the top three bytes of edx left
// as the reader found them; the callee reads the low byte alone, so a clean
// zero or one is the same argument.
void ReportPair_792140(void* stream) {
    unsigned value = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &value, 0x20);
    unsigned bit = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &bit, 1);
    ::nfs::CodeAt<void NFS_THISCALL(void*, unsigned, unsigned)>(0x00735c10u)(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), value, bit == 1u ? 1u : 0u);
}

// 0x00792510. Read a float off the stream, work out a stamp from the clock at
// 0x00925B14 and the float, find the table row whose +0x04 matches the key,
// and keep the float and the stamp when the float is the larger.
//
// Two things are the original's and are kept. The row pointer starts as null
// and stays null when nothing matches, so a key that is not in the table
// dereferences 0x18 -- the table has three rows and the callers only ever ask
// for one that is there. And the word the reader delivered is compared as a
// float and stored as the raw dword: the same four bytes either way, which is
// why the original moves them through ecx instead of the x87 stack. The
// reinterpretation is spelled as a bit cast so that it does not lean on
// aliasing the compiler is free to disbelieve.
void SessionPacketDispatcher::RecordBestSample(BitStreamRecord* stream,
                                               unsigned key) {
    unsigned raw = 0;
    ::nfs::net::BitStreamRecord::Read(stream, &raw, 0x20);
    const float sample = __builtin_bit_cast(float, raw);

    long double value =
        static_cast<long double>(NFS_OBJ(publishedWallClockTicks)) *
        Constant(NFS_AT(sharedQuarterMillisecond));
    value = (value - sample) * Constant(NFS_AT(sharedGeneralHalf)) * Constant(NFS_AT(sharedMillisecondsPerSecond)) +
            Constant(NFS_AT(sharedGeneralHalf));
    const int stamp = TruncateToInt(value);

    unsigned row = 0;
    // Three records fit the range, so at -O3 the loop unrolls and each
    // step becomes a literal address of its own. Hiding the start makes
    // every step opaque; a barrier inside the body does not, because the
    // value going into it is still a constant the compiler can name.
    unsigned probe = ::nfs::Opaque(::nfs::net::SessionPeerTableAddress());
    for (int left = 3; left != 0; --left, probe += 0x1cu) {
        if (Global<unsigned>(probe + 4) == key) {
            row = probe;
            break;
        }
    }

    if (sample > Global<float>(row + 0x18)) {
        Global<unsigned>(row + 0x18) = raw;
        Global<unsigned short>(row + 8) = static_cast<unsigned short>(stamp);
    }
}

// 0x007924D0. Draw one of four until it is neither the value at 0x00905DFC
// nor the first word of any live table row -- a row counts as live when its
// +0x04 is not -1.
unsigned PickUnusedSlot_7924d0() {
    for (;;) {
        const unsigned pick = nfs::math::RandomBelow(4);
        if (pick == NFS_OBJ(data_00905DFC)) {
            continue;
        }

        bool clash = false;
        // The start is hidden for the reason spelled out in RecordBest.
        unsigned probe = ::nfs::Opaque(::nfs::net::SessionPeerTableAddress());
        for (int left = 3; left != 0; --left, probe += 0x1cu) {
            if (Global<unsigned>(probe + 4) == 0xffffffffu) {
                continue;
            }
            if (Global<unsigned>(probe) == pick) {
                clash = true;
                break;
            }
        }
        if (!clash) {
            return pick;
        }
    }
}

// --------------------------------------------------------------- the rest ----

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// 0x00793620. Classify the pair, index the object's table with the answer
// less five, and read the field of whatever is there. Nothing bounds the
// answer: -1 indexes six words below the table, exactly as the original does.
unsigned NFS_THISCALL FieldForPair_793620(void* self, int first, int second) {
    const int slot = ClassifySessionChannel(first, second);
    void* const entry =
        At<void*>(self, static_cast<unsigned>((slot - 5) * 4 + 4));
    if (entry == nullptr) {
        return 0;
    }
    return ::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(entry);
}

// 0x00794B30. Name the object at +0xF8 and report it. The two strings are
// the image's own.
void NFS_THISCALL Configure_794b30(void* self) {
    void* const target = At<void*>(self, 0xf8);
    if (target == nullptr) {
        return;
    }
    ::nfs::CodeAt<void(void*, const char*, const char*)>(0x008378e0u)(
        target, reinterpret_cast<const char*>(NFS_AT(rdata_008B6E00)),
        reinterpret_cast<const char*>(NFS_AT(englishLanguageName)));
    ::nfs::Named<ClearFn>(&::nfs::net::PublishLocal_7914b0)(OnceObject_793910());
}

// 0x00795040. Forward one word to the method at 0x00793220 of the static
// object behind 0x00794F80.
//
// CodeAt, not OriginalAt: src/game/net/legacy/auxrequests.cpp now stands at
// 0x00793220, and OriginalAt there would send this call back into us.
void NFS_STDCALL Forward_795040(void* argument) {
    void* const owner = ::nfs::net::LobbyCore::Global();
    ::nfs::CodeAt<void NFS_THISCALL(void*, void*)>(0x00793220u)(owner, argument);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00791a00, nfs::net::CWebOfferUG2_ProcessAlert);
NFS_DIAGNOSTIC_CODE(0x00791a00, nfs::net::CWebOfferUG2_ProcessAlert);
NFS_BIND_CODE(0x00791b70, nfs::net::SharePercent_791b70);
NFS_DIAGNOSTIC_CODE(0x00791b70, nfs::net::SharePercent_791b70);
NFS_BIND_CODE(0x00791d50, nfs::net::SharePercent_791d50);
NFS_DIAGNOSTIC_CODE(0x00791d50, nfs::net::SharePercent_791d50);
NFS_BIND_CODE(0x00791db0, nfs::net::FormatScaled<0x28u, 0x009b558cu>);
NFS_DIAGNOSTIC_CODE(0x00791db0, nfs::net::FormatScaled<0x28u, 0x009b558cu>);
NFS_BIND_CODE(0x00791e00, nfs::net::FormatScaled<0x24u, 0x009b55acu>);
NFS_DIAGNOSTIC_CODE(0x00791e00, nfs::net::FormatScaled<0x24u, 0x009b55acu>);
NFS_BIND_CODE(0x00792060, nfs::net::KeepPeak_792060);
NFS_DIAGNOSTIC_CODE(0x00792060, nfs::net::KeepPeak_792060);
NFS_BIND_CODE(0x00792140, nfs::net::ReportPair_792140);
NFS_DIAGNOSTIC_CODE(0x00792140, nfs::net::ReportPair_792140);
NFS_BIND_CODE(0x007921d0, nfs::net::Publish_7921d0);
NFS_DIAGNOSTIC_CODE(0x007921d0, nfs::net::Publish_7921d0);
NFS_BIND_CODE(0x007924d0, nfs::net::PickUnusedSlot_7924d0);
NFS_DIAGNOSTIC_CODE(0x007924d0, nfs::net::PickUnusedSlot_7924d0);
NFS_BIND_CODE(0x00792510, nfs::net::SessionPacketDispatcher::RecordBestSample);
NFS_DIAGNOSTIC_CODE(0x00792510, nfs::net::SessionPacketDispatcher::RecordBestSample);
NFS_BIND_CODE(0x00792610, nfs::net::DrainPendingRequests);
NFS_DIAGNOSTIC_CODE(0x00792610, nfs::net::DrainPendingRequests);
NFS_BIND_CODE(0x00793410, nfs::net::RemovePair_793410);
NFS_DIAGNOSTIC_CODE(0x00793410, nfs::net::RemovePair_793410);
NFS_BIND_CODE(0x00793620, nfs::net::FieldForPair_793620);
NFS_DIAGNOSTIC_CODE(0x00793620, nfs::net::FieldForPair_793620);
NFS_BIND_CODE(0x00793910, nfs::net::OnceObject_793910);
NFS_DIAGNOSTIC_CODE(0x00793910, nfs::net::OnceObject_793910);
NFS_BIND_CODE(0x00793940, nfs::net::DeleteAt_793940);
NFS_DIAGNOSTIC_CODE(0x00793940, nfs::net::DeleteAt_793940);
NFS_BIND_CODE(0x007939a0, nfs::net::OnceObject_7939a0);
NFS_DIAGNOSTIC_CODE(0x007939a0, nfs::net::OnceObject_7939a0);
NFS_BIND_CODE(0x00793b50, nfs::net::DrainList_793b50);
NFS_DIAGNOSTIC_CODE(0x00793b50, nfs::net::DrainList_793b50);
NFS_BIND_CODE(0x00793db0, nfs::net::Publish_793db0);
NFS_DIAGNOSTIC_CODE(0x00793db0, nfs::net::Publish_793db0);
NFS_BIND_CODE(0x00793e40, nfs::net::Publish_793e40<5>);
NFS_DIAGNOSTIC_CODE(0x00793e40, nfs::net::Publish_793e40<5>);
NFS_BIND_CODE(0x00793ed0, nfs::net::Publish_793e40<4>);
NFS_DIAGNOSTIC_CODE(0x00793ed0, nfs::net::Publish_793e40<4>);
NFS_BIND_CODE(0x007940f0, nfs::net::PublishWindow<0x007921d0u>);
NFS_DIAGNOSTIC_CODE(0x007940f0, nfs::net::PublishWindow<0x007921d0u>);
NFS_BIND_CODE(0x0079fff0, nfs::net::PublishWindow<0x0079ff50u>);
NFS_DIAGNOSTIC_CODE(0x0079fff0, nfs::net::PublishWindow<0x0079ff50u>);
NFS_BIND_CODE(0x00794530, nfs::net::ClearAndFree<0x00790750u>);
NFS_DIAGNOSTIC_CODE(0x00794530, nfs::net::ClearAndFree<0x00790750u>);
NFS_BIND_CODE(0x00794790, nfs::net::OnceObject_794790);
NFS_DIAGNOSTIC_CODE(0x00794790, nfs::net::OnceObject_794790);
NFS_BIND_CODE(0x00794860, nfs::net::DrainLocked_794860);
NFS_DIAGNOSTIC_CODE(0x00794860, nfs::net::DrainLocked_794860);
NFS_BIND_CODE(0x00794b30, nfs::net::Configure_794b30);
NFS_DIAGNOSTIC_CODE(0x00794b30, nfs::net::Configure_794b30);
NFS_BIND_CODE(0x00795040, nfs::net::Forward_795040);
NFS_DIAGNOSTIC_CODE(0x00795040, nfs::net::Forward_795040);

NFS_BIND_CODE(0x0088eff0, nfs::net::ResetTelemetrySnapshotFlag);
NFS_DIAGNOSTIC_CODE(0x0088eff0, nfs::net::ResetTelemetrySnapshotFlag);
