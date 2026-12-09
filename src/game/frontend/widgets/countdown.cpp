#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/widgets/countdown.h"
#include "game/anim/world_scene/animated_prop_names.h"
#include "game/string/small_decimal_text.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "core/hook.h"
#include "game/frontend/widgets/festring.h"
#include "game/sim/clock.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Existing provider seams; their algorithms and lifetime remain unchanged.
namespace nfs::audio {
void NFS_THISCALL Start321Countdown_4b8bf0(void*);
}
namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }
namespace nfs::message {
void* NFS_THISCALL InitId_567970(void*);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}
namespace nfs::anim {
void* NFS_THISCALL Construct_623900(void*, const char*, unsigned, int, int);
}
namespace nfs::memory {
void* BumpAllocate(unsigned);
void* AccountForBlock(void*);
}

namespace nfs::frontend {
void SelectEntryByKey(void*, const void*, char);
void PublishField_515c00(void*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
typedef unsigned Word __attribute__((may_alias));
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const float& Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
int Timer() { return *reinterpret_cast<volatile int*>(NFS_AT(publishedWorldClockTicks)); }
void Sound(unsigned char enabled, unsigned name) {
    audio::SoundChannelFlags::Apply(enabled, 8, reinterpret_cast<void*>(name));
}
void Script(void* object, unsigned hash) {
    SelectEntryByKey(object, reinterpret_cast<const void*>(hash), 1);
}
// Native comparisons test C0 only. Unordered values fail the threshold too.
bool Reached(const Word& elapsed, const float& bound) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(elapsed), "m"(bound) : "st", "memory");
    return (status & 0x100u) == 0;
}
bool TimerReached(int delta, const float& bound) {
    unsigned short status;
    const float& scale = Constant(NFS_AT(sharedQuarterMillisecond));
    asm volatile("fildl %1\n\tfmuls %2\n\tfcomps %3\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(delta), "m"(scale), "m"(bound)
                 : "st", "memory");
    return (status & 0x100u) == 0;
}
int Difference(int now, int then) {
    return static_cast<int>(static_cast<unsigned>(now) - static_cast<unsigned>(then));
}
}

void Countdown::Start() {
    static_cast<volatile Countdown*>(this)->step = 4;
    Sound(1, NFS_AT(rdata_008A0500));
}

bool Countdown::IsActive() const { return static_cast<const volatile Countdown*>(this)->step > 0; }

long double Countdown::RemainingValue() const {
    const int count = static_cast<const volatile Countdown*>(this)->step;
    if (count == 4) return Constant(NFS_AT(sharedFloat3));
    if (count <= 0) return Constant(NFS_AT(sharedFloatZero));
    long double reply;
    int elapsed;
    const float& scale = Constant(NFS_AT(sharedQuarterMillisecond));
    const volatile int& timer = *reinterpret_cast<volatile int*>(NFS_AT(publishedWorldClockTicks));
    const volatile int& start = static_cast<const volatile Countdown*>(this)->startTick;
    // Keep count in ST1 while the fresh clock word is subtracted/wrapped.
    asm volatile("fildl %[count]\n\tmovl %[timer], %%eax\n\t"
                 "subl %[start], %%eax\n\tmovl %%eax, %[elapsed]\n\t"
                 "fildl %[elapsed]\n\tfmuls %[scale]\n\t.byte 0xde, 0xe9"
                 : "=t"(reply), [elapsed] "=m"(elapsed)
                 : [count] "m"(count), [timer] "m"(timer), [start] "m"(start),
                   [scale] "m"(scale) : "eax", "st(1)", "cc", "memory");
    return reply;
}

bool Countdown::HasArt() const {
    return static_cast<const volatile Countdown*>(this)->artGroup != nullptr &&
           static_cast<const volatile Countdown*>(this)->digitText != nullptr &&
           static_cast<const volatile Countdown*>(this)->shadowText != nullptr;
}

void Countdown::Hide() { Script(static_cast<volatile Countdown*>(this)->artGroup, 0x16a259u); }

void Countdown::ShowGo() {
    Script(static_cast<volatile Countdown*>(this)->artGroup, 0x535u);
    PublishField_515c00(static_cast<volatile Countdown*>(this)->digitText, 0x61223ab5u);
    PublishField_515c00(static_cast<volatile Countdown*>(this)->shadowText, 0x61223ab5u);
    unsigned words[4]; // Constructor initializes only its own observed prefix.
    void* const built = message::InitId_567970(words);
    message::Post_654af0(built, 0x20d60dbfu);
}

