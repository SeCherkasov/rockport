#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/sessions/pending_request.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/stats/reporting_players.h"
#include "game/net/legacy/documentparserprefix.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/net/sessions/channel_classification.h"
#include "game/net/legacy/bitstreamrecord.h"
#include "game/world/parameters/response_tuning.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/rooms/lobbychat.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"



// The stretch of 0x0078E8C0..0x00790497, which is one subsystem read straight
// through rather than a set of shapes gathered by form.
//
// What lives here is the session bookkeeping of the network layer: a small
// fixed table of three records at 0x009B4250 with its claim, release and four
// lookups; the two name tables that turn a state number into INITIAL, WAITING,
// CONNECTED and the rest; the bit-stream readers that pull counted bytes,
// words and floats out of the reader at +0x404; and four ring containers, two
// of them guarded by the critical section at 0x009B441C and two by the one at
// 0x009B42B8, each with its own InterlockedIncrement around the walk.
//
// Two things about the group decide most of the code below.
//
// The record table is addressed through a base the compiler must not fold. Each
// of the six functions that walk it carries exactly one literal -- 0x009B4250
// or 0x009B4254 -- and reaches record `i` by adding 0x1C to it `i` times. Spelt
// plainly, three iterations of that loop become three absolute addresses of our
// own, two of which the original never mentions, and `make consts` is right to
// call those foreign. Opaque() below is the barrier that keeps the one literal
// one literal.
//
// The two ring guards are ours already: SystemMutex::Lock and
// SystemMutex::Unlock stand at 0x007EC1BD and 0x007EC1C8, so they are called by name.
// Going through OriginalAt on either address would land on our own jump and
// come straight back here.

namespace nfs::str {
unsigned Length(const char* text);
char* Copy(char* dst, const char* src);
int Compare(const char* left, const char* right);
int Format(char* destination, const char* format, ...);
}  // namespace nfs::str

namespace nfs::net {
unsigned SelectedWord_835b40(const void* self);
}  // namespace nfs::net


namespace nfs::net {

constinit SessionPeerTable activeSessionPeerTable{};

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// A table base the compiler is not allowed to fold offsets into. Written
// plainly, `base[2]` turns the one literal the original carries into three
// literals of our own, and `make consts` is right to call the extra two
// foreign.
inline unsigned char* Opaque(unsigned address) {
    unsigned char* pointer = reinterpret_cast<unsigned char*>(address);
    asm("" : "+r"(pointer));
    return pointer;
}

// The three records of 0x1C bytes at 0x009B4250. Their occupied/free flag is
// the word at +0x04: 0xFFFFFFFF while the slot is free.
constexpr unsigned kRecordStride = kSessionPeerStride;
constexpr unsigned kRecordCount = kSessionPeerCount;

// GetTickCount, InterlockedIncrement and InterlockedDecrement through the
// game's own import slots, exactly as the original reaches them: the same
// three addresses appear on both sides and no windows.h enters src/game.
using TickFn = unsigned NFS_STDCALL();
using InterlockedFn = long NFS_STDCALL(long*);

inline unsigned TickCount() {
    return ((&::nfs::platform::MillisecondTicks))();
}

inline void CountIn(unsigned cell) {
    ((&::nfs::platform::InterlockedIncrement))(
        reinterpret_cast<long*>(cell));
}

inline void CountOut(unsigned cell) {
    ((&::nfs::platform::InterlockedDecrement))(
        reinterpret_cast<long*>(cell));
}

// 0x00652AF0. cdecl (size, tag) onto the game's operator new; the tag is
// pushed by every caller and read by none.
inline void* Allocate(unsigned size, unsigned tag) {
    return ::nfs::CodeAt<void*(unsigned, unsigned)>(0x00652af0u)(size, tag);
}

// 0x007C7250, the game's operator delete. The originals here reach it through
// the five-byte relays at 0x00652B00 and 0x00652B10, and both of those are
// ours; calling a relay by name would put our own jump in front of our own
// code, so the far end is used one hop early.
inline void Release(void* block) {
    ::nfs::memory::runtime::Release(block);
}

// The default of the three name tables: "Unknown" at 0x008B2A54.
inline const char* NameOrDefault(const unsigned* table, unsigned count,
                                 unsigned index) {
    if (index >= count) {
        return reinterpret_cast<const char*>(NFS_AT(unknownTitlecaseText));
    }
    return reinterpret_cast<const char*>(table[index]);
}

const unsigned kNames_78eb30[8] = {
    NFS_AT(rdata_008B6A94, 0xc),  // INITIAL
    NFS_AT(rdata_008B6A80, 0xc),  // WAITING
    NFS_AT(rdata_008B6A68, 0xc),  // CONNECTED
    NFS_AT(rdata_008B6A50, 0xc),  // DESCRIBED
    NFS_AT(rdata_008B6A3C, 0xc),  // LOADING
    NFS_AT(rdata_008B6A2C, 0xc),  // NIS
    NFS_AT(rdata_008B6A18, 0xc),  // READY
    NFS_AT(rdata_008B6A04, 0xc),  // RACING
};

const unsigned kNames_78ed10[8] = {
    NFS_AT(rdata_008B6B38, 0xc),  // INITIAL
    NFS_AT(rdata_008B6B24, 0xc),  // WELCOME
    NFS_AT(rdata_008B6B0C, 0xc),  // WAITJOINS
    NFS_AT(rdata_008B6AF8, 0xc),  // LOADING
    NFS_AT(rdata_008B6AE8, 0xc),  // NIS
    NFS_AT(rdata_008B6AD0, 0xc),  // WAITLOADS
    NFS_AT(rdata_008B6ABC, 0xc),  // READY
    NFS_AT(rdata_008B6AA8, 0xc),  // RACING
};

const unsigned kNames_78ed80[16] = {
    NFS_AT(rdata_008B6C98, 0x4),  // R_SC_WELCOME
    NFS_AT(rdata_008B6C80, 0x4),  // R_BI_CARDESCRIPTION
    NFS_AT(rdata_008B6C6C, 0x4),  // U_BI_CARSPAM
    NFS_AT(rdata_008B6C58, 0x4),  // U_CS_CLOCKSYNC
    NFS_AT(rdata_008B6C3C, 0x4),  // U_SC_CARSPAMCLOCKSYNC
    NFS_AT(rdata_008B6C2C, 0x4),  // U_BI_SCORE
    NFS_AT(rdata_008B6C14, 0x4),  // U_SC_SYNCANIMATION
    NFS_AT(rdata_008B6BFC, 0x4),  // R_BI_DRIVERFINISH
    NFS_AT(rdata_008B6BE8, 0x4),  // R_CS_CLIENTQUIT
    NFS_AT(rdata_008B6BD4, 0x4),  // R_SC_SERVERQUIT
    NFS_AT(rdata_008B6BC0, 0x4),  // R_SC_CLIENTLEFT
    NFS_AT(rdata_008B6BA8, 0x4),  // R_CS_CSTATECHANGE
    NFS_AT(rdata_008B6B90, 0x4),  // R_SC_SSTATECHANGE
    NFS_AT(rdata_008B6B7C, 0x4),  // R_BI_DATACRC
    NFS_AT(rdata_008B6B64, 0x4),  // R_SC_RESTARTLOAD
    NFS_AT(rdata_008B6B4C, 0x4),  // U_BI_STARTRACESYNC
};

}  // namespace

