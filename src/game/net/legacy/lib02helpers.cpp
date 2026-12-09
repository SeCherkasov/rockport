#include "game/net/sessions/online_manager_storage.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "game/frontend/online/lobbygamesessions.h"
#include "game/net/sessions/session_peer_table.h"
#include "game/net/link/reporting_runtime.h"
#include "game/net/transport/session_packet_dispatcher.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/sessions/pending_request.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/clock.h"
#include "platform/threads.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
int NFS_THISCALL Reset_79df40(void* self, void* first, void* second);
}  // namespace nfs::frontend
namespace nfs::net {
int NFS_THISCALL QueueSetting_7960c0(void* self, const char* value);
int NFS_THISCALL SubmitRequest_79b0e0(void* self, const char* name, void* record, int first, int second);

int SessionNumber_840aa0(const void* session, unsigned key);
void NFS_THISCALL ApplyGameFlags_79b3a0(void* self);
void PublishEvent_79fa30(unsigned key, int detail);
void ResetBrowserState_79f240();
}  // namespace nfs::net
namespace nfs::race {
void NFS_THISCALL StartClock_735960(void* self, unsigned first, float lead, float limit, unsigned tag);
}  // namespace nfs::race
namespace nfs::sweep03 {
bool NFS_THISCALL IsField1144InSet(void* self);
}  // namespace nfs::sweep03
namespace nfs::sweep49 {
void ReadAccount_845150(void* out, const char* text);
}  // namespace nfs::sweep49
namespace nfs::time {
long long bGetTicker();
}  // namespace nfs::time
namespace nfs::world {
void NFS_THISCALL StepSlot_75f4f0(void* self, unsigned index, void* stream, unsigned flags);
}  // namespace nfs::world



// Bodies of EA library unit 02 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::net

namespace nfs::net {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace
// 0x0083C880: cdecl, four words -- puts a named string into a text.
// 0x00793340: thiscall, `ret 0x1c` -- queues a request.

// 0x0079CA30: cdecl, no words -- the room table (made on first use).
// 0x007960C0: thiscall, `ret 0x4`.
using Setting79ca90Fn = int NFS_THISCALL(void* self, const char* value);

// 0x0079CA90, 277 bytes. Kicks a user under the lock 0x009B441C / counter
// 0x009B4438: an empty name or a negative +0x1C answers -1. While the room
// table's block (+0x08 of 0x0079CA30) is live, the kick is first recorded
// there (0x007960C0); then a zeroed 0x80-byte text gets our name (+0x44)
// under 'NAME' (0x008B4CBC) and the victim under 'KICK' (0x008B6EA8), both
// through 0x0083C880, and is queued as 0x7561646D with the callback
// 0x00794FF0, no context and the second and third words (0x00793340).
// Answers what the queue answered. Thiscall, `ret 0xc`.
int NFS_THISCALL Kick_79ca90(char* self, const char* name, int first,
                             int second) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    if (name == nullptr || name[0] == 0 || At<int>(self, 0x1c) < 0) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        return -1;
    }
    auto* const block = ::nfs::Opaque(&::nfs::net::RosterOwnerPrefix::Instance()->member_08);
    if (block->field_00 != 0xffffffffu && block != nullptr) {
        ::nfs::Named<Setting79ca90Fn>(&::nfs::net::QueueSetting_7960c0)(
            ::nfs::net::RosterOwnerPrefix::Instance(), name);
    }
    alignas(8) char text[0x80];
    text[0] = 0;
    ::nfs::FillWords(text + 1, 0u, 0x1fu);
    text[0x7d] = 0;
    text[0x7e] = 0;
    text[0x7f] = 0;
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(nameFieldToken)), self + 0x44);
    ::nfs::net::PutEscapedParameter(
        text, 0x80, reinterpret_cast<const char*>(NFS_AT(rdata_008B6EA8)), name);
    const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
        ::nfs::net::LobbyCore::Global(), 0x7561646du, text,
        reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, static_cast<unsigned>(first), static_cast<unsigned>(second), 0);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
    return answer;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00798800 -- thiscall `ret 0x4`.

// 0x0079CF20 -- thiscall `ret 0x8`; 0x00794F80 -- singleton getter, cdecl;
// 0x0078FBC0 -- close, thiscall `ret`; 0x00652B00 -- CRT free relay.
using Free79d140Fn = void* (void* block);

