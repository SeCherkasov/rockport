#include "core/original_data/shared/text_tokens.h"
#include "game/net/rooms/request_storage.h"
#include "game/net/rooms/lobbychat.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/sessionrecords.h"
#include "game/net/stats/race_countdown_notices.h"

#include <bit>
#include "core/hook.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/init/build_identity.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/net/parameters/time_parameter.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/string/string.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Accepted session and wire-message providers.
namespace nfs::net {
bool NFS_THISCALL NamedFlag_790790(void*, unsigned);
unsigned NFS_THISCALL NamedWordAt_7907d0(void*, int);
int SessionNumber_840aa0(const void*, unsigned);
}
namespace nfs::sweep04 { void* GetSingleton_79a9e0(); }
namespace nfs::str {
int Compare(const char*, const char*);
int Format(char*, const char*, ...);
}

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
using Half = unsigned short __attribute__((may_alias, aligned(1)));
unsigned Address(const volatile void* value) { return reinterpret_cast<unsigned>(value); }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Write(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void WriteByte(unsigned address, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(address) = value;
}
int Signed(unsigned bits) { return std::bit_cast<int>(bits); }
char* Text(unsigned address) { return reinterpret_cast<char*>(address); }
unsigned Game() { return Read(NFS_AT_INT(bss_0091CF90)); }
void Enter() {
    thread::SystemMutex::Lock(Pointer(NFS_AT_INT(lobbyRequestMutex)));
    platform::InterlockedIncrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
}
void Leave() {
    platform::InterlockedDecrement(reinterpret_cast<volatile long*>(NFS_AT_INT(lobbyRequestCounter)));
    thread::SystemMutex::Unlock(Pointer(NFS_AT_INT(lobbyRequestMutex)));
}
unsigned Remainder(unsigned stamp, unsigned now) {
    return stamp > now ? stamp - now : 0u;
}
void PublishClock(unsigned stamp, unsigned paused, unsigned grace) {
    // All three words were evaluated before the singleton callback in native.
    void* const sender = sweep04::GetSingleton_79a9e0();
    LobbyChat::SendRaceClock(static_cast<LobbyChat*>(sender),
        Signed(stamp), static_cast<unsigned char>(paused), Signed(grace));
}
__attribute__((noipa)) bool StageRaceClockReset(RegistryRuntimePrefix* owner,
                                               volatile unsigned* packet) {
    auto& clock = *static_cast<volatile RegistryRuntimePrefix*>(owner);
    if (clock.raceClock == ~0u) return false;
    // The outgoing clock words are already pending when the stamps clear.
    packet[2] = 0;
    packet[1] = 1;
    packet[0] = ~0u;
    clock.lastChanceDeadline = ~0u;
    clock.graceDeadline = ~0u;
    clock.raceClock = ~0u;
    return true;
}
int FinishStamp(unsigned owner, unsigned offset) {
    Leave();
    return Signed(Read(owner + offset));
}

// Both native text builders clear byte0, unaligned DWORDs, WORD and BYTE.
void ClearText(char* text, unsigned dwords) {
    WriteByte(Address(text), 0);
    unsigned next = Address(text) + 1u;
    for (unsigned index = 0; index != dwords; ++index, next += 4u) Write(next, 0);
    *reinterpret_cast<volatile Half*>(next) = 0;
    WriteByte(next + 2u, 0);
}
struct alignas(8) RankFrame {
    char key[8];
    char text[0x928];
};
static_assert(offsetof(RankFrame, text) == 8);
static_assert(sizeof(RankFrame) == 0x930);

int RequestStatisticsIncoming(RosterOwnerPrefix*, const volatile unsigned*, char*)
    __attribute__((noipa, force_align_arg_pointer));
int RequestStatisticsIncoming(RosterOwnerPrefix* owner,
        const volatile unsigned* arguments, char* text) {
    const unsigned self = Address(owner);
    Enter();
    if (Read(self + 8u) == ~0u) {
        Leave();
        return -1;
    }
    const char* const selected = frontend::SelectedIdentityStorage(Pointer(Game() + 0x134u));
    if (str::Compare(Text(self + 0x40u), selected) != 0) {
        Leave();
        return -1;
    }
    const unsigned session = Address(LobbyCore::Global());
    const unsigned current = Read(session + 0x40u);
    bool standing = false;
    if (current != 0u && Read(current + 8u) == 0x67737461u) {
        standing = Read(current + 0x20u) != ~0u;
    } else {
        const unsigned ring = session + 0x30u;
        unsigned node = Read(ring);
        while (node != ring) {
            if (Read(node + 8u) == 0x67737461u) {
                standing = Read(node + 0x20u) != ~0u;
                break;
            }
            node = Read(node);
        }
    }
    if (standing) {
        Leave();
        return -1;
    }
    const int count = Signed(Read(self + 0x214u));
    const int minimum = Signed(Read(self + 0x170u));
    if (count < minimum) {
        Leave();
        return -1;
    }
    ClearText(text, 0x7f);
    PutEscapedParameter(text, 0x200, Text(NFS_AT_INT(nameFieldToken)), Text(self + 0xcu));
    // Actual S8 then S4 are captured before the fresh singleton call.
    const unsigned second = arguments[1];
    const unsigned first = arguments[0];
    auto* const holder = LobbyCore::Global();
    const int answer = PendingRequestList::AllocateAndLink(holder, 0x67737461u,
        text, reinterpret_cast<unsigned>(&::nfs::net::LobbyCore::CompletePendingRequest), nullptr, first, second, 0);
    Leave();
    return answer;
}

int RankReportIncoming(LobbyCore*, const volatile unsigned*, RankFrame*)
    __attribute__((noipa, force_align_arg_pointer));
int RankReportIncoming(LobbyCore* owner, const volatile unsigned* arguments, RankFrame* frame) {
    Enter();
    int answer;
    if (Signed(str::Length(Text(NFS_AT_INT(bss_009B479C)))) > 0) {
        char* const text = frame->text;
        ClearText(text, 0x249);
        PutEscapedParameter(text, 0x928, Text(NFS_AT_INT(rdata_008B708C)),
                            Text(NFS_AT_INT(bss_009B4708)));
        const unsigned when = Read(NFS_AT_INT(bss_009B4748));
        TimeParameter::WriteEpoch(text, 0x928, Text(NFS_AT_INT(rdata_008B7084)), when);
        PutEscapedParameter(text, 0x928, Text(NFS_AT_INT(rdata_008B707C)),
                            Text(NFS_AT_INT(bss_009B474C)));
        PutEscapedParameter(text, 0x928, Text(NFS_AT_INT(rdata_008B7074)),
                            Text(NFS_AT_INT(bss_009B479C)));
        PutEscapedParameter(text, 0x928, Text(NFS_AT_INT(rdata_008B706C)),
                            Text(NFS_AT_INT(rdata_008A8910)));
        const char* const sku = init::BuildIdentity::SkuName();
        PutEscapedParameter(text, 0x928, Text(NFS_AT_INT(rdata_008B6D8C) + 8u), sku);
        unsigned index = 0;
        const auto& slots = *reinterpret_cast<const copy::Bss_009B475C*>(NFS_AT(bss_009B475C));
        for (const auto& slot : slots) {
            if (Signed(str::Length(slot.value)) <= 0) break;
            str::Format(frame->key, Text(NFS_AT_INT(rdata_008B7064)), index);
            PutEscapedParameter(text, 0x928, frame->key, slot.value);
            str::Format(frame->key, Text(NFS_AT_INT(rdata_008B705C)), index);
            PutEscapedParameter(text, 0x928, frame->key, Text(NFS_AT_INT(rdata_008A8910)));
            str::Format(frame->key, Text(NFS_AT_INT(rdata_008B7054)), index);
            PutEscapedParameter(text, 0x928, frame->key, Text(NFS_AT_INT(sharedZeroSentinel)));
            ++index;
        }
        const unsigned second = arguments[1];
        const unsigned first = arguments[0];
        answer = PendingRequestList::AllocateAndLink(owner, 0x72616e6bu, text,
            CodeAddress(0x00790180u), owner, first, second, 0);
    } else {
        answer = 0;
    }
    // Both paths reset the fresh roster after preserving the complete reply.
    auto* const scratch = RosterOwnerPrefix::Instance();
    const unsigned block = Address(scratch) + 8u;
    for (unsigned index = 0; index != 0x19du; ++index) Write(block + index * 4u, 0);
    Write(block, ~0u);
    Leave();
    return answer;
}
}  // namespace

