#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/net/sessions/runtime_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/world/original_data/world_object_slots.h"
#include "game/time/published_clock_ticks.h"
#include "game/anim/legacy/canimplayer.h"
#include "game/net/sessions/session_ring_owner.h"
#include "game/net/legacy/onlinemanager.h"
#include "game/frontend/online/onlineracer.h"
#include "game/message/events/online_race_over_message.h"
#include "game/race/session/session_race_settings.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/time/clock.h"
#include "game/sim/system_publication.h"
#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL SetByte_79a1d0(void*, const unsigned char*);
void Publish_7a1050();
}
namespace nfs::sweep13 { void* GetSingleton_79bac0(); }
namespace nfs::sweep28 { void NFS_THISCALL SortAndRank_735d20(void*); }
namespace nfs::memory { void HeapFree(void*); }
namespace nfs::message { void* NFS_THISCALL Post_654af0(void*, unsigned); }
namespace nfs::math { unsigned RandomBelow_45d9a0(unsigned, unsigned*); }
namespace nfs::world { unsigned NFS_THISCALL Reset14_627860(void*, void*); }
namespace nfs::net { void NFS_THISCALL PackReport_741780(void*); }

namespace nfs::net {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
typedef void* Pointer __attribute__((may_alias, aligned(1)));
unsigned Read(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(object) + offset);
}
void Store(void* object, unsigned offset, unsigned value) {
    *reinterpret_cast<volatile Word*>(reinterpret_cast<unsigned>(object) + offset) = value;
}
unsigned char Byte(const void* object, unsigned offset) {
    return *reinterpret_cast<const volatile unsigned char*>(reinterpret_cast<unsigned>(object) + offset);
}
void StoreByte(void* object, unsigned offset, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(reinterpret_cast<unsigned>(object) + offset) = value;
}
frontend::OnlineRacer* Participant(const OnlineManager* self, unsigned index) {
    return static_cast<frontend::OnlineRacer*>(
        *reinterpret_cast<const volatile Pointer*>(reinterpret_cast<unsigned>(self) + 8 + index * 4));
}
frontend::OnlineRacer* Preferred(const OnlineManager* self) {
    return static_cast<frontend::OnlineRacer*>(
        *reinterpret_cast<const volatile Pointer*>(reinterpret_cast<unsigned>(self) + 4));
}
constexpr unsigned kMode = offsetof(frontend::OnlineRacer, sessionMode);
constexpr unsigned kRetain = offsetof(frontend::OnlineRacer, retainAfterRace);
constexpr unsigned kTag = offsetof(frontend::OnlineRacer, sessionTag);
constexpr unsigned kModeTag = offsetof(frontend::OnlineRacer, modeTag);
constexpr unsigned kFinishTicks = offsetof(frontend::OnlineRacer, field_125c);
bool RetainedMode(unsigned mode) {
    return mode == 4 || mode == 6 || mode == 0 || mode == 5;
}
const volatile float& Constant(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

// Keep the signed FILD/product extended; the ordered FCOMP drops unordered.
bool InPhotoWindow(const void* participant, const long double& finished) {
    unsigned char inside;
    asm volatile(
        "fldt %[finished]\n\tfildl %[ticks]\n\tfmuls %[scale]\n\tfsub %%st(1),%%st\n\t"
        "fabs\n\tfcomps %[window]\n\tfnstsw %%ax\n\tfstp %%st(0)\n\ttestb $0x41,%%ah\n\tsetnp %[inside]"
        : [inside] "=qm"(inside)
        : [finished] "m"(finished),
          [ticks] "m"(*reinterpret_cast<const volatile Word*>(reinterpret_cast<unsigned>(participant) + kFinishTicks)),
          [scale] "m"(Constant(NFS_AT_INT(sharedQuarterMillisecond))),
          [window] "m"(Constant(NFS_AT_INT(sharedFloat0p3)))
        : "eax", "st", "cc", "memory");
    return inside != 0;
}

int CompletionStamp(const volatile unsigned& home, unsigned heldSpan) {
    long double value;
    asm volatile(
        "fildl %[home]\n\ttestl %[span],%[span]\n\tjns 1f\n\tfadds %[wrap]\n\t1:\n\t"
        "fmuls %[milli]\n\tfmuls %[frames]\n\tfadds %[half]"
        : "=t"(value)
        : [home] "m"(home), [span] "r"(heldSpan),
          [wrap] "m"(Constant(NFS_AT_INT(sharedUnsigned32WrapFloat))),
          [milli] "m"(Constant(NFS_AT_INT(earlySharedFloat0p001))),
          [frames] "m"(Constant(NFS_AT_INT(sharedFloat4000))),
          [half] "m"(Constant(NFS_AT_INT(sharedGeneralHalf)))
        : "cc", "memory");
    return math::IntegerConversion::ToInt32(value);
}

// The pointer is pending before Singleton, then borrowed by SetByte after it.
__attribute__((naked, noipa)) void ClearFrontendRaceFlag(unsigned char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "movl 8(%%ebp),%%eax\n\tpushl %%eax\n\tmovb $0,(%%eax)\n\tcall %P[singleton]\n\t"
        "movl %%eax,%%ecx\n\tcall %P[set]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [singleton] "i"(&sweep13::GetSingleton_79bac0),
            [set] "i"(&frontend::SetByte_79a1d0) : "memory", "cc");
}

