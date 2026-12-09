#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/net/sessions/reporting_session_roster.h"
#include "game/net/sessions/tier_point_table.h"
#include "game/net/stats/reporting_players.h"
#include "platform/imports.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/thread/system_mutex.h"
#include "game/net/sessions/onlinesessionprefix.h"
#include "game/net/transport/socket_subsystem.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
unsigned StateIf_835b20(void* record, unsigned value);
void StepSessionState_7a0320();
void* Block_835b50(void* record, unsigned which);
void* FieldForTag_840c60(void* self, unsigned tag);
}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



// The block that runs from 0x0078B090 to 0x0078C450: the accessors and small
// constructors of the online/session layer. Three shapes fill most of it.
//
// The first is a guarded critical section. The original takes one of two
// locks -- 0x009B42B8 or 0x009B441C -- through 0x007EC1BD/0x007EC1C8, and
// between the two it raises and lowers a refcount through the game's own IAT
// slots for InterlockedIncrement (0x0089009C) and InterlockedDecrement
// (0x008900A0). Each lock has its counter: 0x009B42D4 goes with 0x009B42B8
// and 0x009B4438 with 0x009B441C, and the pairing is never crossed. Going
// through the slots rather than through windows.h is what keeps the same
// addresses on both sides for `make consts`.
//
// The second is a mode word. A record carries its flags at +0x0C, and three
// functions here translate between a bit in that word and a small number:
// 0x0078BF10 writes the bits from the settings block, 0x0078BD20 reads the
// 0x00100000..0x02000000 family back out and 0x0078BDA0 the 0x20000000
// family. The polarity of those chains is the whole content of the
// functions, so they are written as if-chains in the original's order rather
// than folded into arithmetic.
//
// The third is a fixed array of 0x20-byte names with its count at +0x84 and
// a ceiling of four: 0x0078B4E0 appends to it and 0x0078B530 removes from it
// by shifting the tail down.
//
// The inlined `rep stos` and `rep movs` fills are written as __builtin_memset
// and __builtin_memcpy, the way FastMemAlloc already stands in for the fill
// the original inlines there.

namespace nfs::str {
unsigned Length(const char* text);
char* Copy(char* dst, const char* src);
char* CopyN(char* dst, const char* src, unsigned count);
int Compare(const char* left, const char* right);
char* FindChar(char* text, int ch);
}  // namespace nfs::str

namespace nfs::net {
unsigned SelectedWord_835b40(const void* self);
}  // namespace nfs::net

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void* Ptr(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two Win32 refcount imports the game reaches through its own IAT slots.
using CounterFn = long NFS_STDCALL(long*);

void CountThroughSlot(unsigned slot, unsigned counter) {
    (*Global<CounterFn*>(slot))(reinterpret_cast<long*>(counter));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// The lock-and-count pair, in the order the original writes it: the section
// first, then the increment; the decrement first, then the section.
void EnterGuard(unsigned lock, unsigned counter) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(lock));
    CountThroughSlot(NFS_IMPORT_AT(InterlockedIncrement), counter);
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

void LeaveGuard(unsigned lock, unsigned counter) {
    CountThroughSlot(NFS_IMPORT_AT(InterlockedDecrement), counter);
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(lock));
}

// The selector 0x00835B40 answers for a record, and -1 stands in for the
// record that is not there. Four functions below open with exactly this.
unsigned SelectionOf(void* record) {
    if (record == nullptr) {
        return 0xffffffffu;
    }
    return nfs::net::SelectedWord_835b40(record);
}

// Two of the game's own cdecl helpers that take a record and that selector.
using PairFn = unsigned(void*, unsigned);

}  // namespace

// ------------------------------------------------------------ publisher ----

// 0x0078B090. Build a 0x218-byte frame -- a two-byte length at +0x04, a tag
// of 5 or 6 at +0x06 and the caller's record from +0x08 on -- and hand it to
// 0x0083F5D0 under the 0x009B42B8 guard. The tag is 6 when the flag byte is
// zero and 5 otherwise; the original writes it before it reloads eax with the
// length, which is why the byte and the word do not collide.
//
// src/game/net/legacy/telemetry.cpp reaches this address from Publish_7921d0, and
// names the code that lives here -- `CodeAt`. The signature is spelled the way
// that call site spells it -- ecx is dead in the body, but a thiscall with four
// stack arguments drops the same 0x10 the original's `ret` does.
int NFS_THISCALL Publish_78b090(void* /* unused ecx */, void* sink,
                                const void* record, int length, int flag) {
    unsigned char frame[0x218];
    frame[6] = static_cast<unsigned char>(flag == 0 ? 6 : 5);
    ::nfs::CopyBlock(frame + 8, record, static_cast<unsigned>(length));
    frame[4] = static_cast<unsigned char>(static_cast<unsigned>(length) & 0xffu);
    frame[5] =
        static_cast<unsigned char>((static_cast<unsigned>(length) >> 8) & 0xffu);

    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    const int answer =
        ::nfs::CodeAt<int(void*, void*, int)>(0x0083f5d0u)(sink, frame, 1);
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    return answer;
}

// 0x0078B120. Look a record up with 0x0083F690 under the same guard and
// report whether it was found. The extra answer goes out through the third
// argument: the byte the record keeps at +0x06 compared against 5 -- the same
// 5 that 0x0078B090 writes as its tag. Both the lookup and the release happen
// before that byte is read.
bool NFS_STDCALL LookupAndTag_78b120(void* key, void* record,
                                     unsigned char* found_is_five) {
    if (key == nullptr) {
        return false;
    }

    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    void* const answer =
        ::nfs::CodeAt<void*(void*, void*, int)>(0x0083f690u)(key, record, 1);
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));

    if (answer == nullptr) {
        return false;
    }
    *found_is_five = static_cast<unsigned char>(At<unsigned char>(record, 0x6) == 5);
    return true;
}