// 0x0079D140, 75 bytes. With +0xC of the first word set, sends on the
// second (0x0079CF20 with 0, 0), otherwise refreshes it (0x00798800 with
// 1); then closes, frees and clears the singleton's block at +0x40.
// Cdecl, `ret`.
void Finish_79d140(void* request, void* target) {
    if (At<void*>(request, 0xC) != nullptr) {
        ::nfs::frontend::LobbyGameSessions::PostTaggedRequestEntry(
            static_cast<::nfs::frontend::LobbyGameSessions*>(target), 0u, 0u);
    } else {
        static_cast<::nfs::frontend::LobbyGameSessions*>(target)->PublishDetails(1u);
    }
    void* const owner = ::nfs::net::LobbyCore::Global();
    void* const block = At<void*>(owner, 0x40);
    if (block != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(block);
        ::nfs::memory::runtime::Release(block);
        At<void*>(owner, 0x40) = nullptr;
    }
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x00794F80 / 0x0079CA30 -- cdecl, no arguments, answer an object.
using SingletonFn79df40 = void*();
// 0x00845150 -- cdecl, two stack words, bare `ret`.
using ReadAccountFn79df40 = void(void* out, const char* text);
// 0x0078FBC0 -- thiscall, no stack words, bare `ret`.
// 0x00652B00 -- relay to the heap free, cdecl, one stack word.
using FreeFn79df40 = void* (void* block);
// 0x0079B0E0 -- thiscall, four stack words, `ret 0x10`.
using SubmitFn79df40 = int NFS_THISCALL(void* self, const char* name,
                                        void* record, int first, int second);
// Callback stored at +0x18 of the pending record, cdecl (`add esp,0x8`).
using NotifyFn79df40 = void(void* request, void* context);

}  // namespace

// 0x0079DFC0, 189 bytes. Completion handler: a zero status at +0xC of the
// request reads the account text (+0x10) into +0x1C of the target, copies
// +0x18/+0x1C of the pending record to +0xF8/+0xFC, frees the record and
// submits the next request (0x0079B0E0 on 0x0079CA30's object, callback
// 0x0079D100). Otherwise the pending record's callback hears the request
// and the record goes. cdecl, bare `ret`; the first word is unused.
void Complete_79dfc0(void* unused, void* request, void* target) {
    static_cast<void>(unused);
    void* const owner = ::nfs::net::LobbyCore::Global();
    if (At<int>(request, 0xc) != 0) {
        void* const pending = At<void*>(owner, 0x40);
        if (pending == nullptr) {
            return;
        }
        NotifyFn79df40* const notify = At<NotifyFn79df40*>(pending, 0x18);
        if (notify != nullptr) {
            notify(request, At<void*>(pending, 0x1c));
        }
        void* const held = At<void*>(owner, 0x40);
        if (held != nullptr) {
            ::nfs::net::PendingRequest::ReleasePayload(held);
            ::nfs::memory::runtime::Release(held);
        }
        At<void*>(owner, 0x40) = nullptr;
        return;
    }
    unsigned char* const at = static_cast<unsigned char*>(target);
    ::nfs::Named<ReadAccountFn79df40>(&::nfs::sweep49::ReadAccount_845150)(
        at + 0x1c, At<const char*>(request, 0x10));
    At<unsigned>(at, 0xf8) = At<unsigned>(At<void*>(owner, 0x40), 0x18);
    At<unsigned>(at, 0xfc) = At<unsigned>(At<void*>(owner, 0x40), 0x1c);
    void* const held = At<void*>(owner, 0x40);
    if (held != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(held);
        ::nfs::memory::runtime::Release(held);
        At<void*>(owner, 0x40) = nullptr;
    }
    void* const record = Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x134;
    void* const service = ::nfs::net::RosterOwnerPrefix::Instance();
    ::nfs::Named<SubmitFn79df40>(&::nfs::net::SubmitRequest_79b0e0)(
        service, reinterpret_cast<const char*>(at + 0x2c), record,
        CodeAddress(0x0079d100), reinterpret_cast<int>(target));
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x0079B3A0 -- thiscall, no stack words, bare `ret`.
using ApplyFlagsFn79df40 = void NFS_THISCALL(void* self);
// 0x0079CF20 / 0x0079DF40 -- thiscall, two stack words, `ret 0x8`.
using PostFn79df40 = int NFS_THISCALL(void* self, void* first, void* second);

// Drop the pending record at +0x40 of the singleton: the record's own
// callback at +0x18 hears `request` with the context at +0x1C first.
void FinishPending79df40(void* request) {
    void* const owner = ::nfs::net::LobbyCore::Global();
    void* const pending = At<void*>(owner, 0x40);
    if (pending == nullptr) {
        return;
    }
    NotifyFn79df40* const notify = At<NotifyFn79df40*>(pending, 0x18);
    if (notify != nullptr) {
        notify(request, At<void*>(pending, 0x1c));
    }
    void* const held = At<void*>(owner, 0x40);
    if (held != nullptr) {
        ::nfs::net::PendingRequest::ReleasePayload(held);
        ::nfs::memory::runtime::Release(held);
    }
    At<void*>(owner, 0x40) = nullptr;
}

}  // namespace