int NFS_THISCALL RegistryRuntimePrefix::ResetRaceClock(RegistryRuntimePrefix*) {
    // E-12..E-4 are the real outgoing homes; E-16 is a private CFA anchor.
    // Keep the packet intact during the aligned singleton call, then let
    // SendRaceClockEntry consume those exact words and return its full EAX.
    asm volatile(
        "subl $12,%%esp\n\t.cfi_adjust_cfa_offset 12\n\t"
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tleal 4(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %P[stage]\n\t"
        "testb %%al,%%al\n\tjz 1f\n\t.cfi_remember_state\n\t"
        "andl $-16,%%esp\n\tcall %P[chat]\n\tmovl %%eax,%%ecx\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "call %P[send]\n\t.cfi_adjust_cfa_offset -12\n\tret\n\t"
        ".cfi_restore_state\n\t1:\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,16\n\t"
        "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tmovl $-1,%%eax\n\tret"
        : : [stage] "i"(&StageRaceClockReset), [chat] "i"(&sweep04::GetSingleton_79a9e0),
            [send] "i"(&LobbyChat::SendRaceClockEntry) : "memory", "cc");
}

int NFS_THISCALL RegistryRuntimePrefix::PollRaceClock(RegistryRuntimePrefix* owner) {
    const unsigned self = Address(owner);
    const unsigned lobby = Address(LobbyCore::Global());
    const unsigned session = Read(lobby + 0x38u);
    if (session == 0u) return -1;
    Enter();
    const unsigned now = static_cast<unsigned>(SessionNumber_840aa0(Pointer(session), 0x7374696du));
    if (Read(Game() + 0x13cu) != 0u) {
        if (Read(self + 0x108u) == ~0u || ReadByte(self + 0x10cu) == 1u)
            return FinishStamp(self, 0x108);
        Leave();
        return Signed(Remainder(Read(self + 0x108u), now));
    }
    if (ReadByte(self + 0x10du) == 1u) {
        unsigned stamp = Read(self + 0x100u);
        WriteByte(self + 0x10du, 0);
        if (stamp == ~0u) stamp = Read(self + 0x108u);
        const unsigned paused = ReadByte(self + 0x10cu);
        PublishClock(stamp, paused, 0);
    }
    const unsigned holder = Address(RosterOwnerPrefix::Instance());
    const unsigned roster = Read(holder + 8u) == ~0u ? 0u : holder + 8u;
    bool worth = Read(self + 0x1cu) != ~0u && roster != 0u;
    unsigned players = 0;
    if (worth) {
        players = Read(roster + 0x20cu);
        worth = Signed(players) >= 2;
        if (worth) worth = (Read(roster + 0x164u) & 0x80000u) == 0u;
        if (worth) worth = static_cast<int>(ReadByte(Game() + 0x138u)) <= Signed(players);
    }
    if (!worth) {
        // Native 79CED3 inlines the same reset and discards its queue reply.
        ResetRaceClock(owner);
        return FinishStamp(self, 0x108);
    }
    bool allReady = true;
    unsigned index = 0;
    if (Signed(players) > 0) {
        do {
            if (NamedWordAt_7907d0(owner, Signed(index)) != 3u) {
                allReady = false;
                break;
            }
            players = Read(roster + 0x20cu);
            ++index;
        } while (Signed(index) < Signed(players));
    }
    if (!allReady) {
        const unsigned stamp = Read(self + 0x108u);
        if (stamp == ~0u) return FinishStamp(self, 0x108);
        if (ReadByte(self + 0x10cu) == 0u) {
            const unsigned left = Remainder(stamp, now);
            Write(self + 0x108u, left);
            WriteByte(self + 0x10cu, 1);
            PublishClock(left, 1, 0);
        }
        Write(self + 0x100u, ~0u);
        Write(self + 0x104u, ~0u);
        return FinishStamp(self, 0x108);
    }
    const unsigned runningStamp = Read(self + 0x108u);
    if (runningStamp == ~0u || ReadByte(self + 0x10cu) == 1u) {
        unsigned value = runningStamp;
        if (ReadByte(self + 0x10cu) == 0u) value = 0x3cu;
        value += now;
        Write(self + 0x108u, value);
        WriteByte(self + 0x10cu, 0);
        PublishClock(value, 0, 0);
        Leave();
        return Signed(Read(self + 0x108u) - now);
    }
    bool hurried = false;
    unsigned count = Read(self + 0x40u);
    index = 0;
    if (Signed(count) > 0) {
        do {
            if (NamedFlag_790790(owner, index)) {
                hurried = true;
                break;
            }
            count = Read(self + 0x40u);
            ++index;
        } while (Signed(index) < Signed(count));
    }
    const unsigned stamp = Read(self + 0x108u);
    const unsigned left = Remainder(stamp, now);
    volatile auto& notices = PendingRaceCountdownNotices();
    if (hurried) {
        if (Read(self + 0x100u) != ~0u) {
            PublishClock(stamp, 0, ~0u);
            notices.hurryDown = 1;
        }
        Write(self + 0x104u, ~0u);
        Write(self + 0x100u, ~0u);
        Leave();
        return Signed(left);
    }
    if (Read(self + 0x104u) == ~0u) Write(self + 0x104u, now + 5u);
    if (Read(self + 0x104u) >= now || left <= 10u) {
        Leave();
        return Signed(left);
    }
    if (Read(self + 0x100u) == ~0u) {
        Write(self + 0x100u, now + 10u);
        notices.hurryUp = 1;
        const unsigned warning = Read(self + 0x100u);
        PublishClock(warning, 0, 1);
    }
    Leave();
    return Signed(Remainder(Read(self + 0x100u), now));
}

int RosterOwnerPrefix::RequestRaceStatistics(RosterOwnerPrefix* owner, unsigned first, unsigned second) {
    volatile unsigned arguments[2]{first, second};
    alignas(8) char text[0x200];
    return RequestStatisticsIncoming(owner, arguments, text);
}
int NFS_THISCALL RosterOwnerPrefix::RequestRaceStatisticsEntry(
        RosterOwnerPrefix*, unsigned, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\t"
                 "sub $0x200,%%esp\n\tmov %%esp,%%edx\n\tlea 8(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $12"
        : : [body] "i"(&RequestStatisticsIncoming) : "memory");
}
int LobbyCore::ReportRaceRank(LobbyCore* owner, unsigned first, unsigned second) {
    volatile unsigned arguments[2]{first, second};
    RankFrame frame;
    return RankReportIncoming(owner, arguments, &frame);
}
int NFS_THISCALL LobbyCore::ReportRaceRankEntry(LobbyCore*, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-8,%%esp\n\t"
                 "sub $0x930,%%esp\n\tmov %%esp,%%edx\n\tlea 8(%%ebp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $8"
        : : [body] "i"(&RankReportIncoming) : "memory");
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0079cbb0, nfs::net::RegistryRuntimePrefix::PollRaceClock);
NFS_DIAGNOSTIC_CODE(0x0079cbb0, nfs::net::RegistryRuntimePrefix::PollRaceClock);
NFS_BIND_CODE(0x0079ab90, nfs::net::RegistryRuntimePrefix::ResetRaceClock);
NFS_DIAGNOSTIC_CODE(0x0079ab90, nfs::net::RegistryRuntimePrefix::ResetRaceClock);
NFS_BIND_CODE(0x00795b00, nfs::net::RosterOwnerPrefix::RequestRaceStatisticsEntry);
NFS_DIAGNOSTIC_CODE(0x00795b00, nfs::net::RosterOwnerPrefix::RequestRaceStatisticsEntry);
NFS_BIND_CODE(0x0079d550, nfs::net::LobbyCore::ReportRaceRankEntry);
NFS_DIAGNOSTIC_CODE(0x0079d550, nfs::net::LobbyCore::ReportRaceRankEntry);