// ---------------------------------------------------------------------------
// A four-word window and the three ways of stepping it
// ---------------------------------------------------------------------------

// 0x0078E8C0. The word in, three words cleared, this back in eax.
void* NFS_THISCALL Construct_78e8c0(void* self, unsigned step) {
    At<unsigned>(self, 0x0) = step;
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    return self;
}

// 0x0078E8F0. The stride at +0x00 divides the argument; the whole part of that
// division walks +0x04 forward and decides what happens to the pair at +0x08
// and +0x0C. A quotient of exactly one hands the running count over to +0x0C
// and starts a new one; anything else -- a jump of two windows or more, or none
// at all -- drops both. The division is signed, as `cdq; idiv` is.
int NFS_THISCALL Step_78e8f0(void* self, int amount) {
    const int stride = At<int>(self, 0x0);
    const int windows = amount / stride;
    At<int>(self, 0x4) += stride * windows;
    const int carried = (windows == 1) ? At<int>(self, 0x8) : 0;
    At<int>(self, 0x8) = 0;
    At<int>(self, 0xc) = carried;
    return carried;
}

// 0x0078E930. The same step, but driven by an absolute position rather than a
// distance, and with a second argument added into the running count afterwards.
// A position still inside the current window -- the distance from +0x04 short
// of one stride -- moves nothing and only adds.
void NFS_THISCALL Accumulate_78e930(void* self, int position, int amount) {
    const int stride = At<int>(self, 0x0);
    const int origin = At<int>(self, 0x4);
    const int distance = position - origin;
    if (distance >= stride) {
        const int windows = distance / stride;
        At<int>(self, 0x4) = origin + stride * windows;
        At<int>(self, 0xc) = (windows == 1) ? At<int>(self, 0x8) : 0;
        At<int>(self, 0x8) = 0;
    }
    At<int>(self, 0x8) += amount;
}

// 0x0078E9A0. The same step again, this one answering the word it just moved
// into +0x0C. On the short path nothing is written and the previous answer
// comes back unchanged.
int NFS_THISCALL Sample_78e9a0(void* self, int position) {
    const int stride = At<int>(self, 0x0);
    const int origin = At<int>(self, 0x4);
    const int distance = position - origin;
    if (distance >= stride) {
        const int windows = distance / stride;
        At<int>(self, 0x4) = origin + stride * windows;
        At<int>(self, 0xc) = (windows == 1) ? At<int>(self, 0x8) : 0;
        At<int>(self, 0x8) = 0;
    }
    return At<int>(self, 0xc);
}

// ---------------------------------------------------------------------------
// Timers
// ---------------------------------------------------------------------------

// 0x0078EA10. The counter at 0x00925B14 scaled by 0.00025.
//
// The widening is written to long double rather than to float because the
// original is `fild; fmul` and nothing in between rounds: a counter past 2^24
// does not survive a trip through a float, and GCC inserts that trip if the
// conversion is spelt with one.
long double ScaledCounter_78ea10() {
    return static_cast<long double>(NFS_OBJ(publishedWallClockTicks))
           * NFS_OBJ(sharedQuarterMillisecond);
}