// 0x0079E080, 121 bytes. Completion handler: a zero status at +0xC reads
// the account text into +0x1C of the target and applies its game flags
// (0x0079B3A0); otherwise the target is reset (0x0079DF40 with two nulls).
// Either way the pending record is finished. cdecl, bare `ret`.
void Complete_79e080(void* unused, void* request, void* target) {
    static_cast<void>(unused);
    if (At<int>(request, 0xc) == 0) {
        ::nfs::Named<ReadAccountFn79df40>(&::nfs::sweep49::ReadAccount_845150)(
            static_cast<unsigned char*>(target) + 0x1c,
            At<const char*>(request, 0x10));
        ::nfs::Named<ApplyFlagsFn79df40>(&::nfs::net::ApplyGameFlags_79b3a0)(target);
    } else {
        ::nfs::Named<PostFn79df40>(&::nfs::frontend::Reset_79df40)(target, nullptr, nullptr);
    }
    FinishPending79df40(request);
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x0045CE40 bGetTicker -- cdecl, no arguments.
using Ticker79f360Fn = long long();
// 0x00735960 -- thiscall, four stack words, `ret 0x10`.
using StartClock79f360Fn = void NFS_THISCALL(void* self, unsigned first,
                                             float lead, float limit,
                                             unsigned tag);
// 0x00840AA0 -- cdecl, two stack words, bare `ret`.
using Number79f360Fn = int(const void* session, unsigned key);
// 0x0079F240 -- cdecl, no arguments, bare `ret`.
using Reset79f360Fn = void();
}  // namespace

// 0x0079F360, 123 bytes. Handler installed by 0x0079F690. With 0x009B4218
// set and a record whose +0x4 and +0x0 are zero and +0xC is 5: when the
// state 0x009B420C is 3 or the phase 0x009B41FC lies in 4..6 (signed), the
// clock at 0x009B0FA0 starts (0x00735960, 2.0f twice, tag = the 'mits'
// session number + 2) and the phase becomes 7; then the browser state is
// reset (tail jump to 0x0079F240). cdecl, bare `ret`; the first and third
// words are unused.
void Handle_79f360(void* event, void* record, void* context) {
    static_cast<void>(event);
    static_cast<void>(context);
    if (Global<int>(NFS_AT(bss_009B4218)) == 0) {
        return;
    }
    if (At<int>(record, 0x4) != 0 || At<int>(record, 0x0) != 0 ||
        At<int>(record, 0xc) != 5) {
        return;
    }
    const int phase = Global<int>(NFS_AT(bss_009B41FC));
    if (Global<int>(NFS_AT(bss_009B420C)) == 3 || (phase >= 4 && phase <= 6)) {
        void* const owner = ::nfs::net::LobbyCore::Global();
        const int number = ::nfs::Named<Number79f360Fn>(&::nfs::net::SessionNumber_840aa0)(
            At<void*>(owner, 0x38), 0x7374696du);
        const unsigned ticks = static_cast<unsigned>(
            ::nfs::Named<Ticker79f360Fn>(&::nfs::time::bGetTicker)());
        ::nfs::Named<StartClock79f360Fn>(&::nfs::race::StartClock_735960)(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), ticks, 2.0f, 2.0f,
            static_cast<unsigned>(number + 2));
        Global<int>(NFS_AT(bss_009B41FC)) = 7;
    }
    ::nfs::Named<Reset79f360Fn>(&::nfs::net::ResetBrowserState_79f240)();
}

}  // namespace nfs::net