// Native dispatch key is still pending at incoming S4. Align only the host call.
__attribute__((naked, noipa)) void NFS_THISCALL PostCompletionMessage(void*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\tsubl $12,%%esp\n\t"
        "pushl 8(%%ebp)\n\tcall %P[post]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [post] "i"(&message::Post_654af0) : "memory", "cc");
}
} // namespace

struct __attribute__((may_alias)) OnlineManager::CompletionFrame {
    unsigned saved[4];                    // native E-48 .. E-36
    unsigned char unk_10[3];
    unsigned char clearFlag;              // E-29
    unsigned char messageKind;            // E-28; upper bytes remain untouched
    unsigned char unk_15[3];
    volatile unsigned pendingDispatch;    // E-24, original pending packet address
    message::OnlineRaceOverMessage message; // E-20
};

void OnlineManager::PrepareCompletionMessage(OnlineManager* self, CompletionFrame* frame) {
    frame->messageKind = Read(self, 0xc4) == 1 ? 0 : 1;
}

void OnlineManager::SettleParticipantModes() {
    auto* const active = Preferred(this);
    if (active != nullptr) {
        if (!RetainedMode(Read(active, kMode))) Store(active, kMode, 6);
        Store(active, kModeTag, 0xc);
    }
    for (unsigned index = 0; index != 4; ++index) {
        auto* const car = Participant(this, index);
        if (car == nullptr || car == Preferred(this)) continue;
        const unsigned mode = Read(car, kMode);
        if (RetainedMode(mode) || mode == 3) continue;
        if (static_cast<int>(Read(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), 0)) >= 6 &&
            static_cast<int>(mode) < 2) continue;
        if (!RetainedMode(Read(car, kMode))) Store(car, kMode, 0);
        Store(car, kModeTag, 0xc);
    }
}

void OnlineManager::MarkParticipantRetention() {
    for (unsigned index = 0; index != 4; ++index) {
        auto* const car = Participant(this, index);
        if (car != nullptr) StoreByte(car, kRetain, RetainedMode(Read(car, kMode)) ? 0 : 1);
    }
}

void OnlineManager::ResolvePhotoFinish() {
    if (Read(reinterpret_cast<void*>(NFS_AT(networkServerMode)), 0) == 0) return;
    long double finished;
    asm volatile("fildl %1\n\tfmuls %2" : "=t"(finished)
        : "m"(*reinterpret_cast<const volatile Word*>(NFS_AT(publishedWorldClockTicks))),
          "m"(Constant(NFS_AT_INT(sharedQuarterMillisecond))));
    int count = 0;
    int remembered = -1;
    for (unsigned index = 0; index != 4; ++index) {
        auto* const car = Participant(this, index);
        if (car == nullptr || car == Preferred(this) || !InPhotoWindow(car, finished)) continue;
        ++count;
        if (count == 1) { remembered = static_cast<int>(index); continue; }
        if (Read(car, kMode) != 0) Store(car, kMode, 0);
        if (remembered >= 0) {
            auto* const earlier = Participant(this, static_cast<unsigned>(remembered));
            if (Read(earlier, kMode) != 0) Store(earlier, kMode, 0);
            remembered = -1;
        }
    }
    if (count > 1) {
        auto* const active = Preferred(this);
        if (Read(active, kMode) != 4) Store(active, kMode, 4);
    }
}