// 0x0078EA20. Four rates at 0x00905DE8 against four timestamps at 0x009B40A0,
// answering a bit per rate that came due.
//
// Three details of the original decide the shape here.
//
// The elapsed time is subtracted as a signed word and then corrected: a
// negative difference has 2^32 added back to it before the scaling, which is
// how the original reads a wrapped GetTickCount out of a signed `fild`.
//
// Both float comparisons are written so that the unordered outcome takes the
// same branch the original takes. The first is `fcomp` against zero followed by
// `test ah,0x41; jne`, which skips the rate when it is not strictly positive
// and also when the compare said nothing; `!(rate > 0)` is exactly that. The
// second is `fcompp` followed by `test ah,0x41; jp`, and there the parity, not
// the bits, carries the meaning: greater and unordered both leave an even
// number of bits set and both jump away. `!(interval <= elapsed)` is that one.
//
// The arithmetic is long double throughout because the original never leaves
// the x87 stack between the `fild` and the last compare, and nothing there is
// rounded to a narrower type on the way.
//
// The first rate that comes due is always taken. A later one is taken only if
// an earlier one already fired in this pass; where it has not, the walk stops
// where it stands and the answer is zero.
unsigned PollTimers_78ea20() {
    const unsigned now = TickCount() - NFS_OBJ(networkClockEpoch, .ticks);

    const float* const rates = reinterpret_cast<const float*>(
        Opaque(reinterpret_cast<unsigned>(world::ResponseRemapRates())));
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    unsigned char* const stamps = Opaque(NFS_AT(bss_009B40A0));
#else
    // These are the same four words that Start_79f690 seeds independently.
    static constexpr unsigned* stamps[] = {
        &copy::bss_009B40A0, &copy::bss_009B40A4,
        &copy::bss_009B40A8, &copy::bss_009B40AC,
    };
#endif

    unsigned fired = 0u;
    for (unsigned index = 0; index < 4u; ++index) {
        const float rate = rates[index];
        if (!(rate > NFS_OBJ(sharedFloatZero))) {
            continue;
        }

#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
        unsigned* const stamp = reinterpret_cast<unsigned*>(stamps + index * 4u);
#else
        unsigned* const stamp = stamps[index];
#endif
        const int distance = static_cast<int>(now - *stamp);

        long double elapsed = static_cast<long double>(distance);
        if (distance < 0) {
            elapsed += static_cast<long double>(NFS_OBJ(sharedUnsigned32WrapFloat));
        }
        elapsed *= static_cast<long double>(NFS_OBJ(earlySharedFloat0p001));

        const long double interval =
            static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity))
            / static_cast<long double>(rate);
        if (!(interval <= elapsed)) {
            continue;
        }

        if (index != 0u && fired == 0u) {
            break;
        }
        *stamp = now;
        fired |= 1u << index;
    }
    return fired;
}

// 0x0078EB10. The object at 0x009B4218, if there is one, with three at +0x88.
int FieldIsThree_78eb10() {
    void* const object = NFS_OBJ(bss_009B4218);
    if (object == nullptr) {
        return 0;
    }
    return At<int>(object, 0x88) == 3;
}

// ---------------------------------------------------------------------------
// Three name tables
// ---------------------------------------------------------------------------
//
// Each is a `jmp DWORD PTR [eax*4+table]` over a run of two-instruction cases,
// and the table that follows the body lists them in index order. The bound is
// an unsigned compare, so a negative index falls to the default with the large
// ones.

// 0x0078EB30.
const char* Name_78eb30(unsigned index) {
    return NameOrDefault(kNames_78eb30, 8u, index);
}

// 0x0078ED10.
const char* Name_78ed10(unsigned index) {
    return NameOrDefault(kNames_78ed10, 8u, index);
}

// 0x0078ED80.
const char* Name_78ed80(unsigned index) {
    return NameOrDefault(kNames_78ed80, 16u, index);
}

// ---------------------------------------------------------------------------
// Two byte-sized leaves
// ---------------------------------------------------------------------------

// 0x0078EBC0. Two bytes cleared, this back in eax.
void* NFS_THISCALL ClearTwoBytes_78ebc0(void* self) {
    At<unsigned char>(self, 0x0) = 0u;
    At<unsigned char>(self, 0x1) = 0u;
    return self;
}

// 0x0078EBD0. The text copied one byte past the object; the byte at +0x00 is a
// length or a tag the copy is not allowed to touch.
char* NFS_THISCALL CopyAfterFirstByte_78ebd0(void* self, const char* text) {
    return str::Copy(static_cast<char*>(self) + 1, text);
}

// ---------------------------------------------------------------------------
// The three records at 0x009B4250
// ---------------------------------------------------------------------------

// 0x0078ECB0. A record put back into its free state: both words at +0x00 and
// +0x04 to -1, the half word at +0x08 and the two at +0x10 and +0x14 to zero,
// and -1.0f at +0x18. The word at +0x0C is left alone, as the original leaves
// it.
void NFS_THISCALL Reset_78ecb0(void* self) {
    At<unsigned>(self, 0x0) = 0xffffffffu;
    At<unsigned>(self, 0x4) = 0xffffffffu;
    At<unsigned short>(self, 0x8) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x18) = 0xbf800000u;  // -1.0f, as the bytes
}

// 0x0078EF80. The first free record -- the one whose word at +0x04 is still -1
// -- takes the argument and the count at 0x009B4230 goes up. With none free the
// answer is null and nothing is written.
void* Claim_78ef80(void* value) {
    unsigned char* const base = Opaque(SessionPeerTableAddress());
    for (unsigned index = 0; index < kRecordCount; ++index) {
        unsigned char* const record = base + index * kRecordStride;
        if (*reinterpret_cast<int*>(record + 4) == -1) {
            *reinterpret_cast<void**>(record + 4) = value;
            ++Global<int>(NFS_AT(networkSessionEntryCount));
            return record;
        }
    }
    return nullptr;
}