// 0x0078B230. Hand 0x0083FFA0 the pair of globals and answer with the first
// of them. Nothing calls it in the image.
void* Register_78b230() {
    ::nfs::CodeAt<void(void*, void*)>(0x0083ffa0u)(
        reinterpret_cast<void*>(NFS_AT(bss_009B4BA0)),
        reinterpret_cast<void*>(NFS_AT(bss_009B417C)));
    return reinterpret_cast<void*>(NFS_AT(bss_009B4BA0));
}

// ------------------------------------------------------ availability -------

__attribute__((naked, noipa))
uint8_t NFS_THISCALL OnlineSessionRuntimePrefix::ReadGateFlag(
    const OnlineSessionRuntimePrefix*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(OnlineSessionRuntimePrefix, field_04))
                 : "eax", "memory");
}

__attribute__((naked, noipa))
void NFS_THISCALL OnlineSessionRuntimePrefix::WriteAvailabilityFlag(
    OnlineSessionRuntimePrefix*, uint8_t) {
    asm volatile("movb 4(%%esp),%%al\n\tmovb %%al,%c0(%%ecx)\n\tret $4"
                 :: "i"(offsetof(OnlineSessionRuntimePrefix, field_12))
                 : "eax", "memory");
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL RetailOnlineReady(
    const OnlineSessionRuntimePrefix*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// 0x0078B260. Three answers about whether the online path is open, with the
// byte at +0x10 as a sticky "no". Ask 0x0083CD40 for 'plug' first: no answer
// means the feature is off for good, and the byte is set so the two queries
// are never made again. With 'plug' present, 'onln' decides -- absent it is
// 2, present the answer is the flag byte at +0x12 reduced to 0 or 1.
int NFS_THISCALL Availability_78b260(void* self) {
    auto* const session = static_cast<OnlineSessionRuntimePrefix*>(self);
    if (session->field_10 == 0) {
        if (SocketSubsystem::Query(SocketQuery::Plugin) != 0) {
            if (SocketSubsystem::Query(SocketQuery::Online) == 0) {
                return 2;
            }
            return session->field_12 != 0 ? 1 : 0;
        }
    }

    session->field_10 = 1;
    return 1;
}

// -------------------------------------------------------- record fields ----

// 0x0078B310. Clear the whole object: the word at +0x00, 0x84 bytes from
// +0x04 on, and five flag bytes scattered past them. The object comes back.
void* NFS_THISCALL Clear_78b310(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned char>(self, 0x88) = 0;
    At<unsigned char>(self, 0xd0) = 0;
    At<unsigned char>(self, 0x130) = 0;
    At<unsigned char>(self, 0x138) = 0;
    At<unsigned char>(self, 0x144) = 0;
    __builtin_memset(Ptr(self, 0x04), 0, 0x21 * 4);
    return self;
}

// 0x0078B360. Whether the record's selector is 6. The original spells the
// comparison `sub 6; neg; sbb; inc`, which answers 1 on equal.
int NFS_THISCALL SelectionIsSix_78b360(void* self) {
    return nfs::net::SelectedWord_835b40(At<void*>(self, 0x00)) == 6u ? 1 : 0;
}

// 0x0078B380. The record's selector, or -1 when there is no record.
unsigned NFS_THISCALL SelectionOrNone_78b380(void* self) {
    return SelectionOf(At<void*>(self, 0x00));
}

// 0x0078B3A0. That selector handed to 0x00835B20 together with the record it
// came from. Both branches of the original end in the same call; only the
// selector differs.
unsigned NFS_THISCALL Field_78b3a0(void* self) {
    const unsigned selection = SelectionOf(At<void*>(self, 0x00));
    return ::nfs::Named<PairFn>(&::nfs::net::StateIf_835b20)(At<void*>(self, 0x00), selection);
}

// 0x0078B3F0. Copy 0x84 bytes out of whatever 0x00835B50 points at into the
// object from +0x04 on. That helper answers the record plus 0x7C when its
// second argument is zero, so the null test guards a wrap, not a lookup.
void* NFS_THISCALL Load_78b3f0(void* self) {
    void* const source =
        ::nfs::Named<void*(void*, unsigned)>(&::nfs::net::Block_835b50)(At<void*>(self, 0x00), 0);
    if (source != nullptr) {
        __builtin_memcpy(Ptr(self, 0x04), source, 0x21 * 4);
    }
    return source;
}

// 0x0078B420. The same field as 0x0078B3A0, compared against 2.
int NFS_THISCALL FieldIsTwo_78b420(void* self) {
    const unsigned selection = SelectionOf(At<void*>(self, 0x00));
    return ::nfs::Named<PairFn>(&::nfs::net::StateIf_835b20)(At<void*>(self, 0x00), selection) == 2u
               ? 1
               : 0;
}

// 0x0078B450. 0x00836590 asked for one of the record's slots. The argument
// names the slot except when it is 7, and then the slot comes from the
// record's own selector instead. The original leaves the argument in eax on
// the path where it is not 7, which is what makes the two paths one call.
unsigned NFS_THISCALL Slot_78b450(void* self, unsigned which) {
    unsigned selection = which;
    if (which == 7u) {
        selection = SelectionOf(At<void*>(self, 0x00));
    }
    return ::nfs::CodeAt<PairFn>(0x00836590u)(At<void*>(self, 0x00), selection);
}

// 0x0078B490. The same slot, passed on through 0x00835BB0.
unsigned NFS_THISCALL Index_78b490(void* self, unsigned which) {
    unsigned selection = which;
    if (which == 7u) {
        selection = SelectionOf(At<void*>(self, 0x00));
    }
    const unsigned slot =
        ::nfs::CodeAt<PairFn>(0x00836590u)(At<void*>(self, 0x00), selection);
    return ::nfs::CodeAt<PairFn>(0x00835bb0u)(At<void*>(self, 0x00), slot);
}

// ------------------------------------------------------------ name list ----

// 0x0078B4E0. Append a name to the array of four 0x20-byte slots that starts
// at +0x04, with the count at +0x84. Everything is a reason to do nothing:
// no record at +0x00, no text, empty text, four names already there. The
// count is signed and the ceiling is the only bound -- a negative count would
// index backwards here exactly as it does in the original.
void NFS_THISCALL Append_78b4e0(void* self, const char* text) {
    if (At<void*>(self, 0x00) == nullptr) {
        return;
    }
    if (text == nullptr || text[0] == '\0') {
        return;
    }

    const int count = At<int>(self, 0x84);
    if (count >= 4) {
        return;
    }

    nfs::str::Copy(static_cast<char*>(self) + 4 + count * 0x20, text);
    At<int>(self, 0x84) = At<int>(self, 0x84) + 1;
}

// 0x0078B530. Remove a name from that array: find the slot whose text
// matches, empty it, then walk the tail down one slot each and drop the
// count. The original empties the slot it copied FROM after each move, so
// the last slot is left with a zero first byte and the rest of its bytes
// standing; that is transcribed rather than tidied.
void NFS_THISCALL Remove_78b530(void* self, const char* text) {
    if (At<void*>(self, 0x00) == nullptr) {
        return;
    }
    if (text == nullptr || text[0] == '\0') {
        return;
    }
    if (At<int>(self, 0x84) <= 0) {
        return;
    }

    int index = 0;
    char* entry = static_cast<char*>(self) + 4;
    while (nfs::str::Compare(entry, text) != 0) {
        ++index;
        entry += 0x20;
        if (index >= At<int>(self, 0x84)) {
            return;
        }
    }

    entry[0] = '\0';

    ++index;
    char* moving = static_cast<char*>(self) + 4 + index * 0x20;
    while (index < At<int>(self, 0x84)) {
        nfs::str::Copy(moving - 0x20, moving);
        moving[0] = '\0';
        ++index;
        moving += 0x20;
    }

    At<int>(self, 0x84) = At<int>(self, 0x84) - 1;
}

// 0x0078B5E0. The free-standing form of 0x0078B3F0: only kind 3 does
// anything, and then 0x84 bytes go from whatever 0x00835B50 answers into the
// fourth argument at +0x04. The second argument is never read.
void Load_78b5e0(void* record, void* /* unused */, unsigned kind, void* dest) {
    if (kind != 3u) {
        return;
    }
    void* const source =
        ::nfs::Named<void*(void*, unsigned)>(&::nfs::net::Block_835b50)(record, 0);
    if (source == nullptr) {
        return;
    }
    __builtin_memcpy(Ptr(dest, 0x04), source, 0x21 * 4);
}

// 0x0078B670. Put a string into the 0x400-byte buffer at 0x009B479C under
// the 0x009B441C guard, truncated to 0x3FF so the terminator always fits.
void NFS_THISCALL Store_78b670(void* /*self*/, const char* text) {
    if (text == nullptr) {
        return;
    }
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    nfs::str::CopyN(reinterpret_cast<char*>(NFS_AT(bss_009B479C)), text, 0x3ff);
    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
}

// 0x0078B6C0. Ask 0x00840C60 for the 'serv' field of the owner at +0x38.
void* NFS_THISCALL Serv_78b6c0(void* self) {
    return ::nfs::Named<void*(void*, unsigned)>(&::nfs::net::FieldForTag_840c60)(At<void*>(self, 0x38),
                                                           0x73657276u);
}

// 0x0078B700. The same for 'conf', and null when there is no owner.
void* NFS_THISCALL Conf_78b700(void* self) {
    void* const owner = At<void*>(self, 0x38);
    if (owner == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<void*(void*, unsigned)>(&::nfs::net::FieldForTag_840c60)(owner, 0x636f6e66u);
}

// 0x0078B730. The length of the second argument, and zero when it is null.
// The first argument is never read; the original loads eax straight from the
// second slot, so the zero answer is the null pointer itself.
unsigned Length_78b730(void* /* unused */, const char* text) {
    if (text == nullptr) {
        return 0;
    }
    return nfs::str::Length(text);
}

// 0x0078B740. Empty the module's globals: two flags, a word, four 0x10-byte
// slots from 0x009B475C on and the head of the 0x400-byte buffer at
// 0x009B479C.
//
void ClearGlobals_78b740() {
    ClearReportingState();
}

// 0x0078B780. The larger reset: 0x84 bytes from +0x04, 0x21 bytes from +0x88,
// 0x84 more from +0xAC, and 0x78 bytes of the global block at 0x009B3E20.
// The object comes back.
//
// The global block goes through an opaque pointer for the same reason the
// range in 0x0078B740 does: written as a constant, GCC unrolls the fill into
// stores displaced off a base and one of them names 0x009B3E1C, which is an
// address the original does not have.
void* NFS_THISCALL Reset_78b780(void* self) {
    __builtin_memset(Ptr(self, 0x04), 0, 0x21 * 4);
    __builtin_memset(Ptr(self, 0x88), 0, 0x21);
    __builtin_memset(Ptr(self, 0xac), 0, 0x21 * 4);

    void* block = &SessionTierPoints();
    __asm__("" : "+r"(block));
    __builtin_memset(block, 0, sizeof(TierPointTable));
    return self;
}

// 0x0078B7D0. The middle piece of that reset on its own: 0x21 bytes at +0x88,
// eight words and the byte behind them. The answer is the zero it filled with.
unsigned NFS_THISCALL ClearBlock_78b7d0(void* self) {
    __builtin_memset(Ptr(self, 0x88), 0, 0x21);
    return 0;
}

// ---------------------------------------------------------- slot tables ----

// 0x0078B800. A slot number built from a base and two small selectors, as
// three rows of three. The third row is also where the first two fall through
// when their inner selector is none of 0, 1 or 2 -- so an unknown kind and an
// unknown position answer differently, and only the position can fail.
int Slot_78b800(int position, int base, int kind) {
    if (kind == 1) {
        if (position == 0) {
            return base + 0x0e;
        }
        if (position == 1) {
            return base + 0x12;
        }
        if (position == 2) {
            return base + 0x16;
        }
    } else if (kind == 2) {
        if (position == 0) {
            return base + 0x1b;
        }
        if (position == 1) {
            return base + 0x1f;
        }
        if (position == 2) {
            return base + 0x23;
        }
    }

    if (position == 0) {
        return base + 1;
    }
    if (position == 1) {
        return base + 5;
    }
    if (position == 2) {
        return base + 9;
    }
    return -1;
}

// 0x0078BA60. Six bands of three consecutive values folded onto 0 through 5,
// starting at 5 and with -1 for everything outside. The comparisons are
// signed in the original.
int Band_78ba60(int value) {
    if (value >= 5 && value <= 7) {
        return 0;
    }
    if (value >= 8 && value <= 10) {
        return 1;
    }
    if (value >= 11 && value <= 13) {
        return 2;
    }
    if (value >= 14 && value <= 16) {
        return 3;
    }
    if (value >= 17 && value <= 19) {
        return 4;
    }
    if (value >= 20 && value <= 22) {
        return 5;
    }
    return -1;
}

// ------------------------------------------------------- small setters -----

// 0x0078BAD0. Two words stored crossed over: the first argument lands at
// +0x04 and the second at +0x00.
void NFS_THISCALL StorePair_78bad0(void* self, unsigned first, unsigned second) {
    At<unsigned>(self, 0x04) = first;
    At<unsigned>(self, 0x00) = second;
}

// 0x0078BBA0. Two words stored in order under the 0x009B441C guard. Both
// stores happen before the count comes back down.
void NFS_THISCALL StorePairLocked_78bba0(void* self, unsigned first,
                                         unsigned second) {
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    At<unsigned>(self, 0x00) = first;
    At<unsigned>(self, 0x04) = second;
    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
}

// 0x0078BC00. 0x674 bytes cleared from +0x08 on, and then the first word of
// what was just cleared set to -1.
void NFS_THISCALL ClearTable_78bc00(void* self) {
    ::nfs::ZeroWordsBlock(Ptr(self, 0x08), 0x19du);
    At<unsigned>(self, 0x08) = 0xffffffffu;
}

// 0x0078C0B0. Three handles set to -1 and two flags cleared.
void NFS_THISCALL ResetHandles_78c0b0(void* self) {
    At<unsigned>(self, 0x100) = 0xffffffffu;
    At<unsigned>(self, 0x104) = 0xffffffffu;
    At<unsigned>(self, 0x108) = 0xffffffffu;
    At<unsigned char>(self, 0x10c) = 0;
    At<unsigned char>(self, 0x10d) = 0;
}

// 0x0078C160. The 0x11-byte name field emptied on its own. The object comes
// back.
void* NFS_THISCALL ClearName_78c160(void* self) {
    At<unsigned>(self, 0x00) = 0;
    At<unsigned>(self, 0x04) = 0;
    At<unsigned>(self, 0x08) = 0;
    At<unsigned>(self, 0x0c) = 0;
    At<unsigned char>(self, 0x10) = 0;
    return self;
}

// 0x0078C180. Two words stored under the 0x009B42B8 guard, but the guard is
// taken only when the record at +0x00 is there. The original keeps that
// decision in a byte and re-tests it on the way out, so the stores themselves
// happen either way.
void NFS_THISCALL StorePairIfLive_78c180(void* self, unsigned first,
                                         unsigned second) {
    const bool guarded = At<void*>(self, 0x00) != nullptr;
    if (guarded) {
        EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    }

    At<unsigned>(self, 0x04) = first;
    At<unsigned>(self, 0x08) = second;

    if (guarded) {
        LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    }
}

// -------------------------------------------------------- record lookup ----

// 0x0078BCE0. The text after the first '.' in the name a record keeps at
// +0x28, copied into the 0x20-byte scratch at 0x009B4BE0. The record is the
// argument, or the one embedded at +0x1C when there is no argument; a first
// word of -1 means there is nothing to read.
char* NFS_THISCALL Suffix_78bce0(void* self, void* record) {
    void* const chosen = (record != nullptr) ? record : Ptr(self, 0x1c);
    if (At<int>(chosen, 0x00) == -1) {
        return nullptr;
    }

    char* const dot =
        nfs::str::FindChar(static_cast<char*>(Ptr(chosen, 0x28)), '.');
    if (dot == nullptr) {
        return nullptr;
    }

    nfs::str::CopyN(&NFS_OBJ(bss_009B4BE0, .value[0]), dot + 1, 0x20);
    return &NFS_OBJ(bss_009B4BE0, .value[0]);
}

// 0x0078BD20. The lowest of the six flag bits at +0x0C reduced to 0 through
// 5, and 6 when none of them is set. The order of the tests is the order of
// the answers and 0x00100000 is the first, so the value 6 is what the
// original loads BEFORE the first test and keeps only by falling off the end.
int NFS_THISCALL Level_78bd20(void* self, void* record) {
    void* const chosen = (record != nullptr) ? record : Ptr(self, 0x1c);
    const unsigned flags = At<unsigned>(chosen, 0x0c);

    if ((flags & 0x00100000u) != 0) {
        return 0;
    }
    if ((flags & 0x00200000u) != 0) {
        return 1;
    }
    if ((flags & 0x00400000u) != 0) {
        return 2;
    }
    if ((flags & 0x00800000u) != 0) {
        return 3;
    }
    if ((flags & 0x01000000u) != 0) {
        return 4;
    }
    if ((flags & 0x02000000u) != 0) {
        return 5;
    }
    return 6;
}

// 0x0078BDA0. The other end of the same word, the 0x80000000/0x40000000/
// 0x20000000 family, read under the 0x009B441C guard.
//
// Two things decide the shape. The record is the argument when there is one;
// with no argument the embedded record at +0x1C is used, but only if its
// first word is not negative -- and a negative one there with no argument is
// the single early answer of -1. And the guard is released on that path too,
// which is why the answer is carried out in a register rather than returned
// from inside.
int NFS_THISCALL Mode_78bda0(void* self, void* record) {
    EnterGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));

    void* chosen;
    if (record != nullptr) {
        chosen = record;
    } else if (At<int>(self, 0x1c) >= 0) {
        chosen = Ptr(self, 0x1c);
    } else {
        LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
        return -1;
    }

    const int flags = At<int>(chosen, 0x0c);
    int answer = -1;
    if (flags < 0) {
        answer = 0;
    } else if ((flags & 0x40000000) != 0) {
        answer = 1;
    } else if ((flags & 0x20000000) != 0) {
        answer = 2;
    }

    LeaveGuard(NFS_AT(lobbyRequestMutex), NFS_AT(lobbyRequestCounter));
    return answer;
}

// 0x0078BE30. The field 0x0083E3A0 answers for the owner at +0x0C, and null
// when there is no owner.
void* NFS_THISCALL Field_78be30(void* self) {
    void* const owner = At<void*>(self, 0x0c);
    if (owner == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<void*>(::nfs::net::FilteredList::CountVisible(::nfs::net::FilteredList::Borrow(owner)));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078BE50. Element `index` of the container at +0x0C. The container is not
// tested here -- 0x0083E3B0 answers null for a null one.
void* NFS_THISCALL Element_78be50(void* self, int index) {
    return ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(self, 0x0c)), index);
}

// 0x0078BE70. Find the element of the container at +0x10 whose name at +0x04
// equals the object's own name at +0x2C.
//
// The index argument splits the function in two. Zero means search: walk from
// 0 to the count at +0x40 and stop at the first match, answering null when
// the walk runs out and answering the element itself the moment the container
// hands back a null one. A non-zero index means check that one element only,
// and there the polarity is the other way round -- a MATCH is what sends the
// answer back to element zero instead, and a mismatch answers the element
// that was asked for.
void* NFS_THISCALL Find_78be70(void* self, int index) {
    auto* const lobby = static_cast<::nfs::frontend::LobbyGameSessions*>(self);
    const char* const wanted = static_cast<const char*>(Ptr(self, 0x2c));

    if (index == 0) {
        if (lobby->field_40 <= 0) {
            return nullptr;
        }

        int at = 0;
        for (;;) {
            void* const item =
                ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(lobby->field_10), at);
            if (item == nullptr) {
                return item;
            }
            if (nfs::str::Compare(static_cast<const char*>(Ptr(item, 0x04)),
                                  wanted) == 0) {
                return item;
            }
            ++at;
            if (at >= lobby->field_40) {
                return nullptr;
            }
        }
    }

    void* const item =
        ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(lobby->field_10), index);
    if (item == nullptr) {
        return item;
    }
    if (nfs::str::Compare(static_cast<const char*>(Ptr(item, 0x04)), wanted) !=
        0) {
        return item;
    }
    return ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(lobby->field_10), 0);
}