void OnlineManager::PublishCompletionReport() {
    sweep28::SortAndRank_735d20(this);
    PackReport_741780(this);
    StoreByte(this, 0x68, 0);
    for (unsigned offset = 0x48; offset != 0x68; offset += 4) Store(this, offset, 0);
}

void OnlineManager::StampRaceCompletion(volatile unsigned* argument) {
    const unsigned now = time::TicksSinceEpoch(reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()));
    const unsigned span = now - Read(reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)), 0x20);
    *argument = span;
    const int stamp = CompletionStamp(*argument, span);
    world::Reset14_627860(sim::ReadPublishedScheduler(),
                         reinterpret_cast<void*>(static_cast<unsigned>(stamp)));
}

unsigned OnlineManager::ReleaseIdleCarsBorrowed(OnlineManager* self, volatile unsigned* remaining) {
    volatile auto& settings = race::SessionRaceSettings::Current();
    settings.unk_14 = 1;
    *remaining = 4;
    unsigned index = 0;
    do {
        auto* const car = Participant(self, index);
        if (car != nullptr && car != Preferred(self)) {
            if (Byte(car, kRetain) == 0) {
                frontend::OnlineRacer::Destroy(car);
                memory::HeapFree(car);
                Store(self, 8 + index * 4, 0);
                StoreByte(self, 0x18, static_cast<unsigned char>(Byte(self, 0x18) - 1));
            } else {
                const unsigned tag = Read(car, kTag);
                StoreByte(car, kRetain, 0);
                if (tag != 0) Store(car, kTag, 0);
            }
        }
        ++index;
        const unsigned next = *remaining - 1;
        *remaining = next;
        if (next == 0) return next;
    } while (true);
}

unsigned OnlineManager::ReleaseIdleCars() {
    volatile unsigned remaining;
    return ReleaseIdleCarsBorrowed(this, &remaining);
}

void OnlineManager::CompleteRaceBorrowed(OnlineManager* self, CompletionFrame* frame,
                                       volatile unsigned* argument) {
    static_assert(sizeof(CompletionFrame) == 0x30);
    static_assert(offsetof(CompletionFrame, clearFlag) == 0x13);
    static_assert(offsetof(CompletionFrame, messageKind) == 0x14);
    static_assert(offsetof(CompletionFrame, pendingDispatch) == 0x18);
    static_assert(offsetof(CompletionFrame, message) == 0x1c);
    if (Read(reinterpret_cast<void*>(NFS_AT(activeWorldInstance)), 0) != 0) {
        anim::CAnimPlayer::EndOnlinePause(
            (&::nfs::anim::WorldAnimationPlayer()));
    }
    if (Read(*reinterpret_cast<const volatile Pointer*>(NFS_AT(bss_0091CF90)), 0x13c) == 0) {
        ClearFrontendRaceFlag(&frame->clearFlag);
    }
    const unsigned state = Read(self, 0);
    if (state == 5 || state == 3 || state == 4) {
        if (*reinterpret_cast<const volatile unsigned char*>(argument) != 0) self->SettleParticipantModes();
        self->MarkParticipantRetention();
        self->ResolvePhotoFinish();
        self->PublishCompletionReport();
    }
    if (*reinterpret_cast<const volatile unsigned char*>(argument) == 0) {
        const unsigned before = Read(self, 0);
        if (before != 6) {
            Store(self, 0, 6);
            if (before == 5) self->StampRaceCompletion(argument);
            return;
        }
    }
    if (Byte(self, 0x111) == 0) { StopSession(self, 0); return; }
    math::RandomBelow_45d9a0(2, &self->field_c0);
    self->ReleaseIdleCars();
    const unsigned before = Read(self, 0);
    if (before != 3) {
        Store(self, 0, 3);
        if (before == 5) self->StampRaceCompletion(argument);
    }
    frontend::Publish_7a1050();
}