// 0x0078EFD0. The record holding this value goes back to the free state and the
// count goes down. A value that is in no record leaves the table untouched.
void Release_78efd0(void* value) {
    unsigned char* const base = Opaque(SessionPeerTableAddress());
    for (unsigned index = 0; index < kRecordCount; ++index) {
        unsigned char* const record = base + index * kRecordStride;
        if (*reinterpret_cast<void**>(record + 4) == value) {
            *reinterpret_cast<unsigned*>(record + 0x4) = 0xffffffffu;
            *reinterpret_cast<unsigned*>(record + 0x0) = 0xffffffffu;
            *reinterpret_cast<unsigned short*>(record + 0x8) = 0u;
            *reinterpret_cast<unsigned*>(record + 0x10) = 0u;
            *reinterpret_cast<unsigned*>(record + 0x14) = 0u;
            *reinterpret_cast<unsigned*>(record + 0x18) = 0xbf800000u;
            --Global<int>(NFS_AT(networkSessionEntryCount));
            return;
        }
    }
}

// 0x0078F050. Record by the value at +0x04, free ones included -- the walk asks
// nothing else, so a search for -1 finds the first free slot.
void* FindByField4_78f050(void* value) {
    unsigned char* const base = Opaque(SessionPeerTableAddress());
    for (unsigned index = 0; index < kRecordCount; ++index) {
        unsigned char* const record = base + index * kRecordStride;
        if (*reinterpret_cast<void**>(record + 4) == value) {
            return record;
        }
    }
    return nullptr;
}

// 0x0078F080. Record by the value at +0x00, this time skipping the free ones:
// a slot whose +0x04 is -1 is passed over before +0x00 is even read.
void* FindByField0_78f080(void* value) {
    unsigned char* const base = Opaque(SessionPeerTableAddress());
    for (unsigned index = 0; index < kRecordCount; ++index) {
        unsigned char* const record = base + index * kRecordStride;
        if (*reinterpret_cast<int*>(record + 4) == -1) {
            continue;
        }
        if (*reinterpret_cast<void**>(record + 0) == value) {
            return record;
        }
    }
    return nullptr;
}

// ---------------------------------------------------------------------------
// Two leaves that stand on their own
// ---------------------------------------------------------------------------

// 0x0078F500. The counter at 0x00925968 formatted into sixteen bytes of frame
// and thrown away. Nothing reads the text; the call is what is left of a line
// of logging whose second half is gone.
int FormatCounter_78f500() {
    char text[0x10];
    return str::Format(text, reinterpret_cast<const char*>(NFS_AT(rdata_008B68BC)),
                       Global<int>(NFS_AT(bss_00925968)));
}

// 0x0078F5F0. A comparison object for a sort: the first words of the two
// operands, signed.
int NFS_STDCALL LessByFirstWord_78f5f0(const int* left, const int* right) {
    return *left < *right;
}

// ---------------------------------------------------------------------------
// The bit-stream readers
// ---------------------------------------------------------------------------
//
// The remaining readers go through 0x0078A3A0, which is ours, and hand it a word of
// their own frame and take the low end of what comes back. The original writes
// that word into one of its own argument slots -- scratch space the caller
// gave up when it made the call -- and a local of ours stands in for it.

// 0x0078F980. One word, through the caller's pointer.
void NFS_THISCALL ReadWordTo_78f980(void* self, unsigned* out) {
    unsigned value = 0u;
    ::nfs::net::BitStreamRecord::Read(self, &value, 0x20);
    *out = value;
}

// 0x0078F9B0. One word, answered on the x87 stack as a float. The original
// stores the word back into the slot it just wrote and then `fld`s that slot,
// so nothing is converted: the four bytes are read as a float, which is what
// the bit cast spells.
float NFS_THISCALL ReadFloat_78f9b0(void* self) {
    unsigned bits = 0u;
    ::nfs::net::BitStreamRecord::Read(self, &bits, 0x20);
    return __builtin_bit_cast(float, bits);
}

// 0x0078F9D0 and 0x0078FB90, byte for byte the same. Two words into +0x08 and
// +0x0C, this back in eax.
void* NFS_THISCALL StorePair_78f9d0(void* self, unsigned first,
                                    unsigned second) {
    At<unsigned>(self, 0x8) = first;
    At<unsigned>(self, 0xc) = second;
    return self;
}

// ---------------------------------------------------------------------------
// Constructors and their globals
// ---------------------------------------------------------------------------

// 0x0078FBD0. Reset the report metadata, four player names and report string.
void* NFS_THISCALL ClearGlobals_78fbd0(void* self) {
    ClearReportingState();
    return self;
}

// 0x0078FC20. 0x91 words cleared from +0x08 by rep stosd, with the last of them
// at +0x24C written once before the fill as well. this back in eax.
void* NFS_THISCALL ZeroBody_78fc20(void* self) {
    At<unsigned>(self, 0x24c) = 0u;
    ::nfs::ZeroWordsBlock(static_cast<unsigned char*>(self) + 8, 0x91u);
    return self;
}

// 0x0078FC50. The base constructor at 0x007EC196, which is ours, and then the
// word at +0x1C. The argument on the stack is taken and not read; it is in the
// signature because the operand of `ret` must not change.
void* NFS_THISCALL Construct_78fc50(void* self, unsigned /*unused*/) {
    ::nfs::thread::SystemMutex::ClearStorage(self);
    At<unsigned>(self, 0x1c) = 0u;
    return self;
}