namespace nfs::net {
namespace {
// 0x007EC1BD / 0x007EC1C8 -- RealSystem::Mutex Lock/Unlock, thiscall, `ret`.
using MutexFn79df40 = void NFS_THISCALL(void* self);
// Import slots 0x0089009C / 0x008900A0 -- InterlockedIncrement/Decrement.
using InterlockedFn79df40 = long NFS_STDCALL(long* counter);

constexpr auto kGuard79df40 = NFS_DATA_LOCATION(lobbyRequestMutex);
constexpr auto kCounter79df40 = NFS_DATA_LOCATION(lobbyRequestCounter);

void Take79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::thread::SystemMutex::Lock(reinterpret_cast<void*>(guard));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(counter));
}

void Drop79df40(unsigned guard = NFS_LOCATION_ADDRESS(kGuard79df40),
                unsigned counter = NFS_LOCATION_ADDRESS(kCounter79df40)) {
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(counter));
    ::nfs::thread::SystemMutex::Unlock(reinterpret_cast<void*>(guard));
}

}  // namespace

namespace {// Import slot 0x008900A4 -- GetTickCount.
using Tick79f690Fn = unsigned NFS_STDCALL();
}  // namespace

// 0x0079F690, 132 bytes. Clears 0x009B421C, stamps the four timers
// 0x009B40A0..0x009B40AC with GetTickCount minus 0x009B40D8, installs the
// handler 0x0079F360 with a null context at +0x4/+0x8 of 0x0079F090's
// object -- under the 0x009B42B8 lock only when the object's first word is
// set -- and sets the phase 0x009B41FC to 1. cdecl, bare `ret`.
void Start_79f690() {
    NFS_OBJ(bss_009B421C) = 0u;
    const unsigned now = ::nfs::platform::MillisecondTicks() -
                         NFS_OBJ(networkClockEpoch, .ticks);
    NFS_OBJ(bss_009B40A0) = now;
    NFS_OBJ(bss_009B40A4) = now;
    NFS_OBJ(bss_009B40A8) = now;
    NFS_OBJ(bss_009B40AC) = now;
    void* const self = ::nfs::net::ReportingRuntime::Global();
    bool locked = false;
    if (At<void*>(self, 0x0) != nullptr) {
        Take79df40(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
        locked = true;
    }
    At<unsigned>(self, 0x4) = CodeAddress(0x0079f360u);
    At<unsigned>(self, 0x8) = 0u;
    if (locked) {
        Drop79df40(NFS_AT(bss_009B42B8), NFS_AT(bss_009B42D4));
    }
    Global<int>(NFS_AT(bss_009B41FC)) = 1;
}

}  // namespace nfs::net