// 0x0078C0E0. Whether the field the owner at +0x0C answers with is the one
// already recorded at +0xF4. No owner answers true.
bool NFS_THISCALL Matches_78c0e0(void* self) {
    void* const owner = At<void*>(self, 0x0c);
    if (owner == nullptr) {
        return true;
    }
    return At<void*>(self, 0xf4) == reinterpret_cast<void*>(::nfs::net::FilteredList::CountVisible(::nfs::net::FilteredList::Borrow(owner)));
}

// 0x0078C240. The word behind the record's table: 0x0085CE00 moves the record
// on by 0x190 and the word there is read under the 0x009B42B8 guard. Both the
// read and the null answer happen inside the guard; only the answer leaves it.
void* NFS_THISCALL TableWord_78c240(void* self) {
    void* const record = At<void*>(self, 0x00);
    if (record == nullptr) {
        return nullptr;
    }

    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    auto* const table = ReportingSessionRoster::LocateTable(record);
    if (table == nullptr) {
        LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
        return nullptr;
    }

    void* const answer = *reinterpret_cast<void**>(table);
    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    return answer;
}

// 0x0078C380. Entry `index` of that same table, whose entries are 0xB0 bytes
// each and start at +0x08, with the count in the first word. The bound is
// `index <= count` and signed, which is one past what the count says -- the
// original's `jg`, not a `jge`.
void* NFS_THISCALL Entry_78c380(void* self, int index) {
    void* const record = At<void*>(self, 0x00);
    if (record == nullptr) {
        return nullptr;
    }

    EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));

    unsigned char* const table = reinterpret_cast<unsigned char*>(
        ReportingSessionRoster::LocateTable(record));
    void* answer = nullptr;
    if (table != nullptr) {
        const int count = *reinterpret_cast<const int*>(table);
        if (count != 0 && index <= count) {
            answer = table + index * 0xb0 + 8;
        }
    }

    LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    return answer;
}