// ---------------------------------------------------------------------------
// The ring at +0x08 behind the lock at 0x009B42B8
// ---------------------------------------------------------------------------

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x0078FCB0. A {first, second} pair added to the ring, unless the pair is
// already in it. Zero on success, -1 for a null first word and for a failed
// allocation. The head node is the object's own +0x08, so a ring of one is a
// node pointing at itself.
int NFS_THISCALL Insert_78fcb0(void* self, void* first, void* second) {
    if (first == nullptr) {
        return -1;
    }

    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    CountIn(NFS_AT(bss_009B42D4));

    void* const head = static_cast<unsigned char*>(self) + 8;
    void* node = At<void*>(self, 0x8);
    while (node != head) {
        if (At<void*>(node, 0x8) == first && At<void*>(node, 0xc) == second) {
            break;
        }
        node = At<void*>(node, 0x0);
    }

    int answer = 0;
    if (node == head) {
        void* const fresh = Allocate(0x10u, 8u);
        if (fresh == nullptr) {
            answer = -1;
        } else {
            At<void*>(fresh, 0x8) = first;
            At<void*>(fresh, 0xc) = second;
            void* const last = At<void*>(head, 0x4);
            At<void*>(last, 0x0) = fresh;
            At<void*>(head, 0x4) = fresh;
            At<void*>(fresh, 0x4) = last;
            At<void*>(fresh, 0x0) = head;
        }
    }

    CountOut(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    return answer;
}

// 0x0078FD60. The same pair taken back out and the node freed. A pair that is
// not there is not an error and nothing is written.
void NFS_THISCALL Remove_78fd60(void* self, void* first, void* second) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
    CountIn(NFS_AT(bss_009B42D4));

    void* const head = static_cast<unsigned char*>(self) + 8;
    void* node = At<void*>(self, 0x8);
    while (node != head) {
        if (At<void*>(node, 0x8) == first && At<void*>(node, 0xc) == second) {
            void* const next = At<void*>(node, 0x0);
            void* const previous = At<void*>(node, 0x4);
            At<void*>(previous, 0x0) = next;
            At<void*>(next, 0x4) = previous;
            Release(node);
            break;
        }
        node = At<void*>(node, 0x0);
    }

    CountOut(NFS_AT(bss_009B42D4));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(NFS_AT(bss_009B42B8)));
}

// ---------------------------------------------------------------------------
// The message send
// ---------------------------------------------------------------------------

// 0x0078FE30. The parser at +0x00 is walked to the code the caller asked for
// and the text is handed to 0x00836260 with one of two continuations --
// 0x0078B5E0 for code two, 0x0078B4D0, which is a bare `ret`, for everything
// else. A null text becomes a pointer to an empty string in the frame rather
// than a null.
//
// The answer is the byte `neg; sbb al,al; inc al` leaves: one when
// 0x00836260 returned zero and nothing above al means anything, in the original
// as much as here.
bool NFS_THISCALL Send_78fe30(void* self, int code, const char* text) {
    void* const parser = At<void*>(self, 0x0);

    const int current =
        (parser == nullptr)
            ? -1
            : static_cast<int>(net::SelectedWord_835b40(parser));
    if (current != code) {
        DocumentParserRuntimePrefix::Accept(
            static_cast<DocumentParserRuntimePrefix*>(At<void*>(self, 0x0)), code);
    }

    char empty = 0;
    const char* const body = (text != nullptr) ? text : &empty;

    using EmitFn = int(void*, int, const void*, const void*, void*);
    EmitFn* const emit = ::nfs::CodeAt<EmitFn>(0x00836260u);

    int answer;
    if (code == 2) {
        answer = emit(At<void*>(self, 0x0), 2, body,
            CodeAddress<const void*>(0x0078b5e0u), self);
    } else {
        answer = emit(At<void*>(self, 0x0), code, body,
            CodeAddress<const void*>(0x0078b4d0u), self);
    }
    return answer == 0;
}

// ---------------------------------------------------------------------------
// The ring at +0x30 with its one-entry cache at +0x40
// ---------------------------------------------------------------------------
namespace {

// Four of the five keys are optional: a zero matches anything. The first is
// not, and is compared before the rest on both paths.
inline bool Matches(void* node, unsigned first, unsigned second, unsigned third,
                    unsigned fourth, unsigned fifth) {
    if (At<unsigned>(node, 0x8) != first) {
        return false;
    }
    if (second != 0u && At<unsigned>(node, 0x10) != second) {
        return false;
    }
    if (third != 0u && At<unsigned>(node, 0x14) != third) {
        return false;
    }
    if (fourth != 0u && At<unsigned>(node, 0x18) != fourth) {
        return false;
    }
    return fifth == 0u || At<unsigned>(node, 0x1c) == fifth;
}

}  // namespace

// 0x0078FEE0. The node at +0x40 is tried first and the ring at +0x30 after it;
// the answer is the node's word at +0x20, or -1 for no match.
unsigned NFS_THISCALL FindEntry_78fee0(void* self, unsigned first,
                                       unsigned second, unsigned third,
                                       unsigned fourth, unsigned fifth) {
    void* const cached = At<void*>(self, 0x40);
    if (cached != nullptr
        && Matches(cached, first, second, third, fourth, fifth)) {
        return At<unsigned>(cached, 0x20);
    }

    void* const head = static_cast<unsigned char*>(self) + 0x30;
    for (void* node = At<void*>(self, 0x30); node != head;
         node = At<void*>(node, 0x0)) {
        if (Matches(node, first, second, third, fourth, fifth)) {
            return At<unsigned>(node, 0x20);
        }
    }
    return 0xffffffffu;
}

// 0x0078FF80. The same two places searched by the word at +0x20, this time
// answering the node itself and null for no match.
void* NFS_THISCALL FindByTag_78ff80(void* self, unsigned tag) {
    void* const cached = At<void*>(self, 0x40);
    if (cached != nullptr && At<unsigned>(cached, 0x20) == tag) {
        return cached;
    }

    void* const head = static_cast<unsigned char*>(self) + 0x30;
    for (void* node = At<void*>(self, 0x30); node != head;
         node = At<void*>(node, 0x0)) {
        if (At<unsigned>(node, 0x20) == tag) {
            return node;
        }
    }
    return nullptr;
}

