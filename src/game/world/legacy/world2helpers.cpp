#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/runtime/flow/manager.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/time/clock.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/sessions/onlinesessionprefix.h"
#include "game/net/link/reporting_runtime.h"
#include "game/sim/registered_interface.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/onlineracer.h"
#include "core/field.h"
#include "core/fill.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/race/racers/racerslot.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "game/world/spatial/wgrid.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
bool RaiseInGameDialog_549460(unsigned message);;
using RaiseInGameDialog_549460Fn = bool(unsigned message);;
}  // namespace nfs::frontend
namespace nfs::sweep03 {
bool NFS_THISCALL IsField1144InSet(void* self);;
using IsField1144InSetFn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::sweep03


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::memory {
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory
namespace nfs::net {
void NFS_THISCALL StorePairIfLive_78c180(void* self, unsigned first, unsigned second);
void Pump_7a1740();
void SendTicker_793d10();
void Shutdown_7a12e0();
void StopAll_7a13c0();
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net
namespace nfs::race {
long double NFS_THISCALL Remaining_7359f0(void* self, unsigned now);
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void* self, const void* wanted);
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep03 {
void NFS_THISCALL IncrementSaturatingCounter(void* self, unsigned index);
}  // namespace nfs::sweep03
namespace nfs::sweep13 {
}  // namespace nfs::sweep13
namespace nfs::time {
long double TickerDifference_45ce70(unsigned start, unsigned end);
}  // namespace nfs::time
namespace nfs::world {
unsigned char NFS_THISCALL CalmAllHolders_7361e0(void* self);
unsigned char NFS_THISCALL StateAllows_734fe0(void* self);
void NFS_THISCALL Advance_7617d0(void* self);
void NFS_THISCALL CheckDeadline_754fd0(void* self, unsigned);
void NFS_THISCALL EnterStageFive_741430(void* self);
void NFS_THISCALL NoticeClockDrift_741bf0(void* self);
void NFS_THISCALL SendClock_735ef0(void* self);
}  // namespace nfs::world



// Bodies of zWorld2.obj that have no file of their own yet.

namespace nfs::world {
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

}  // namespace

namespace {

using Plain761b30Fn = void NFS_THISCALL(void* self);
// 0x00733200 answers with the body's type; the other seats keep theirs.
using Byte761b30733200Fn = bool NFS_THISCALL (void* self);
using Byte761b30Fn = unsigned char NFS_THISCALL(void* self);
using Dialog761b30Fn = bool (unsigned message);
using Flag761b30Fn = unsigned char();
using Singleton761b30Fn = void*();
using Entry761b30Fn = void* NFS_THISCALL(void* self, int index);
using Difference761b30Fn = long double(unsigned start, unsigned end);
using Call761b30Fn = void();
using Remaining761b30Fn = long double NFS_THISCALL(void* self, unsigned now);
using Pair761b30Fn = void NFS_THISCALL(void* self, unsigned first,
                                       unsigned second);
using Count761b30Fn = unsigned NFS_THISCALL (void* self);
using Mode761b30Fn = void NFS_THISCALL(void* self, int mode, unsigned tag);
using Find761b30Fn = void* NFS_THISCALL(void* list, unsigned key);
using Answer761b30Fn = void* NFS_THISCALL(void* self);
using Record761b30Fn = void* NFS_THISCALL(void* self, const void* wanted);
// The step is a float the original pushes as a plain word (0x00761F08).
using Countdown761b30Fn = int NFS_THISCALL(void* self, unsigned step);
using Deadline761b30Fn = void NFS_THISCALL(void* self, unsigned now);
using Bump761b30Fn = void NFS_THISCALL(void* self, unsigned index);

// Seconds since a stamp in the millisecond clock 0x00925B14, as the
// original forms it: `fild` of the int difference times 0x00890984.
long double Elapsed_761b30(unsigned stamp) {
    const int difference =
        static_cast<int>(Global<unsigned>(NFS_AT(publishedWallClockTicks)) - stamp);
    return static_cast<long double>(difference) *
           NFS_OBJ(sharedQuarterMillisecond);
}

// Both of 0x00761DDB and 0x00761E00: with no entry at +0xC of the
// singleton and the player's state not allowing it, the player takes
// mode 0, tag 0xC.
void Nudge_761b30(void* self) {
    void* const singleton = ::nfs::net::ReportingRuntime::Global();
    if (::nfs::net::ReportingRuntime::PeerCount(singleton) != 0) {
        return;
    }
    void* const player = static_cast<::nfs::net::OnlineManager*>(self)->field_4;
    if (::nfs::Named<Byte761b30Fn>(&::nfs::world::StateAllows_734fe0)(player) != 0u) {
        return;
    }
    ::nfs::Named<Mode761b30Fn>(&::nfs::frontend::OnlineRacer::ModeAndTagEntry)(player, 0, 0xcu);
}

}  // namespace

// 0x00761B30, 1340 bytes. The online race state machine's tick. The clock
// stamp at +0x1C follows the link's clock (0x0078B2C0 on 0x009B42A4). In
// front-end state 6 a pending dialog byte 0x0091CA58 with no 0x0091CA60
// raises the dialog and stops there. Otherwise a lost link (+0x19 or
// 0x0078EBA0) outside state 6 raises it too, unless entry 0 of the
// singleton is in phase 3 (+0x88). State 5 re-centres the clock offset
// at +0x20. Then `switch` on +0x0 (table 0x0076206C): 1 lets go of the
// countdown, 4 sends the ticker every 125 (0x00761CD5, 0x41 + jne) and
// drops a stale +0x7C after 120/140 seconds, entering stage five when
// nothing remains (0x00761D7D, 0x41 + jp: "not above zero"); 5 settles
// the race end once every racer is done, else keeps the clocks going, and
// while the player's +0x1264 is below -3 (0x00761FF0, 0x5 + jp) nudges the
// four opponents at +0x8; 6 stamps +0x78 once. With the stack flag set and
// the link lost, 0x007A1740 closes out. Thiscall, `ret 0x4`.
void NFS_THISCALL Update_761b30(void* self, unsigned char flush) {
    auto* const obj = static_cast<::nfs::net::OnlineManager*>(self);
    void* const clock = reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress());
    const unsigned now = ::nfs::time::TicksSinceEpoch(clock);
    if (now - obj->field_1c > 0x64u) {
        ::nfs::time::TicksSinceEpoch(clock);
    }
    obj->field_1c = now;
    if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6 &&
        Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) != 0u &&
        ::nfs::frontend::ActiveInGameDialogSlot() == nullptr) {
        ::nfs::Named<::nfs::frontend::RaiseInGameDialog_549460Fn>(&::nfs::frontend::RaiseInGameDialog_549460)(0u);
        return;
    }
    if ((obj->field_19 != 0u ||
         ::nfs::CodeAt<Flag761b30Fn>(0x0078eba0u)() != 0u) &&
        obj->field_0 != 6 && Global<int>(NFS_AT(networkServerMode)) == 0 &&
        Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) == 0u) {
        void* const entry = ::nfs::Named<Entry761b30Fn>(&::nfs::net::Entry_78c380)(
            ::nfs::net::ReportingRuntime::Global(), 0);
        bool raise = true;
        if (entry != nullptr) {
            void* const again = ::nfs::Named<Entry761b30Fn>(&::nfs::net::Entry_78c380)(
                ::nfs::net::ReportingRuntime::Global(), 0);
            raise = At<int>(again, 0x88) != 3;
        }
        if (raise && Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) == 6) {
            ::nfs::Named<::nfs::frontend::RaiseInGameDialog_549460Fn>(&::nfs::frontend::RaiseInGameDialog_549460)(0u);
        }
    }
    if (obj->field_0 == 5 && Global<int>(NFS_AT(networkServerMode)) == 0) {
        const unsigned elapsed =
            ::nfs::time::TicksSinceEpoch(clock) - obj->field_20;
        const unsigned target =
            ::nfs::time::TicksSinceEpoch(clock) + obj->field_28;
        // SUB/ADD are DWORD operations; only the drift branches are signed.
        const int drift = static_cast<int>(target - elapsed);
        unsigned offset;
        if (drift > 100 || drift < -100) {
            offset = obj->field_20 + (elapsed - target);
        } else if (drift > 3) {
            offset = obj->field_20 - 3u;
        } else if (drift < -1) {
            offset = obj->field_20 + 1u;
        } else {
            offset = obj->field_20 - static_cast<unsigned>(drift);
        }
        obj->field_20 = offset;
    }

    switch (obj->field_0) {
        case 1:
            if (Global<int>(NFS_AT(networkUseLobbies)) == 0 &&
                Global<int>(NFS_AT(bss_00926064)) != 0 &&
                net::RetailOnlineReady(static_cast<net::OnlineSessionRuntimePrefix*>(clock)) == 1u) {
                At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) = 0u;
                ::nfs::Named<Plain761b30Fn>(&::nfs::world::Advance_7617d0)(self);
            }
            obj->field_118 = 0u;
            __asm__ volatile("" ::: "memory");
            obj->field_119 = 0u;
            break;
        case 4: {
            if (Global<int>(NFS_AT(networkServerMode)) == 0) {
                const unsigned ticker =
                    ::nfs::time::ReadTicker();
                if (::nfs::Named<Difference761b30Fn>(&::nfs::time::TickerDifference_45ce70)(
                        static_cast<unsigned>(obj->field_114), ticker) >
                    NFS_OBJ(rdata_008B536C, .field_00)) {
                    obj->field_114 = static_cast<int>(ticker);
                    ::nfs::Named<Call761b30Fn>(&::nfs::net::SendTicker_793d10)();
                }
            }
            const unsigned stamp = obj->field_7c;
            if (stamp != 0u && stamp != 0x7fffffffu &&
                obj->field_2c == 0u &&
                ::nfs::CodeAt<Byte761b30Fn>(0x00735650u)(self) == 0u) {
                if (Global<int>(NFS_AT(networkServerMode)) != 0) {
                    if (Elapsed_761b30(obj->field_7c) >
                        NFS_OBJ(sharedFloat120)) {
                        obj->field_7c = 0u;
                        ::nfs::Named<Call761b30Fn>(&::nfs::net::StopAll_7a13c0)();
                    }
                } else if (Elapsed_761b30(obj->field_7c) >
                           NFS_OBJ(rdata_008B265C)) {
                    obj->field_7c = 0u;
                    ::nfs::Named<Call761b30Fn>(&::nfs::net::Shutdown_7a12e0)();
                }
            }
            const unsigned ticker =
                ::nfs::time::ReadTicker();
            if (::nfs::Named<Remaining761b30Fn>(&::nfs::race::Remaining_7359f0)(self, ticker) <=
                0.0f) {
                ::nfs::Named<Plain761b30Fn>(&::nfs::world::EnterStageFive_741430)(self);
            }
            break;
        }
        case 5: {
            if (Global<int>(NFS_AT(publishedGameFlow, __builtin_offsetof(::nfs::game::GameFlowManager, state))) != 6) {
                break;
            }
            if (::nfs::Named<Byte761b30Fn>(&::nfs::world::CalmAllHolders_7361e0)(self) == 1u &&
                Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) == 0u) {
                ::nfs::Named<Pair761b30Fn>(&::nfs::net::StorePairIfLive_78c180)(
                    ::nfs::net::ReportingRuntime::Global(), 0u, 0u);
                obj->CompleteRace(0);
                ::nfs::Named<::nfs::frontend::RaiseInGameDialog_549460Fn>(&::nfs::frontend::RaiseInGameDialog_549460)(0u);
                break;
            }
            Nudge_761b30(self);
            Nudge_761b30(self);
            bool finished = true;
            bool lagging = false;
            for (void** racer = Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words)));
                 racer != Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, words))) +
                              Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(offsetof(::nfs::sim::InterfaceIndex, count)));
                 ++racer) {
                void* const simable = *racer;
                void* const found = ::nfs::Named<Find761b30Fn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(simable, 0x4),
                        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
                if (found == nullptr) {
                    break;
                }
                void* const player = Slot<Answer761b30Fn>(found, 0x8)(found);
                void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
                void* const key = Slot<Answer761b30Fn>(simable, 0x4)(simable);
                void* const info = ::nfs::Named<Record761b30Fn>(&::nfs::race::FindRecordByPairValue_5e8b20)(status, key);
                if (player == nullptr) {
                    continue;
                }
                if (At<unsigned char>(info, 0x21) == 0u &&
                    ::nfs::Named<Byte761b30Fn>(&::nfs::world::StateAllows_734fe0)(player) == 0u) {
                    lagging = true;
                    break;
                }
                if (::nfs::Named<::nfs::sweep03::IsField1144InSetFn>(&::nfs::sweep03::IsField1144InSet)(player) != 0u) {
                    finished = false;
                }
            }
            if (!lagging) {
                if (finished && obj->field_c4 == 0) {
                    obj->field_c4 = 1;
                }
                obj->CompleteRace(0);
                if (finished && Global<unsigned char>(NFS_ADDR(::nfs::frontend::PendingInGameDialogRequest())) == 0u) {
                    ::nfs::Named<::nfs::frontend::RaiseInGameDialog_549460Fn>(&::nfs::frontend::RaiseInGameDialog_549460)(0u);
                }
            } else {
                if (Global<int>(NFS_AT(networkServerMode)) != 0 &&
                    ::nfs::CodeAt<Countdown761b30Fn>(0x00654870u)(
                        &obj->field_6c, Global<unsigned>(NFS_AT(bss_009259BC))) == 0) {
                    ::nfs::Named<Plain761b30Fn>(&::nfs::world::SendClock_735ef0)(self);
                    obj->field_6c = 0xfa0;
                }
                if (::nfs::CodeAt<Countdown761b30Fn>(0x00654870u)(
                        &obj->field_70, Global<unsigned>(NFS_AT(bss_009259BC))) == 0) {
                    obj->SendPlayerState();
                    obj->field_70 = 0x4e20;
                }
                if (Elapsed_761b30(obj->field_cc) >
                    NFS_OBJ(earlySharedFloatTwo)) {
                    ::nfs::Named<Plain761b30Fn>(&::nfs::world::NoticeClockDrift_741bf0)(self);
                    obj->field_cc = Global<unsigned>(NFS_AT(publishedWallClockTicks));
                }
            }
            void* const player = obj->field_4;
            const int state = static_cast<::nfs::frontend::OnlineRacer*>(player)->field_1144;
            if (state == 4 || state == 6 || state == 0 || state == 5) {
                break;
            }
            ::nfs::Named<Deadline761b30Fn>(&::nfs::world::CheckDeadline_754fd0)(
                player, Global<unsigned>(NFS_AT(bss_00925970)));
            if ((At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x141) != 0u ||
                 Global<int>(NFS_AT(bss_00926064)) != 0) &&
                NFS_OBJ(onlineManagerStorage, .fixed_80.field_85) == 0u &&
                static_cast<::nfs::frontend::OnlineRacer*>(obj->field_4)->field_1264 <
                    NFS_OBJ(sharedFloatNegative3)) {
                for (unsigned k = 0; k < 4u; ++k) {
                    void* const opponent = ::nfs::race::RacerSlotAtIndex(self, k);
                    if (opponent == nullptr ||
                        ::nfs::Named<Byte761b30Fn>(&::nfs::world::StateAllows_734fe0)(opponent) !=
                            0u) {
                        continue;
                    }
                    ::nfs::Named<Bump761b30Fn>(&::nfs::sweep03::IncrementSaturatingCounter)(opponent, 4u);
                    ::nfs::Named<Mode761b30Fn>(&::nfs::frontend::OnlineRacer::ModeAndTagEntry)(opponent, 3,
                                                             0xbu);
                }
            }
            break;
        }
        case 6:
            obj->field_110 = 0u;
            __asm__ volatile("" ::: "memory");
            if (obj->field_78 == 0u ||
                obj->field_78 == 0x7fffffffu) {
                obj->field_78 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
            }
            break;
        default:
            break;
    }
    if (flush != 0u && ::nfs::CodeAt<Flag761b30Fn>(0x0078eba0u)() != 0u) {
        ::nfs::Named<Call761b30Fn>(&::nfs::net::Pump_7a1740)();
    }
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00762300, 84 bytes. Normalizes the XY pair in place: the squared
// length is rounded (`fstp` at 0x00762314) and its root taken (0x005C5E80,
// cdecl, `fsqrt`, answer in st(0)); a root below [0x008B5A0C] is raised
// to it (`test ah,0x5; jp` at 0x00762331, NaN kept); both components are
// scaled by [0x0089096C] / root and rounded. The root stays in st(0) at
// `ret` and every caller pops it (0x00776CBF, 0x0077BFF6). cdecl, `ret`.
using Normalize762300RootFn = long double(float value);