// ------------------------------------------------------------- settings ----

// 0x0078BF10. Rewrite the caller's flag word from the settings block that
// lives 0x134 bytes into the object behind 0x0091CF90.
//
// Every bit is cleared into the word in memory first and only then set, and
// the word is written back after each step rather than once at the end --
// that is the original's shape and it is kept, because anything reading the
// word from another thread sees the same sequence of values.
//
// The flag bytes are compared against 1 exactly, not against zero. The two
// numeric fields at the end each map onto their own family of bits, and a
// value outside the family leaves the word with that family cleared.
void NFS_STDCALL SyncFlags_78bf10(unsigned* flags) {
    const unsigned char* const settings =
        Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x134;

    unsigned value = *flags & ~0x00000200u;
    *flags = value;
    if (settings[0x0d] == 1) {
        value |= 0x00000200u;
        *flags = value;
    }

    value = *flags & ~0x00000400u;
    *flags = value;
    if (settings[0x0f] == 1) {
        value |= 0x00000400u;
        *flags = value;
    }

    value = *flags & ~0x00002000u;
    *flags = value;
    if (settings[0x2b] == 1) {
        value |= 0x00002000u;
        *flags = value;
    }

    value = *flags & ~0x00000800u;
    *flags = value;
    if (settings[0x0e] == 1) {
        value |= 0x00000800u;
        *flags = value;
    }

    value = *flags & ~0x00001000u;
    *flags = value;
    if (settings[0x5d] == 1) {
        value |= 0x00001000u;
        *flags = value;
    }

    // The top three bits, tested in the order 1, 0, 2 -- the original compares
    // against its held 1 first, so that is the order kept here.
    value = *flags & 0x1fffffffu;
    *flags = value;
    const int mode = *reinterpret_cast<const int*>(settings + 0x34);
    if (mode == 1) {
        value |= 0x80000000u;
        *flags = value;
    } else if (mode == 0) {
        value |= 0x40000000u;
        *flags = value;
    } else if (mode == 2) {
        value |= 0x20000000u;
        *flags = value;
    }

    value = *flags & ~0x00000001u;
    *flags = value;
    if (settings[0x3f] == 1) {
        value |= 0x00000001u;
        *flags = value;
    }

    value = *flags & ~0x00004000u;
    *flags = value;
    if (settings[0x44] == 1) {
        value |= 0x00004000u;
        *flags = value;
    }

    // The six-bit family 0x0078BD20 reads back out.
    value = *flags & 0xfc0fffffu;
    *flags = value;
    const int level = *reinterpret_cast<const int*>(settings + 0x2c);
    if (level == 0) {
        value |= 0x00100000u;
        *flags = value;
    } else if (level == 1) {
        value |= 0x00200000u;
        *flags = value;
    } else if (level == 2) {
        value |= 0x00400000u;
        *flags = value;
    } else if (level == 3) {
        value |= 0x00800000u;
        *flags = value;
    } else if (level == 4) {
        value |= 0x01000000u;
        *flags = value;
    } else if (level == 5) {
        value |= 0x02000000u;
        *flags = value;
    }
}