// 0x0078FFB0. Six rings of two words each, laid out end to end from this. A
// {first, second} pair goes into the one the index picks, unless it is there
// already. -1 for an index outside [0, 6), a null first word, or a failed
// allocation; zero otherwise. The bound is written as the original writes it:
// `jle` against -1 and `jge` against 6, both signed.
int NFS_THISCALL InsertInBucket_78ffb0(void* self, int index, void* first,
                                       void* second) {
    if (index <= -1 || index >= 6) {
        return -1;
    }
    if (first == nullptr) {
        return -1;
    }

    void* const head = static_cast<unsigned char*>(self) + index * 8;
    void* node = At<void*>(head, 0x0);
    while (node != head) {
        if (At<void*>(node, 0x8) == first && At<void*>(node, 0xc) == second) {
            return 0;
        }
        node = At<void*>(node, 0x0);
    }

    void* const fresh = Allocate(0x10u, 8u);
    if (fresh == nullptr) {
        return -1;
    }
    At<void*>(fresh, 0x8) = first;
    At<void*>(fresh, 0xc) = second;
    void* const last = At<void*>(head, 0x4);
    At<void*>(last, 0x0) = fresh;
    At<void*>(head, 0x4) = fresh;
    At<void*>(fresh, 0x4) = last;
    At<void*>(fresh, 0x0) = head;
    return 0;
}

// 0x007900A0. The cached node at +0x40 is dismissed: its word at +0x28, unless
// it is -1, is handed with the handle at +0x38 to 0x008414B0; then the node's
// own tail runs and the block goes back. The slot is cleared on the way out.
//
// Release the payload before deallocating the held request.
void NFS_THISCALL Release_7900a0(void* self) {
    void* const cached = At<void*>(self, 0x40);
    if (cached == nullptr) {
        return;
    }

    const int token = At<int>(cached, 0x28);
    if (token != -1) {
        ::nfs::net::SessionRequestQueue::Cancel(
            static_cast<::nfs::net::SessionRequestQueue*>(At<void*>(self, 0x38)), token);
    }

    void* const node = At<void*>(self, 0x40);
    if (node != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(node);
        Release(node);
    }
    At<void*>(self, 0x40) = nullptr;
}

// 0x00790200. The seven-argument constructor of the node the two rings above
// carry. Three things in it are not simple stores.
//
// The serial at 0x009B5588 goes up and lands in +0x20, and a serial that came
// out non-positive is replaced by one -- the counter is signed and this is what
// the original does when it wraps.
//
// The byte argument decides the second global. Equal to one, it publishes this
// node's serial at 0x009B5584 if nothing is published yet and keeps whatever is
// there in +0x24; anything else clears 0x009B5584 and leaves +0x24 alone.
//
// The name is copied only if it is neither null nor empty, into a block one
// byte longer than its length. The slot at +0x0C is cleared first, so a name
// that is not copied leaves a null there rather than nothing.
void* NFS_THISCALL Construct_790200(void* self, unsigned first,
                                    const char* name, unsigned char flag,
                                    unsigned third, unsigned fourth,
                                    unsigned fifth, unsigned sixth) {
    At<unsigned>(self, 0x8) = first;
    At<unsigned>(self, 0x14) = fourth;
    At<unsigned>(self, 0x1c) = sixth;
    At<unsigned>(self, 0x10) = third;
    At<unsigned>(self, 0x18) = fifth;
    ::nfs::StoreWord<unsigned>(self, 0xc, 0u);
    At<int>(self, 0x28) = -1;

    const int serial = Global<int>(NFS_AT(bss_009B5588)) + 1;
    Global<int>(NFS_AT(bss_009B5588)) = serial;
    At<int>(self, 0x20) = serial;
    if (serial <= 0) {
        At<int>(self, 0x20) = 1;
    }

    if (flag == 1u) {
        int published = Global<int>(NFS_AT(bss_009B5584));
        if (published == 0) {
            published = At<int>(self, 0x20);
            Global<int>(NFS_AT(bss_009B5584)) = published;
        }
        At<int>(self, 0x24) = published;
    } else if (Global<int>(NFS_AT(bss_009B5584)) != 0) {
        Global<int>(NFS_AT(bss_009B5584)) = 0;
    }

    if (name != nullptr && *name != 0) {
        const unsigned size = str::Length(name) + 1u;
        char* const block = static_cast<char*>(Allocate(size, 8u));
        At<char*>(self, 0xc) = block;
        str::Copy(block, name);
    }
    return self;
}

// ---------------------------------------------------------------------------
// Two users of the pair classifier at 0x0078B8C0
// ---------------------------------------------------------------------------

// 0x007902B0. The classification, less five.
int ClassifyMinusFive_7902b0(int first, int second) {
    return ClassifySessionChannel(first, second) - 5;
}

// 0x007902D0. The classification of {argument, 0} indexes a word four ahead of
// the object. The canonical native entry preserves EDX; this typed call lets
// the compiler retain self normally. The offset is signed and
// small classifications reach behind the object, in the original as much as
// here.
unsigned NFS_THISCALL FieldForPair_7902d0(void* self, int key) {
    const int slot = ClassifySessionChannel(key, 0);
    return *reinterpret_cast<unsigned*>(static_cast<unsigned char*>(self)
                                        + slot * 4 - 0x10);
}