void Countdown::ShowDigit(unsigned script, const char* text) {
    Script(static_cast<volatile Countdown*>(this)->artGroup, script);
    FEString::Format(static_cast<volatile Countdown*>(this)->digitText, text);
    FEString::Format(static_cast<volatile Countdown*>(this)->shadowText, text);
}

void Countdown::UpdateSimulationTime() {
    const long double time = sim::SimulationClock::ElapsedSeconds();
    Word elapsed;
    int step;
    const float& origin = NFS_OBJ(onlineManagerStorage, .field_34[2]);
    // Native captures the held step before publishing elapsed as F32.
    asm volatile("fsubs %[origin]\n\tmovl 0x44(%[self]), %[step]\n\t"
                 "fstps %[elapsed]"
                 : [step] "=&r"(step), [elapsed] "=m"(elapsed)
                 : "t"(time), [origin] "m"(origin), [self] "r"(this)
                 : "st", "memory");
    if (step > -1 && Reached(elapsed, Constant(NFS_AT(earlySharedFloatNine)))) {
        Hide();
        static_cast<volatile Countdown*>(this)->step = -1;
    } else if (step > 0 && Reached(elapsed, Constant(NFS_AT(sharedFloat3)))) {
        ShowGo();
        Sound(0, NFS_AT(rdata_00898DB0));
        static_cast<volatile Countdown*>(this)->step = 0;
    } else if (step > 1 && Reached(elapsed, Constant(NFS_AT(earlySharedFloatTwo)))) {
        ShowDigit(0xce01u, str::kSmallDecimalText->one);
        static_cast<volatile Countdown*>(this)->step = 1;
    } else if (step > 2 && Reached(elapsed, Constant(NFS_AT(sharedUnitAndBaseInterface)))) {
        ShowDigit(0xe479u, str::kSmallDecimalText->two);
        static_cast<volatile Countdown*>(this)->step = 2;
    } else if (step > 3 && Reached(elapsed, Constant(NFS_AT(sharedFloatZero)))) {
        ShowDigit(0x03c3c2f7u, str::kSmallDecimalText->three);
        audio::Start321Countdown_4b8bf0(NFS_OBJ(bss_00911FA8, .field_00));
        static_cast<volatile Countdown*>(this)->step = 3;
    }
}

struct Countdown::TollArm {
    const char* name;
    int raised;
    void* volatile block;
    volatile bool armed;
};

void Countdown::ConstructTollArm(void* payload) {
    auto& work = *static_cast<TollArm*>(payload);
    work.block = memory::BumpAllocate(0x18);
    work.armed = true;
    if (work.block != nullptr)
        anim::Construct_623900(work.block, work.name, 0, work.raised, 0);
    work.armed = false;
}