// -------------------------------------------------------------- relays -----

// 0x0078C110. A callback relay: 0x0079C840 registers this address itself, and
// what it relays to is the handler the third argument keeps at +0x14. The
// original rewrites its own three argument slots in place and tail-jumps, so
// the handler is cdecl with three arguments of its own -- a callee-cleaning
// one would take the slots down twice, once here and once in the caller that
// pushed them. The first two arguments are never read.
//
// With no handler the original returns with the third argument still in eax,
// which is what the null answer here spells out.
void* Relay_78c110(void* /* unused */, void* /* unused */, void* target) {
    using HandlerFn = void* (*)(int, void*, void*);

    const HandlerFn handler = At<HandlerFn>(target, 0x14);
    if (handler == nullptr) {
        return target;
    }
    return handler(1, Ptr(target, 0x1c), At<void*>(target, 0x18));
}

// 0x0078C410. Copy a record out of a larger one: two words from +0x20 and
// +0x220, 0x40 bytes from +0x1E0, and then the name at +0x08 into +0x48. The
// last copy is a tail jump onto Str_Copy in the original, so its answer --
// the destination -- is this function's answer too.
char* Copy_78c410(void* dest, void* source) {
    At<unsigned>(dest, 0x00) = At<unsigned>(source, 0x20);
    At<unsigned>(dest, 0x04) = At<unsigned>(source, 0x220);
    __builtin_memcpy(Ptr(dest, 0x08), Ptr(source, 0x1e0), 0x10 * 4);
    return nfs::str::Copy(static_cast<char*>(Ptr(dest, 0x48)),
                          static_cast<const char*>(Ptr(source, 0x08)));
}