// ---------------------------------------------------------------------------
// The two rings behind the lock at 0x009B441C
// ---------------------------------------------------------------------------
//
// All four functions here share one epilogue: `sete al` against the head,
// `dec eax`, `and eax,esi`. It answers the node the walk stopped on and null
// when the walk ran back to the head, which is what returning the pointer or
// nullptr spells.

namespace {

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

inline void EnterRegistry() {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(
        NFS_AT(lobbyRequestMutex)));
    CountIn(NFS_AT(lobbyRequestCounter));
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

inline void LeaveRegistry() {
    CountOut(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(
        NFS_AT(lobbyRequestMutex)));
}

}  // namespace

// 0x007902F0. The ring at +0x10 by a key at +0x08 and the name inlined at
// +0x0C, both of which must agree.
void* NFS_THISCALL LobbyChat_GetReceivedInvite(void* self, const char* name,
                                           unsigned key) {
    auto* const chat = static_cast<::nfs::net::LobbyChat*>(self);
    EnterRegistry();

    void* const head = static_cast<unsigned char*>(self) + 0x10;
    void* node = chat->field_10;
    while (node != head) {
        if (At<unsigned>(node, 0x8) == key
            && str::Compare(name, static_cast<char*>(node) + 0xc) == 0) {
            break;
        }
        node = At<void*>(node, 0x0);
    }

    LeaveRegistry();
    return (node == head) ? nullptr : node;
}

// 0x00790370 for the ring at +0x10 and 0x00790440 for the one at +0x08: the
// n-th node, counting from the head. The count is compared before the step, so
// a count of zero answers the first node and a count past the end answers null.
template <unsigned Head>
void* NFS_THISCALL ElementAt(void* self, int position) {
    EnterRegistry();

    void* const head = static_cast<unsigned char*>(self) + Head;
    void* node = At<void*>(self, Head);
    int index = 0;
    while (node != head && index != position) {
        node = At<void*>(node, 0x0);
        ++index;
    }

    LeaveRegistry();
    return (node == head) ? nullptr : node;
}

// 0x007903D0. The ring at +0x08 by the name inlined at +0x0C alone.
void* NFS_THISCALL FindByName_7903d0(void* self, const char* name) {
    EnterRegistry();

    void* const head = static_cast<unsigned char*>(self) + 0x8;
    void* node = At<void*>(self, 0x8);
    while (node != head) {
        if (str::Compare(name, static_cast<char*>(node) + 0xc) == 0) {
            break;
        }
        node = At<void*>(node, 0x0);
    }

    LeaveRegistry();
    return (node == head) ? nullptr : node;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078e8c0, nfs::net::Construct_78e8c0);
