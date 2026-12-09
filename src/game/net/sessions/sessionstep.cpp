#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/net/sessions/state_publication.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/link/reporting_runtime.h"
#include "game/time/clock.h"
#include "game/net/rooms/lobbycore.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int SessionNumber_840aa0(const void* session, unsigned key);
unsigned PickUnusedSlot_7924d0();
void EncodeAndSend_79fcb0(int index, unsigned word);
void NFS_THISCALL Signal_7412d0(void* self);
void PublishEvent_79f900(unsigned key);
void* Claim_78ef80(void* value);
void* NFS_THISCALL Entry_78c380(void* self, int index);
void* NFS_THISCALL TableWord_78c240(void* self);
}  // namespace nfs::net
namespace nfs::race {
long double NFS_THISCALL Remaining_7359f0(void* self, unsigned now);
void NFS_THISCALL StartClock_735960(void* self, unsigned first, float lead, float limit, unsigned tag);
}  // namespace nfs::race
namespace nfs::sweep13 {
}  // namespace nfs::sweep13
namespace nfs::time {
}  // namespace nfs::time



// 0x007A0320 -- one step of the online session's state machine. cdecl, no
// arguments, plain `ret`. The state is the word at 0x009B4220 and the step is
// a `switch` on it: the original subtracts one, refuses anything above five
// (0x007A0329) and jumps through the six-entry table at 0x007A0520. States 3
// and 4 have their own arm in the table and it does nothing, which is why they
// are written out here rather than folded into the default.
//
// The publisher at 0x007A0060 updates this state. The state machine writes
// it directly only at 0x007A0447.
//
// -- the three-record table --------------------------------------------------
//
// 0x009B4250 holds three records 0x1C apart -- the same table `SessionPacketDispatcher::ApplyPeerState`
// walks -- with a key at +0x00, an identifier at +0x04 and a stage at +0x10.
// State 1 walks it with a loop; states 2 and 5 ask the same question of all
// three and MSVC unrolled that into nine absolute reads, so it is written out
// unrolled here too: a loop would be one `make calls` divergence per arm.
//
// The `test esi,esi` at 0x007A039A inside the loop is a null check on a
// pointer that is a fixed base plus a multiple of 0x1C and so is never null;
// it comes from an inlined accessor. It is kept as written, and the compiler
// is welcome to fold it, because the original's own answer never changes.
//
// -- state 1 -----------------------------------------------------------------
//
// Every entry of the session table from index 1 up whose word at +0x88 is 3 is
// given a fresh slot, announced, and sent the word at 0x00905DFC; then every
// live record of the three-record table is sent its own key. The count is
// asked again at the head of every turn (0x007A03BB), not hoisted, because the
// body can change it. Entry 0x0078C380 may answer null and the original reads
// +0x88 through it without a guard -- that is kept.
//
// -- state 2 -----------------------------------------------------------------
//
// Count the records that have reached stage 3. When that is not what the
// singleton at 0x0079F090 has at +0x0C, nothing happens; when it is, either
// 0x007412D0 runs on the collector and the state becomes 3, or -- with no such
// record at all -- the state is cleared to nought outright.
//
// -- state 5 -----------------------------------------------------------------
//
// The same count against stage 6 and against the word at 0x009B4230. On
// agreement the timer word at 0x00925B14 is published to 0x009B4B9C, the start
// stamp to 0x009B40E0, and the collector's clock is started with two seconds
// of lead and the session's own `mits` number plus two as its tag.
//
// -- state 6 -----------------------------------------------------------------
//
// What is left of that clock is compared against the zero at 0x00890968. The
// test at 0x007A050A is `test ah,0x41` with `jp`, so "greater" and "unordered"
// both skip: plain `remaining <= 0.0f`, which a not-a-number skips as well.