// 0x0078C450. The same shape one record smaller: two words from +0x14 and
// +0x18 and two names, from +0x1C into +0x08 and from +0x04 into +0x48.
void Copy_78c450(void* dest, void* source) {
    At<unsigned>(dest, 0x00) = At<unsigned>(source, 0x14);
    At<unsigned>(dest, 0x04) = At<unsigned>(source, 0x18);
    nfs::str::Copy(static_cast<char*>(Ptr(dest, 0x08)),
                   static_cast<const char*>(Ptr(source, 0x1c)));
    nfs::str::Copy(static_cast<char*>(Ptr(dest, 0x48)),
                   static_cast<const char*>(Ptr(source, 0x04)));
}

// 0x007A1640. cdecl, no arguments: drain what has arrived for every entry
// of the session table. Nothing happens unless 0x009B4220 is positive. Each
// entry (0x0078C380) in state three (+0x88) has its source at +0x9C read out
// with 0x0083F690 under the 0x009B42B8 guard, one frame at a time into the
// 0x218-byte buffer, until the source is gone or answers nothing; each frame
// goes to 0x007A1400 with the entry's index, the payload from +0x08, the
// length word at +0x04 and whether the tag byte at +0x06 is five. The
// session state is stepped (0x007A0320) whenever the table was reached.
using DrainFrameFn = void*(void* source, void* frame, int take);