namespace nfs::net {
namespace {// 0x00732FD0 -- `ret 0x4`, reads only its stack word (ecx is set anyway).
using Read7a0540Fn = unsigned NFS_THISCALL(void* self, void* stream);
// 0x00735AD0 OnlineManager::GetOnlineRacer -- thiscall, `ret 0x4`.
using Racer7a0540Fn = void* NFS_THISCALL(void* self, unsigned index);
// 0x00733200 -- thiscall, no stack words, bare `ret`.
using Ready7a0540Fn = bool NFS_THISCALL(void* self);
// 0x0075F4F0 -- thiscall, three stack words, `ret 0xc`.
using Note7a0540Fn = void NFS_THISCALL(void* self, unsigned index,
                                       void* stream, unsigned value);
// 0x00734D10 -- `mov al,1; ret 0x8`, called with the racer in ecx.
using Accept7a0540Fn = bool NFS_THISCALL(void* self, unsigned value,
                                         void* racer);
// 0x0079F400 -- cdecl, four stack words, bare `ret`.
using Send7a0540Fn = unsigned (unsigned key, int kind, void* stream, int flag);
// 0x0079FA30 -- cdecl, two stack words, bare `ret`.
using Publish7a0540Fn = void(unsigned key, int detail);
}  // namespace

// 0x007A0540, 263 bytes. Finds the peer entry keyed `key` in the three
// 0x1C-byte entries 0x009B4250..0x009B42A4. With the count 0x009B4220 at
// least 6, the manager 0x009B0FA0 in state 5 and the entry found: reads two
// words off the stream (0x00732FD0 with 0x009B42D8, then 0x009B4440), and
// when the entry's racer exists and is ready (0x00733200) notes it
// (0x0075F4F0) and forwards (0x0079F400, kind 2) to every other live entry
// (+0x4 not -1, +0x10 at least 5) whose racer accepts (0x00734D10); then
// publishes the second word (0x0079FA30). cdecl, bare `ret`.
void SessionPacketDispatcher::RelayRacerEvent(BitStreamRecord* stream,
                                              unsigned key) {
    unsigned char* const first = ::nfs::OpaqueAt(::nfs::net::SessionPeerTableAddress());
    unsigned char* const last = first + ::nfs::net::kSessionPeerTableSize;
    unsigned char* entry = nullptr;
    for (unsigned char* at = first; at < last; at += 0x1c) {
        if (At<unsigned>(at, 0x4) == key) {
            entry = at;
            break;
        }
    }
    if (Global<int>(NFS_AT(networkSessionPumpState)) < 6) {
        return;
    }
    if (static_cast<int>(NFS_OBJ(onlineManagerStorage, .field_00)) != 5 || entry == nullptr) {
        return;
    }
    void* const manager = reinterpret_cast<void*>(NFS_AT(onlineManagerStorage));
    ::nfs::CodeAt<Read7a0540Fn>(0x00732fd0u)(
        stream, reinterpret_cast<void*>(NFS_AT(bss_009B42D8)));
    const unsigned value = ::nfs::CodeAt<Read7a0540Fn>(0x00732fd0u)(
        stream, reinterpret_cast<void*>(NFS_AT(bss_009B4440)));
    const unsigned index = At<unsigned>(entry, 0x0);
    void* const racer =
        ::nfs::CodeAt<Racer7a0540Fn>(0x00735ad0u)(manager, index);
    if (racer == nullptr) {
        return;
    }
    if (!::nfs::Named<Ready7a0540Fn>(&::nfs::sweep03::IsField1144InSet)(racer)) {
        return;
    }
    ::nfs::Named<Note7a0540Fn>(&::nfs::world::StepSlot_75f4f0)(manager, index, stream, value);
    for (unsigned char* at = first; at < last; at += 0x1c) {
        const unsigned other = At<unsigned>(at, 0x4);
        if (other == 0xffffffffu || other == key) {
            continue;
        }
        if (At<int>(at, 0x10) < 5) {
            continue;
        }
        void* const peer = ::nfs::CodeAt<Racer7a0540Fn>(0x00735ad0u)(
            manager, At<unsigned>(at, 0x0));
        if (peer == nullptr) {
            continue;
        }
        if (!::nfs::CodeAt<Accept7a0540Fn>(0x00734d10u)(peer, value, racer)) {
            continue;
        }
        ::nfs::CodeAt<Send7a0540Fn>(0x0079f400u)(At<unsigned>(at, 0x4), 2,
                                                stream, 0);
    }
    ::nfs::Named<Publish7a0540Fn>(&::nfs::net::PublishEvent_79fa30)(key, static_cast<int>(value));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079ca90, nfs::net::Kick_79ca90);
NFS_DIAGNOSTIC_CODE(0x0079ca90, nfs::net::Kick_79ca90);
NFS_BIND_CODE(0x0079d140, nfs::net::Finish_79d140);
NFS_DIAGNOSTIC_CODE(0x0079d140, nfs::net::Finish_79d140);
NFS_BIND_CODE(0x0079dfc0, nfs::net::Complete_79dfc0);
NFS_DIAGNOSTIC_CODE(0x0079dfc0, nfs::net::Complete_79dfc0);
NFS_BIND_CODE(0x0079e080, nfs::net::Complete_79e080);
NFS_DIAGNOSTIC_CODE(0x0079e080, nfs::net::Complete_79e080);
NFS_BIND_CODE(0x0079f360, nfs::net::Handle_79f360);
NFS_DIAGNOSTIC_CODE(0x0079f360, nfs::net::Handle_79f360);
NFS_BIND_CODE(0x0079f690, nfs::net::Start_79f690);
NFS_DIAGNOSTIC_CODE(0x0079f690, nfs::net::Start_79f690);
NFS_BIND_CODE(0x007a0540, nfs::net::SessionPacketDispatcher::RelayRacerEvent);
NFS_DIAGNOSTIC_CODE(0x007a0540, nfs::net::SessionPacketDispatcher::RelayRacerEvent);