NFS_DIAGNOSTIC_CODE(0x0078e8c0, nfs::net::Construct_78e8c0);
NFS_BIND_CODE(0x0078e8f0, nfs::net::Step_78e8f0);
NFS_DIAGNOSTIC_CODE(0x0078e8f0, nfs::net::Step_78e8f0);
NFS_BIND_CODE(0x0078e930, nfs::net::Accumulate_78e930);
NFS_DIAGNOSTIC_CODE(0x0078e930, nfs::net::Accumulate_78e930);
NFS_BIND_CODE(0x0078e9a0, nfs::net::Sample_78e9a0);
NFS_DIAGNOSTIC_CODE(0x0078e9a0, nfs::net::Sample_78e9a0);
NFS_BIND_CODE(0x0078ea10, nfs::net::ScaledCounter_78ea10);
NFS_DIAGNOSTIC_CODE(0x0078ea10, nfs::net::ScaledCounter_78ea10);
NFS_BIND_CODE(0x0078ea20, nfs::net::PollTimers_78ea20);
NFS_DIAGNOSTIC_CODE(0x0078ea20, nfs::net::PollTimers_78ea20);
NFS_BIND_CODE(0x0078eb10, nfs::net::FieldIsThree_78eb10);
NFS_DIAGNOSTIC_CODE(0x0078eb10, nfs::net::FieldIsThree_78eb10);
NFS_BIND_CODE(0x0078eb30, nfs::net::Name_78eb30);
NFS_DIAGNOSTIC_CODE(0x0078eb30, nfs::net::Name_78eb30);
NFS_BIND_CODE(0x0078ebc0, nfs::net::ClearTwoBytes_78ebc0);
NFS_DIAGNOSTIC_CODE(0x0078ebc0, nfs::net::ClearTwoBytes_78ebc0);
NFS_BIND_CODE(0x0078ebd0, nfs::net::CopyAfterFirstByte_78ebd0);
NFS_DIAGNOSTIC_CODE(0x0078ebd0, nfs::net::CopyAfterFirstByte_78ebd0);
NFS_BIND_CODE(0x0078ecb0, nfs::net::Reset_78ecb0);
NFS_DIAGNOSTIC_CODE(0x0078ecb0, nfs::net::Reset_78ecb0);
NFS_BIND_CODE(0x0078ed10, nfs::net::Name_78ed10);
NFS_DIAGNOSTIC_CODE(0x0078ed10, nfs::net::Name_78ed10);
NFS_BIND_CODE(0x0078ed80, nfs::net::Name_78ed80);
NFS_DIAGNOSTIC_CODE(0x0078ed80, nfs::net::Name_78ed80);
NFS_BIND_CODE(0x0078ef80, nfs::net::Claim_78ef80);
NFS_DIAGNOSTIC_CODE(0x0078ef80, nfs::net::Claim_78ef80);
NFS_BIND_CODE(0x0078efd0, nfs::net::Release_78efd0);
NFS_DIAGNOSTIC_CODE(0x0078efd0, nfs::net::Release_78efd0);
NFS_BIND_CODE(0x0078f050, nfs::net::FindByField4_78f050);
NFS_DIAGNOSTIC_CODE(0x0078f050, nfs::net::FindByField4_78f050);
NFS_BIND_CODE(0x0078f080, nfs::net::FindByField0_78f080);
NFS_DIAGNOSTIC_CODE(0x0078f080, nfs::net::FindByField0_78f080);
NFS_BIND_CODE(0x0078f500, nfs::net::FormatCounter_78f500);
NFS_DIAGNOSTIC_CODE(0x0078f500, nfs::net::FormatCounter_78f500);
NFS_BIND_CODE(0x0078f5f0, nfs::net::LessByFirstWord_78f5f0);
NFS_DIAGNOSTIC_CODE(0x0078f5f0, nfs::net::LessByFirstWord_78f5f0);
NFS_BIND_CODE(0x0078f980, nfs::net::ReadWordTo_78f980);
NFS_DIAGNOSTIC_CODE(0x0078f980, nfs::net::ReadWordTo_78f980);
NFS_BIND_CODE(0x0078f9b0, nfs::net::ReadFloat_78f9b0);
NFS_DIAGNOSTIC_CODE(0x0078f9b0, nfs::net::ReadFloat_78f9b0);
NFS_BIND_CODE(0x0078f9d0, nfs::net::StorePair_78f9d0);
NFS_DIAGNOSTIC_CODE(0x0078f9d0, nfs::net::StorePair_78f9d0);
NFS_BIND_CODE(0x0078fb90, nfs::net::StorePair_78f9d0);
NFS_DIAGNOSTIC_CODE(0x0078fb90, nfs::net::StorePair_78f9d0);
NFS_BIND_CODE(0x0078fbd0, nfs::net::ClearGlobals_78fbd0);
NFS_DIAGNOSTIC_CODE(0x0078fbd0, nfs::net::ClearGlobals_78fbd0);
NFS_BIND_CODE(0x0078fc20, nfs::net::ZeroBody_78fc20);
NFS_DIAGNOSTIC_CODE(0x0078fc20, nfs::net::ZeroBody_78fc20);
NFS_BIND_CODE(0x0078fc50, nfs::net::Construct_78fc50);
NFS_DIAGNOSTIC_CODE(0x0078fc50, nfs::net::Construct_78fc50);
NFS_BIND_CODE(0x0078fcb0, nfs::net::Insert_78fcb0);
NFS_DIAGNOSTIC_CODE(0x0078fcb0, nfs::net::Insert_78fcb0);
NFS_BIND_CODE(0x0078fd60, nfs::net::Remove_78fd60);
NFS_DIAGNOSTIC_CODE(0x0078fd60, nfs::net::Remove_78fd60);
NFS_BIND_CODE(0x0078fe30, nfs::net::Send_78fe30);
NFS_DIAGNOSTIC_CODE(0x0078fe30, nfs::net::Send_78fe30);
NFS_BIND_CODE(0x0078fee0, nfs::net::FindEntry_78fee0);
NFS_DIAGNOSTIC_CODE(0x0078fee0, nfs::net::FindEntry_78fee0);
NFS_BIND_CODE(0x0078ff80, nfs::net::FindByTag_78ff80);
NFS_DIAGNOSTIC_CODE(0x0078ff80, nfs::net::FindByTag_78ff80);
NFS_BIND_CODE(0x0078ffb0, nfs::net::InsertInBucket_78ffb0);
NFS_DIAGNOSTIC_CODE(0x0078ffb0, nfs::net::InsertInBucket_78ffb0);
NFS_BIND_CODE(0x007900a0, nfs::net::Release_7900a0);
NFS_DIAGNOSTIC_CODE(0x007900a0, nfs::net::Release_7900a0);
NFS_BIND_CODE(0x00790200, nfs::net::Construct_790200);
NFS_DIAGNOSTIC_CODE(0x00790200, nfs::net::Construct_790200);
NFS_BIND_CODE(0x007902b0, nfs::net::ClassifyMinusFive_7902b0);
NFS_DIAGNOSTIC_CODE(0x007902b0, nfs::net::ClassifyMinusFive_7902b0);
NFS_BIND_CODE(0x007902d0, nfs::net::FieldForPair_7902d0);
NFS_DIAGNOSTIC_CODE(0x007902d0, nfs::net::FieldForPair_7902d0);
NFS_BIND_CODE(0x007902f0, nfs::net::LobbyChat_GetReceivedInvite);
NFS_DIAGNOSTIC_CODE(0x007902f0, nfs::net::LobbyChat_GetReceivedInvite);
NFS_BIND_CODE(0x00790370, nfs::net::ElementAt<0x10u>);
NFS_DIAGNOSTIC_CODE(0x00790370, nfs::net::ElementAt<0x10u>);
NFS_BIND_CODE(0x007903d0, nfs::net::FindByName_7903d0);
NFS_DIAGNOSTIC_CODE(0x007903d0, nfs::net::FindByName_7903d0);
NFS_BIND_CODE(0x00790440, nfs::net::ElementAt<0x8u>);
NFS_DIAGNOSTIC_CODE(0x00790440, nfs::net::ElementAt<0x8u>);

// Copies `make twins` found: byte for byte the same body at another address,
// with every relative operand still landing inside it. MSVC 7.1 instantiated
// each of these once per translation unit and the linker folded none of them.
NFS_BIND_CODE(0x0066d7c0, nfs::net::LessByFirstWord_78f5f0);
NFS_DIAGNOSTIC_CODE(0x0066d7c0, nfs::net::LessByFirstWord_78f5f0);