void DrainArrivals_7a1640() {
    if (Global<int>(NFS_AT(networkSessionPumpState)) <= 0) {
        return;
    }
    void* const table = ::nfs::net::ReportingRuntime::Global();
    const int count = reinterpret_cast<int>(
        ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::net::TableWord_78c240)(table));
    for (int index = 0; index < count; ++index) {
        void* const entry =
            ::nfs::Named<void* NFS_THISCALL(void*, int)>(&::nfs::net::Entry_78c380)(table, index);
        if (At<int>(entry, 0x88) != 3) {
            continue;
        }
        for (;;) {
            void* const source = At<void*>(entry, 0x9c);
            if (source == nullptr) {
                break;
            }
            unsigned char frame[0x218];
            EnterGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
            void* const taken =
                ::nfs::CodeAt<DrainFrameFn>(0x0083f690u)(source, frame, 1);
            LeaveGuard(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
            if (taken == nullptr) {
                break;
            }
            const unsigned bytes = static_cast<unsigned>(frame[4]) |
                                   (static_cast<unsigned>(frame[5]) << 8);
            SessionPacketDispatcher::Dispatch(
                static_cast<unsigned>(index), frame + 8, bytes, frame[6] == 5 ? 1u : 0u);
        }
    }
    ::nfs::Named<void()>(&::nfs::net::StepSessionState_7a0320)();
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078b090, nfs::net::Publish_78b090);
NFS_DIAGNOSTIC_CODE(0x0078b090, nfs::net::Publish_78b090);
NFS_BIND_CODE(0x0078b120, nfs::net::LookupAndTag_78b120);
NFS_DIAGNOSTIC_CODE(0x0078b120, nfs::net::LookupAndTag_78b120);
NFS_BIND_CODE(0x0078b230, nfs::net::Register_78b230);
NFS_DIAGNOSTIC_CODE(0x0078b230, nfs::net::Register_78b230);
NFS_BIND_CODE(0x0078b260, nfs::net::Availability_78b260);
NFS_DIAGNOSTIC_CODE(0x0078b260, nfs::net::Availability_78b260);
NFS_BIND_CODE(0x0078b310, nfs::net::Clear_78b310);
NFS_DIAGNOSTIC_CODE(0x0078b310, nfs::net::Clear_78b310);
NFS_BIND_CODE(0x0078b360, nfs::net::SelectionIsSix_78b360);
NFS_DIAGNOSTIC_CODE(0x0078b360, nfs::net::SelectionIsSix_78b360);
NFS_BIND_CODE(0x0078b380, nfs::net::SelectionOrNone_78b380);
NFS_DIAGNOSTIC_CODE(0x0078b380, nfs::net::SelectionOrNone_78b380);
NFS_BIND_CODE(0x0078b3a0, nfs::net::Field_78b3a0);
NFS_DIAGNOSTIC_CODE(0x0078b3a0, nfs::net::Field_78b3a0);
NFS_BIND_CODE(0x0078b3f0, nfs::net::Load_78b3f0);
NFS_DIAGNOSTIC_CODE(0x0078b3f0, nfs::net::Load_78b3f0);
NFS_BIND_CODE(0x0078b420, nfs::net::FieldIsTwo_78b420);
NFS_DIAGNOSTIC_CODE(0x0078b420, nfs::net::FieldIsTwo_78b420);
NFS_BIND_CODE(0x0078b450, nfs::net::Slot_78b450);
NFS_DIAGNOSTIC_CODE(0x0078b450, nfs::net::Slot_78b450);
NFS_BIND_CODE(0x0078b490, nfs::net::Index_78b490);
NFS_DIAGNOSTIC_CODE(0x0078b490, nfs::net::Index_78b490);
NFS_BIND_CODE(0x0078b4e0, nfs::net::Append_78b4e0);
NFS_DIAGNOSTIC_CODE(0x0078b4e0, nfs::net::Append_78b4e0);
NFS_BIND_CODE(0x0078b530, nfs::net::Remove_78b530);
NFS_DIAGNOSTIC_CODE(0x0078b530, nfs::net::Remove_78b530);
NFS_BIND_CODE(0x0078b5e0, nfs::net::Load_78b5e0);
NFS_DIAGNOSTIC_CODE(0x0078b5e0, nfs::net::Load_78b5e0);
NFS_BIND_CODE(0x0078b670, nfs::net::Store_78b670);
NFS_DIAGNOSTIC_CODE(0x0078b670, nfs::net::Store_78b670);
NFS_BIND_CODE(0x0078b6c0, nfs::net::Serv_78b6c0);
NFS_DIAGNOSTIC_CODE(0x0078b6c0, nfs::net::Serv_78b6c0);
NFS_BIND_CODE(0x0078b700, nfs::net::Conf_78b700);
NFS_DIAGNOSTIC_CODE(0x0078b700, nfs::net::Conf_78b700);
NFS_BIND_CODE(0x0078b730, nfs::net::Length_78b730);
NFS_DIAGNOSTIC_CODE(0x0078b730, nfs::net::Length_78b730);
NFS_BIND_CODE(0x0078b740, nfs::net::ClearGlobals_78b740);
NFS_DIAGNOSTIC_CODE(0x0078b740, nfs::net::ClearGlobals_78b740);
NFS_BIND_CODE(0x0078b780, nfs::net::Reset_78b780);
NFS_DIAGNOSTIC_CODE(0x0078b780, nfs::net::Reset_78b780);
NFS_BIND_CODE(0x0078b7d0, nfs::net::ClearBlock_78b7d0);
NFS_DIAGNOSTIC_CODE(0x0078b7d0, nfs::net::ClearBlock_78b7d0);
NFS_BIND_CODE(0x0078b800, nfs::net::Slot_78b800);
NFS_DIAGNOSTIC_CODE(0x0078b800, nfs::net::Slot_78b800);
NFS_BIND_CODE(0x0078ba60, nfs::net::Band_78ba60);
NFS_DIAGNOSTIC_CODE(0x0078ba60, nfs::net::Band_78ba60);
NFS_BIND_CODE(0x0078bad0, nfs::net::StorePair_78bad0);
NFS_DIAGNOSTIC_CODE(0x0078bad0, nfs::net::StorePair_78bad0);
NFS_BIND_CODE(0x0078bba0, nfs::net::StorePairLocked_78bba0);
NFS_DIAGNOSTIC_CODE(0x0078bba0, nfs::net::StorePairLocked_78bba0);
NFS_BIND_CODE(0x0078bc00, nfs::net::ClearTable_78bc00);
NFS_DIAGNOSTIC_CODE(0x0078bc00, nfs::net::ClearTable_78bc00);
NFS_BIND_CODE(0x0078bce0, nfs::net::Suffix_78bce0);
NFS_DIAGNOSTIC_CODE(0x0078bce0, nfs::net::Suffix_78bce0);
NFS_BIND_CODE(0x0078bd20, nfs::net::Level_78bd20);
NFS_DIAGNOSTIC_CODE(0x0078bd20, nfs::net::Level_78bd20);
NFS_BIND_CODE(0x0078bda0, nfs::net::Mode_78bda0);
NFS_DIAGNOSTIC_CODE(0x0078bda0, nfs::net::Mode_78bda0);
NFS_BIND_CODE(0x0078be30, nfs::net::Field_78be30);
NFS_DIAGNOSTIC_CODE(0x0078be30, nfs::net::Field_78be30);
NFS_BIND_CODE(0x0078be50, nfs::net::Element_78be50);
NFS_DIAGNOSTIC_CODE(0x0078be50, nfs::net::Element_78be50);
NFS_BIND_CODE(0x0078be70, nfs::net::Find_78be70);
NFS_DIAGNOSTIC_CODE(0x0078be70, nfs::net::Find_78be70);
NFS_BIND_CODE(0x0078bf10, nfs::net::SyncFlags_78bf10);
NFS_DIAGNOSTIC_CODE(0x0078bf10, nfs::net::SyncFlags_78bf10);
NFS_BIND_CODE(0x0078c0b0, nfs::net::ResetHandles_78c0b0);
NFS_DIAGNOSTIC_CODE(0x0078c0b0, nfs::net::ResetHandles_78c0b0);
NFS_BIND_CODE(0x0078c0e0, nfs::net::Matches_78c0e0);
NFS_DIAGNOSTIC_CODE(0x0078c0e0, nfs::net::Matches_78c0e0);
NFS_BIND_CODE(0x0078c110, nfs::net::Relay_78c110);
NFS_DIAGNOSTIC_CODE(0x0078c110, nfs::net::Relay_78c110);
NFS_BIND_CODE(0x0078c160, nfs::net::ClearName_78c160);
NFS_DIAGNOSTIC_CODE(0x0078c160, nfs::net::ClearName_78c160);
NFS_BIND_CODE(0x0078c180, nfs::net::StorePairIfLive_78c180);
NFS_DIAGNOSTIC_CODE(0x0078c180, nfs::net::StorePairIfLive_78c180);
NFS_BIND_CODE(0x0078c240, nfs::net::TableWord_78c240);
NFS_DIAGNOSTIC_CODE(0x0078c240, nfs::net::TableWord_78c240);
NFS_BIND_CODE(0x0078c380, nfs::net::Entry_78c380);
NFS_DIAGNOSTIC_CODE(0x0078c380, nfs::net::Entry_78c380);
NFS_BIND_CODE(0x007a1640, nfs::net::DrainArrivals_7a1640);
NFS_DIAGNOSTIC_CODE(0x007a1640, nfs::net::DrainArrivals_7a1640);
NFS_BIND_CODE(0x0078c410, nfs::net::Copy_78c410);
NFS_DIAGNOSTIC_CODE(0x0078c410, nfs::net::Copy_78c410);
NFS_BIND_CODE(0x0078c450, nfs::net::Copy_78c450);
NFS_DIAGNOSTIC_CODE(0x0078c450, nfs::net::Copy_78c450);

NFS_BIND_CODE(0x0078b010, nfs::net::RetailOnlineReady);
NFS_DIAGNOSTIC_CODE(0x0078b010, nfs::net::RetailOnlineReady);

NFS_BIND_CODE(0x0078b2f0, nfs::net::OnlineSessionRuntimePrefix::ReadGateFlag);
NFS_DIAGNOSTIC_CODE(0x0078b2f0, nfs::net::OnlineSessionRuntimePrefix::ReadGateFlag);

NFS_BIND_CODE(0x0078b300, nfs::net::OnlineSessionRuntimePrefix::WriteAvailabilityFlag);
NFS_DIAGNOSTIC_CODE(0x0078b300, nfs::net::OnlineSessionRuntimePrefix::WriteAvailabilityFlag);