void Countdown::ReleaseTollArm(void* payload) {
    auto& work = *static_cast<TollArm*>(payload);
    if (!work.armed) return;
    work.armed = false;
    // All eight native actions have this same physical (block,0x18) packet.
    // AccountForBlock keeps its accepted one-formal C++ contract unchanged.
    void* const block = work.block;
    volatile unsigned frameAnchor = 0;
    asm volatile("" : : "m"(frameAnchor) : "memory");
    asm volatile("pushl $0x18\n\tpushl %%esi\n\tcall %P[account]\n\taddl $8, %%esp"
                 : : "S"(block), [account] "i"(&memory::AccountForBlock)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void Countdown::SetTollArms(int raised) {
    for (const char* name : anim::TollboothArmsInAnimationOrder()) {
        TollArm work{name, raised, nullptr, false};
        platform::RunWithRuntimeCleanup(ConstructTollArm, ReleaseTollArm, &work);
    }
}

void Countdown::StepDown(int step) {
    const int next = static_cast<int>(static_cast<unsigned>(step) - 1u);
    static_cast<volatile Countdown*>(this)->step = next;
    if (next == -1) {
        Hide();
        static_cast<volatile Countdown*>(this)->startTick = 0;
        return;
    }
    if (next == 0) {
        ShowGo();
        static_cast<volatile Countdown*>(this)->startTick = Timer();
        SetTollArms(0);
        Sound(0, NFS_AT(rdata_00898DB0));
        return;
    }
    if (next == 3) {
        Script(static_cast<volatile Countdown*>(this)->artGroup, 0x03c3c2f7u);
        SetTollArms(1);
        audio::Start321Countdown_4b8bf0(NFS_OBJ(bss_00911FA8, .field_00));
    } else if (next == 2) {
        Script(static_cast<volatile Countdown*>(this)->artGroup, 0xe479u);
    } else if (next == 1) {
        Script(static_cast<volatile Countdown*>(this)->artGroup, 0xce01u);
    }
    int value = static_cast<volatile Countdown*>(this)->step;
    void* object = static_cast<volatile Countdown*>(this)->digitText;
    FEString::Format(object, Text(NFS_AT(rdata_0089D748, 0x1c)), value);
    value = static_cast<volatile Countdown*>(this)->step;
    object = static_cast<volatile Countdown*>(this)->shadowText;
    FEString::Format(object, Text(NFS_AT(rdata_0089D748, 0x1c)), value);
    static_cast<volatile Countdown*>(this)->startTick = Timer();
}

void Countdown::UpdateWallTime() {
    const int now = Timer();
    if (now == 0 || now == 0x7fffffff) {
        Hide();
        static_cast<volatile Countdown*>(this)->startTick = 0;
        return;
    }
    const int step = static_cast<volatile Countdown*>(this)->step;
    if (step != 4) {
        bool due = step > 0 && TimerReached(
            Difference(now, static_cast<volatile Countdown*>(this)->startTick), Constant(NFS_AT(sharedUnitAndBaseInterface)));
        if (!due) {
            if (step != 0) return;
            if (!TimerReached(Difference(now, static_cast<volatile Countdown*>(this)->startTick),
                              Constant(NFS_AT(rdata_0089F274)))) return;
        }
    }
    StepDown(step);
}

void Countdown::Update() {
    if (!HasArt()) return;
    const unsigned char running = static_cast<unsigned char>(race::Pending_735620(
        reinterpret_cast<void*>(NFS_AT(onlineManagerStorage))));
    if (running != 0) UpdateSimulationTime();
    else UpdateWallTime();
}
} // namespace nfs::frontend

namespace nfs::frontend {
void __attribute__((noipa, force_align_arg_pointer)) Countdown::UpdateBody(Countdown* self) {
    self->Update();
}
void __attribute__((noipa, force_align_arg_pointer)) Countdown::StartBody(Countdown* self) {
    self->Start();
}
unsigned __attribute__((noipa, force_align_arg_pointer)) Countdown::ActiveBody(Countdown* self) {
    const int step = static_cast<const volatile Countdown*>(self)->step;
    // Native MOV/SETG changes AL while retaining the held step's upper bytes.
    return (static_cast<unsigned>(step) & 0xffffff00u) | static_cast<unsigned>(step > 0);
}
long double __attribute__((noipa, force_align_arg_pointer)) Countdown::ValueBody(Countdown* self) {
    return self->RemainingValue();
}

// The unused original S4 remains untouched and is consumed only by RET4.
void NFS_THISCALL __attribute__((naked, noipa)) Countdown::UpdateStorage(Countdown*, unsigned) {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
                 : : "i"(&Countdown::UpdateBody) : "memory");
}
void NFS_THISCALL __attribute__((naked, noipa)) Countdown::StartStorage(void*) {
    asm volatile("leal -48(%%ecx), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Countdown::StartBody) : "eax", "memory");
}
unsigned char NFS_THISCALL __attribute__((naked, noipa)) Countdown::ActiveStorage(void*) {
    asm volatile("leal -48(%%ecx), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Countdown::ActiveBody) : "eax", "memory");
}
// Pass the worker's wide ST0 directly through the native float profile.
float NFS_THISCALL __attribute__((naked, noipa)) Countdown::ValueStorage(void*) {
    asm volatile("leal -48(%%ecx), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : "i"(&Countdown::ValueBody) : "eax", "memory");
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005679b0, nfs::frontend::Countdown::UpdateStorage);
NFS_DIAGNOSTIC_CODE(0x005679b0, nfs::frontend::Countdown::UpdateStorage);
NFS_BIND_CODE(0x00567f10, nfs::frontend::Countdown::StartStorage);
NFS_DIAGNOSTIC_CODE(0x00567f10, nfs::frontend::Countdown::StartStorage);
NFS_BIND_CODE(0x00567f30, nfs::frontend::Countdown::ActiveStorage);
NFS_DIAGNOSTIC_CODE(0x00567f30, nfs::frontend::Countdown::ActiveStorage);
NFS_BIND_CODE(0x00567f40, nfs::frontend::Countdown::ValueStorage);
NFS_DIAGNOSTIC_CODE(0x00567f40, nfs::frontend::Countdown::ValueStorage);