namespace nfs::net {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0079F090 and 0x00794F80 -- the two singletons, both ours.
using SingletonFn = void*();
// 0x0078C240 -- thiscall, no stack words: the count in the table's first word.
using CountFn = void* NFS_THISCALL(void* self);
// 0x0078C380 -- thiscall, one stack word: entry `index` of that table.
using EntryFn = void* NFS_THISCALL(void* self, int index);
// 0x0078EF80 -- cdecl, one stack word: the slot record for the index.
using ClaimFn = void*(void* value);
// 0x007924D0 -- cdecl, no arguments.
using PickSlotFn = unsigned();
// 0x0079F900 -- cdecl, one stack word, plain `ret`. Ours, in
// net/eventpublish.cpp.
using AnnounceFn = void(unsigned index);
// 0x0079FCB0 -- cdecl, two stack words. Ours, in net/encodeandsend.cpp.
using SendFn = void(int index, unsigned word);
// 0x007412D0 -- thiscall, no stack words. Ours, in net/stagesignal.cpp.
using AdvanceFn = void NFS_THISCALL(void* self);
// 0x0045CE40 -- Timer_Read, cdecl, no arguments. Ours, in
// time/perfcounter.cpp.
// 0x00840AA0 -- cdecl, two stack words. Ours.
using SessionNumberFn = int(const void* session, unsigned key);
// 0x00735960 -- thiscall, four stack words, `ret 0x10`. Ours.
using StartClockFn = void NFS_THISCALL(void* self, unsigned first, float lead,
                                       float limit, unsigned tag);
// 0x007359F0 -- thiscall, one stack word, `ret 0x4`. Ours; the answer stays
// on the register stack at its full width.
using RemainingFn = long double NFS_THISCALL(void* self, unsigned now);

constexpr auto kState = NFS_DATA_LOCATION(networkSessionPumpState);
constexpr unsigned kRecordStride = ::nfs::net::kSessionPeerStride;
constexpr auto kCollector = NFS_DATA_LOCATION(onlineManagerStorage);

inline void Send(int index, unsigned word) {
    ::nfs::Named<SendFn>(&::nfs::net::EncodeAndSend_79fcb0)(index, word);
}

inline void* Table() {
    return ::nfs::net::ReportingRuntime::Global();
}

// Records at +0x04 identified and at +0x10 past the wanted stage.
inline int LiveAtLeast(unsigned record, int stage) {
    return Global<int>(record + 0x04u) != -1 &&
                   Global<int>(record + 0x10u) >= stage
               ? 1
               : 0;
}

inline int LiveExactly(unsigned record, int stage) {
    return Global<int>(record + 0x04u) != -1 &&
                   Global<int>(record + 0x10u) == stage
               ? 1
               : 0;
}

// ---------------------------------------------------------------- state 1

void OfferSlots() {
    int count = static_cast<int>(reinterpret_cast<unsigned>(
        ::nfs::Named<CountFn>(&::nfs::net::TableWord_78c240)(Table())));
    if (count > 1) {
        int index = 1;
        do {
            void* const entry =
                ::nfs::Named<EntryFn>(&::nfs::net::Entry_78c380)(Table(), index);
            if (At<int>(entry, 0x88) == 3) {
                void* const slot = ::nfs::Named<ClaimFn>(&::nfs::net::Claim_78ef80)(
                    reinterpret_cast<void*>(static_cast<unsigned>(index)));
                At<unsigned>(slot, 0x00) =
                    ::nfs::Named<PickSlotFn>(&::nfs::net::PickUnusedSlot_7924d0)();
                ::nfs::Named<AnnounceFn>(&::nfs::net::PublishEvent_79f900)(
                    static_cast<unsigned>(index));
                Send(index, NFS_OBJ(data_00905DFC));

                unsigned record = ::nfs::Opaque(::nfs::net::SessionPeerTableAddress());
                const unsigned recordEnd = record + ::nfs::net::kSessionPeerTableSize;
                do {
                    if (Global<int>(record + 0x04u) != -1 && record != 0u &&
                        Global<int>(record + 0x10u) >= 3) {
                        Send(index, Global<unsigned>(record + 0x00u));
                    }
                    record += kRecordStride;
                } while (static_cast<int>(record) < static_cast<int>(recordEnd));
            }
            ++index;
            count = static_cast<int>(reinterpret_cast<unsigned>(
                ::nfs::Named<CountFn>(&::nfs::net::TableWord_78c240)(Table())));
        } while (index < count);
    }
    PublishSessionCount(2);
}

// ---------------------------------------------------------------- state 2

void WaitForStageThree() {
    const int live = LiveAtLeast(::nfs::net::SessionPeerTableAddress() + 0x00u, 3) +
                     LiveAtLeast(::nfs::net::SessionPeerTableAddress() + kRecordStride, 3) +
                     LiveAtLeast(::nfs::net::SessionPeerTableAddress() + 2u * kRecordStride, 3);
    if (live != At<int>(Table(), 0x0c)) {
        return;
    }
    if (live > 0) {
        ::nfs::Named<AdvanceFn>(&::nfs::net::Signal_7412d0)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)));
        PublishSessionCount(3);
        return;
    }
    Global<unsigned>(NFS_LOCATION_ADDRESS(kState)) = 0u;
}

// ---------------------------------------------------------------- state 5

void StartTheClock() {
    const int live = LiveExactly(::nfs::net::SessionPeerTableAddress() + 0x00u, 6) +
                     LiveExactly(::nfs::net::SessionPeerTableAddress() + kRecordStride, 6) +
                     LiveExactly(::nfs::net::SessionPeerTableAddress() + 2u * kRecordStride, 6);
    if (live != Global<int>(NFS_AT(networkSessionEntryCount))) {
        return;
    }

    NFS_OBJ(bss_009B4B9C) = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    NFS_OBJ(bss_009B40E0) = ::nfs::time::ReadTicker();

    void* const session = At<void*>(
        ::nfs::net::LobbyCore::Global(), 0x38);
    const int number =
        ::nfs::Named<SessionNumberFn>(&::nfs::net::SessionNumber_840aa0)(session, 0x7374696du);

    ::nfs::Named<StartClockFn>(&::nfs::race::StartClock_735960)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)),
        ::nfs::time::ReadTicker(), 2.0f, 0.0f,
        static_cast<unsigned>(number + 2));
    PublishSessionCount(6);
}

// ---------------------------------------------------------------- state 6

void WatchTheClock() {
    const unsigned now = ::nfs::time::ReadTicker();
    const long double remaining = ::nfs::Named<RemainingFn>(&::nfs::race::Remaining_7359f0)(
        reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kCollector)), now);
    if (remaining <= *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero))) {
        PublishSessionCount(7);
    }
}

}  // namespace

void StepSessionState_7a0320() {
    switch (Global<unsigned>(NFS_LOCATION_ADDRESS(kState))) {
        case 1u:
            OfferSlots();
            break;
        case 2u:
            WaitForStageThree();
            break;
        case 3u:
        case 4u:
            break;
        case 5u:
            StartTheClock();
            break;
        case 6u:
            WatchTheClock();
            break;
        default:
            break;
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007a0320, nfs::net::StepSessionState_7a0320);
NFS_DIAGNOSTIC_CODE(0x007a0320, nfs::net::StepSessionState_7a0320);