long double Normalize_762300(float* vector) {
    const long double y = vector[1];
    const long double x = vector[0];
    volatile float squared = static_cast<float>(x * x + y * y);
    long double root = ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
    if (root < NFS_OBJ(sharedFloat1eMinus6)) {
        root = NFS_OBJ(sharedFloat1eMinus6);
    }
    const long double inverse = NFS_OBJ(sharedUnitAndBaseInterface, .unity) / root;
    vector[0] = static_cast<float>(inverse * vector[0]);
    vector[1] = static_cast<float>(inverse * vector[1]);
    return root;
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00762920, 36 bytes. Planar distance between the points at +0x00 and
// +0x10 (x at +0, z at +8): both differences stay on the x87 stack, the
// sum dz*dz + dx*dx is rounded into the argument slot (`fstp DWORD PTR
// [esp]` at 0x00762936) and handed to 0x005C5E80 (cdecl, one word), whose
// `fld` answer comes back. thiscall with no stack words, `ret`.
using Distance762920RootFn = float(float value);

float NFS_THISCALL Distance_762920(void* self) {
    const long double dx =
        static_cast<long double>(At<float>(self, 0x0)) - At<float>(self, 0x10);
    const long double dz =
        static_cast<long double>(At<float>(self, 0x8)) - At<float>(self, 0x18);
    const float squared = static_cast<float>(dz * dz + dx * dx);
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(squared);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00763790, 49 bytes. Cell of the grid by a flat index: splits the index
// into a column and a row (0x00763700, thiscall on this, `ret 0xC`; the
// original lets it write the column over its own argument slot) and reads
// word [+0x20][row-stride +0x1C * column + row]. thiscall, `ret 0x4`.
using Cell763790SplitFn = void NFS_THISCALL(void* self, unsigned index,
                                            unsigned* first,
                                            unsigned* second);

unsigned NFS_THISCALL Cell_763790(void* self, unsigned index) {
    unsigned first = index;
    unsigned second;
    ::nfs::CodeAt<Cell763790SplitFn>(0x00763700u)(self, index, &first, &second);
    const unsigned slot = At<unsigned>(self, 0x1c) * first + second;
    return At<unsigned*>(self, 0x20)[slot];
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00764B60, 34 bytes. A zero selector expands the three bytes through
// 0x00764A10, any other through 0x00764960; both are thiscall with one
// word (`ret 0x4`) and read the object this body leaves untouched in ecx.
// thiscall, `ret 0x8`.
using Expand764b60Fn = void NFS_THISCALL(void* self, float* result);

void NFS_THISCALL Expand_764b60(void* self, int selector, float* result) {
    if (selector == 0) {
        CodeAt<Expand764b60Fn>(0x00764a10u)(self, result);
        return;
    }
    CodeAt<Expand764b60Fn>(0x00764960u)(self, result);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x00765870, 34 bytes. The 0x3FC-byte block at +0x2E4 is allocated on
// first use through 0x00652AD0 (a `jmp` to the CRT malloc 0x007C66D0:
// cdecl, one word, the caller cleans up). eax holds the field on both
// paths, so it is the answer. thiscall with no stack words, `ret`.

void* NFS_THISCALL Ensure_765870(void* self) {
    void* block = At<void*>(self, 0x2e4);
    if (block == nullptr) {
        block = ::nfs::memory::runtime::Allocate(0x3fcu);
        At<void*>(self, 0x2e4) = block;
    }
    return block;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00761b30, nfs::world::Update_761b30);
NFS_DIAGNOSTIC_CODE(0x00761b30, nfs::world::Update_761b30);
NFS_BIND_CODE(0x00762300, nfs::world::Normalize_762300);
NFS_DIAGNOSTIC_CODE(0x00762300, nfs::world::Normalize_762300);
NFS_BIND_CODE(0x00762920, nfs::world::Distance_762920);
NFS_DIAGNOSTIC_CODE(0x00762920, nfs::world::Distance_762920);
NFS_BIND_CODE(0x00763790, nfs::world::Cell_763790);
NFS_DIAGNOSTIC_CODE(0x00763790, nfs::world::Cell_763790);
NFS_BIND_CODE(0x00764b60, nfs::world::Expand_764b60);
NFS_DIAGNOSTIC_CODE(0x00764b60, nfs::world::Expand_764b60);
NFS_BIND_CODE(0x00765870, nfs::world::Ensure_765870);
NFS_DIAGNOSTIC_CODE(0x00765870, nfs::world::Ensure_765870);