void OnlineManager::CompleteRace(unsigned char full) {
    volatile unsigned argument = full;
    CompletionFrame frame;
    PrepareCompletionMessage(this, &frame);
    frame.message.Initialize(frame.messageKind);
    message::Post_654af0(&frame.message, 0x20d60dbf);
    CompleteRaceBorrowed(this, &frame, &argument);
}

void NFS_THISCALL OnlineManager::CompleteRaceEntry(OnlineManager*, unsigned) {
    asm volatile(
        "subl $32,%%esp\n\t.cfi_def_cfa_offset 36\n\tpushl %%ebx\n\t.cfi_def_cfa_offset 40\n\t.cfi_offset 3,-40\n\t"
        "pushl %%ebp\n\t.cfi_def_cfa_offset 44\n\t.cfi_offset 5,-44\n\tpushl %%esi\n\t.cfi_def_cfa_offset 48\n\t.cfi_offset 6,-48\n\t"
        "pushl %%edi\n\t.cfi_def_cfa_offset 52\n\t.cfi_offset 7,-52\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tmovl %%ecx,%%esi\n\t"
        "andl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%ebp\n\tpushl %%esi\n\tcall %P[prepare]\n\tmovl %%ebp,%%esp\n\t"
        "pushl $0x20d60dbf\n\tmovl %%esp,%%eax\n\tmovl %%eax,24(%%ebp)\n\tpushl 20(%%ebp)\n\tleal 28(%%ebp),%%ecx\n\tcall %P[construct]\n\t"
        "movl %%eax,%%ecx\n\tcall %P[post]\n\t"
        "leal 52(%%ebp),%%eax\n\tandl $-16,%%esp\n\tsubl $4,%%esp\n\tpushl %%eax\n\tpushl %%ebp\n\tpushl %%esi\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa 4,52\n\tpopl %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 48\n\tpopl %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 44\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa_offset 40\n\tpopl %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 36\n\taddl $32,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $4"
        : : [prepare] "i"(&OnlineManager::PrepareCompletionMessage),
            [construct] "i"(&message::OnlineRaceOverMessage::ConstructEntry),
            [post] "i"(&PostCompletionMessage), [body] "i"(&OnlineManager::CompleteRaceBorrowed)
        : "memory", "cc");
}

unsigned NFS_THISCALL OnlineManager::ReleaseIdleCarsEntry(OnlineManager*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_def_cfa_offset 8\n\tpushl %%ebx\n\t.cfi_def_cfa_offset 12\n\t.cfi_offset 3,-12\n\t"
        "pushl %%ebp\n\t.cfi_def_cfa_offset 16\n\t.cfi_offset 5,-16\n\tpushl %%esi\n\t.cfi_def_cfa_offset 20\n\t.cfi_offset 6,-20\n\t"
        "pushl %%edi\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 7,-24\n\tmovl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 16(%%ebp),%%eax\n\tandl $-16,%%esp\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[body]\n\t"
        "movl %%ebp,%%esp\n\t.cfi_def_cfa 4,24\n\tpopl %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 20\n\tpopl %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 16\n\t"
        "popl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa_offset 12\n\tpopl %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 8\n\tpopl %%ecx\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&OnlineManager::ReleaseIdleCarsBorrowed) : "memory", "cc");
}
} // namespace nfs::net

NFS_BIND_CODE(0x00761240, nfs::net::OnlineManager::ReleaseIdleCarsEntry);
NFS_DIAGNOSTIC_CODE(0x00761240, nfs::net::OnlineManager::ReleaseIdleCarsEntry);
NFS_BIND_CODE(0x007612c0, nfs::net::OnlineManager::CompleteRaceEntry);
NFS_DIAGNOSTIC_CODE(0x007612c0, nfs::net::OnlineManager::CompleteRaceEntry);
