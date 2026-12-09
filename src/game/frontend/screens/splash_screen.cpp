#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/names/shared_message_keys.h"
#include "game/time/published_clock_ticks.h"
#include "game/frontend/garage/car_viewer.h"
#include "game/frontend/legacy/eastereggs.h"
#include "game/world/roads/trackstreamer.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/flow/boot_flow_manager.h"
#include "game/init/build_identity.h"
#include "game/frontend/screens/splashscreen.h"
#include "game/frontend/widescreen.h"
#include "game/input/controller.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/queues/registry.h"
#include "game/runtime/frame_time.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::str {
unsigned Hash(const char*);
int CompareNoCase(const char*, const char*);
}
namespace nfs::message { unsigned* MControlPathfinder__GetKind(unsigned*); }
namespace nfs::frontend {
void* SelectByName(const char*, const void*);
void MarkSubtree(void*);
void ClearSubtree(void*);
void NFS_THISCALL Activate_65c210(void*);
void NFS_THISCALL UnActivate_65c2a0(void*);
void NFS_THISCALL Hermes_Message_Deliver(void*);

namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }

#define SPLASH_PUSH(value) "pushl " value "\n\t.cfi_adjust_cfa_offset 4\n\t"
#define SPLASH_ADD(bytes) "addl $" bytes ", %%esp\n\t.cfi_adjust_cfa_offset -" bytes "\n\t"
#define SPLASH_POP(reg, number) "popl " reg "\n\t.cfi_restore " number "\n\t.cfi_adjust_cfa_offset -4\n\t"

// The intentional full-width startup message retains its held package/engine
// and its two pending Emit words across the hash callback.
__attribute__((naked, noipa)) void EmitWide(SplashScreen*) {
    asm volatile(
        SPLASH_PUSH("%%edi") ".cfi_offset 7,-8\n\t"
        "movl 8(%%esp), %%eax\n\tmovl 0x10(%%eax), %%eax\n\t"
        "movl " NFS_ASM_AT(publishedFrontendController, +0x0, 0x0091cadc) ", %%edi\n\t" // 91cadc
        SPLASH_PUSH("$0") SPLASH_PUSH("%%eax")
        SPLASH_PUSH("$" NFS_ASM_AT(rdata_008A17E0, +0x0, 0x008a17e0)) // 8a17e0
        "call %P[hash]\n\t" SPLASH_ADD("4") SPLASH_PUSH("%%eax")
        "movl %%edi, %%ecx\n\tcall " NFS_ASM_CODE(5336208) "\n\t" // 516c90, ret12
        ".cfi_adjust_cfa_offset -12\n\t" SPLASH_POP("%%edi", "7") "ret"
        : : [hash] "i"(&nfs::str::Hash) : "memory");
}

// 5A30A2..314C: fresh package reads, held flagged widget, and the
// seventeen-word packet ending at TweakHash. Hide13CF446D and StartPrompt
// deliberately preserve the port's startup UI policy.
__attribute__((naked, noipa)) void* ConfigureWidgets(SplashScreen*) {
    asm volatile(
        SPLASH_PUSH("%%esi") ".cfi_offset 6,-8\n\t"
        SPLASH_PUSH("%%edi") ".cfi_offset 7,-12\n\t"
        SPLASH_PUSH("%%ebx") ".cfi_offset 3,-16\n\t"
        "movl 16(%%esp), %%esi\n\tmovl 0x10(%%esi), %%eax\n\t"
        SPLASH_PUSH("$0x534cc377") SPLASH_PUSH("%%eax") "call %P[select]\n\t"
        SPLASH_PUSH("%%eax") "call %P[show]\n\t" SPLASH_ADD("12")
        "call %P[global]\n\ttestl %%eax, %%eax\n\tjnz 1f\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("$0x43d41f73") SPLASH_PUSH("%%eax")
        "call %P[select]\n\t" SPLASH_PUSH("%%eax") "call %P[show]\n\t" SPLASH_ADD("12")
        "1:\n\tmovl 0x10(%%esi), %%eax\n\t"
        SPLASH_PUSH("$0xc6cc55a4") SPLASH_PUSH("%%eax") "call %P[select]\n\t"
        SPLASH_PUSH("%%eax") "call %P[hide]\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("$0x13cf446d") SPLASH_PUSH("%%eax")
        "call %P[select]\n\t" SPLASH_PUSH("%%eax") "call %P[hide]\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("$0x8c0bd743") SPLASH_PUSH("%%eax")
        "call %P[select]\n\t" SPLASH_PUSH("%%eax") "call %P[show]\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("$0x8c0bd743") SPLASH_PUSH("%%eax")
        "call %P[select]\n\tmovl %%eax, %%edi\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("$0x4b98c4b9") SPLASH_PUSH("%%eax")
        "call %P[select]\n\t" SPLASH_PUSH("%%eax") "call %P[show]\n\t"
        "movl 0x10(%%esi), %%ebx\n\t" SPLASH_PUSH("$0xc4df3ff2")
        "call %P[prompt]\n\t" SPLASH_ADD("4")
        SPLASH_PUSH("%%eax") SPLASH_PUSH("$0xc6cc55a4") SPLASH_PUSH("%%ebx")
        "call " NFS_ASM_CODE(5394976) "\n\t" SPLASH_ADD("68") // 525220
        "movl %%edi, %%eax\n\t"
        SPLASH_POP("%%ebx", "3") SPLASH_POP("%%edi", "7") SPLASH_POP("%%esi", "6") "ret"
        : : [select] "i"(&SelectByName), [show] "i"(&MarkSubtree), [hide] "i"(&ClearSubtree),
            [global] "i"(&nfs::game::ReadVideoTimingMode), [prompt] "i"(&nfs::input::controller::StartPrompt)
        : "memory");
}

// Hash argument remains pending through GetKind; load the output before
// cleanup8, retaining unspecified bytes 11..13 of the message record.
__attribute__((naked, noipa)) unsigned EventKind(unsigned*, unsigned*) {
    asm volatile(
        SPLASH_PUSH("%%esi") ".cfi_offset 6,-8\n\t"
        SPLASH_PUSH("%%edi") ".cfi_offset 7,-12\n\t"
        "movl 12(%%esp), %%esi\n\t" SPLASH_PUSH("$" NFS_ASM_AT(eventMessageKey, +0x0, 0x00890fcc)) // 890fcc
        "call %P[hash]\n\tmovl %%eax, %%edi\n\t"
        SPLASH_PUSH("%%esi") "call %P[kind]\n\tmovl (%%esi), %%eax\n\t" SPLASH_ADD("8")
        "movl 16(%%esp), %%edx\n\tmovl %%edi, (%%edx)\n\t"
        SPLASH_POP("%%edi", "7")
        SPLASH_POP("%%esi", "6") "ret"
        : : [hash] "i"(&nfs::HashString), [kind] "i"(&nfs::message::MControlPathfinder__GetKind) : "memory");
}
void PostEvent(unsigned type) {
    unsigned kind;
    unsigned name;
    const unsigned value = EventKind(&kind, &name);
    unsigned char record[0x20];
    Field<unsigned>(record, 0) = value;
    Field<unsigned>(record, 4) = name;
    Field<unsigned>(record, 8) = 0x20;
    Field<unsigned>(record, 0xc) = 0;
    Field<unsigned char>(record, 0x10) = 0;
    Field<unsigned>(record, 0x14) = type;
    Field<unsigned>(record, 0x18) = 0;
    Field<unsigned>(record, 0x1c) = 0;
    Hermes_Message_Deliver(record);
}

// Version(buffer, 20) and the subsequent four format words share cleanup24.
__attribute__((naked, noipa)) void ShowVersion(SplashScreen*, char*) {
    asm volatile(
        SPLASH_PUSH("%%esi") ".cfi_offset 6,-8\n\t"
        SPLASH_PUSH("%%edi") ".cfi_offset 7,-12\n\t"
        "movl 12(%%esp), %%esi\n\tmovl 16(%%esp), %%edi\n\t"
        SPLASH_PUSH("$0x20") SPLASH_PUSH("%%edi") "call %P[version]\n\t"
        "movl 0x10(%%esi), %%eax\n\t" SPLASH_PUSH("%%edi")
        SPLASH_PUSH("$" NFS_ASM_AT(singleStringFormat, +0x0, 0x008941f8)) // 8941f8
        SPLASH_PUSH("$0x69ef31d7") SPLASH_PUSH("%%eax")
        "call " NFS_ASM_CODE(5395152) "\n\t" SPLASH_ADD("24") // 5252d0
        SPLASH_POP("%%edi", "7") SPLASH_POP("%%esi", "6") "ret"
        : : [version] "i"(&nfs::init::BuildIdentity::WriteVersion) : "memory");
}

// Native wrapped32 stores must land in the writable original Notify cell.
// No FSTP32 occurs between FILD, FMUL and FCOMP; TEST/FNSTSW preserve the
// native equal/unordered behavior, including the limit's fresh second read.
constexpr float kAttractDelaySeconds = 30.0f;
__attribute__((naked, noipa)) bool TimingReady(SplashScreen*, volatile unsigned*, unsigned, unsigned) {
    asm volatile(
        "movl 8(%%esp), %%edx\n\tmovl 12(%%esp), %%ecx\n\tmovl %%ecx, %%eax\n\t"
        "subl 16(%%esp), %%eax\n\tmovl %%eax, (%%edx)\n\tfildl (%%edx)\n\t"
        "fmuls " NFS_ASM_AT(sharedQuarterMillisecond, +0x0, 0x00890984) "\n\tfcomps %[attractDelay]\n\t"
        "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tjz 1f\n\t"
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tflds " NFS_ASM_AT(bss_0091CF4C, +0x0, 0x0091cf4c) "\n\t" // 890968,91cf4c
        "fucompp\n\tfnstsw %%ax\n\ttestb $0x44, %%ah\n\tjnp 2f\n\t"
        "movl 4(%%esp), %%eax\n\tsubl 0x34(%%eax), %%ecx\n\tmovl %%ecx, (%%edx)\n\tfildl (%%edx)\n\t"
        "fmuls " NFS_ASM_AT(sharedQuarterMillisecond, +0x0, 0x00890984) "\n\tfcomps " NFS_ASM_AT(bss_0091CF4C, +0x0, 0x0091cf4c) "\n\t"
        "fnstsw %%ax\n\ttestb $0x41, %%ah\n\tjz 1f\n\t"
        "2:\n\txorb %%al, %%al\n\tret\n\t1:\n\tmovb $1, %%al\n\tret"
        : : [attractDelay] "m"(kAttractDelaySeconds) : "memory");
}
void Report(unsigned package, unsigned tag) {
    CodeAt<void(unsigned, const void*, int, unsigned, unsigned, unsigned)>(0x00598a60u)(
        package, reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel)), 1,
        0x417b2601u, 0x1fab5998u, tag);
}
}  // namespace

struct SplashScreen::Lifetime {
    SplashScreen* volatile screen;
    const volatile unsigned* setupCell;
    volatile bool armed = false;
};
struct SplashScreen::Creation {
    const volatile unsigned* setupCell;
    SplashScreen* volatile block = nullptr;
    SplashScreen* result = nullptr;
    volatile bool armed = false;
};
void SplashScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.armed) {
        state.armed = false;
        state.screen->base.Destroy();
    }
}
void SplashScreen::PublishGarageRecord() {
    if (Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) != 0) return;
    unsigned char record[0x310];
    RideInfo::Initialize(reinterpret_cast<RideInfo*>(record), 0xffffffffu, 0, 0, 0);
    void* const state = Global<void*>(NFS_AT(bss_0091CF90));
    const unsigned bits = Field<unsigned>(state, 0x12c);
    void* const owner = Field<void*>(state, 0x10);
    unsigned key;
    if ((bits & ((1u << 2) | (1u << 6) | (1u << 3))) != 0)
        key = Field<unsigned>(state, 0x2c + Field<unsigned>(state, 0x18) * 24u);
    else
        key = Field<unsigned>(owner, 0xa8);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(static_cast<unsigned char*>(owner) + 0x414), key,
        0, record);
    ::nfs::frontend::CarViewer::SetRideInfo(record, 2, 0);
    ::nfs::frontend::CarViewer::ShowCarScreen();
    Global<unsigned char>(NFS_AT(publishedGarageRideFlag)) = 1;
}
void SplashScreen::ConstructStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile SplashScreen*>(screen);
    widescreen::InLoadingScreen = true;
    screen->base.Initialize(reinterpret_cast<void*>(*state.setupCell));
    fields->base.table = NFS_AT(rdata_008A0F4C, 0xc);
    fields->canContinue = 0;
    fields->initialTime = 0;
    state.armed = true;
    fields->attractBaseline = 0;
    EmitWide(screen);
    void* const flagged = ConfigureWidgets(screen);
    if (flagged != nullptr) {
        const unsigned flags = Field<unsigned>(flagged, 0x1c);
        if ((flags & 0x10000000u) != 0)
            Field<unsigned>(flagged, 0x1c) = flags & 0xefffffffu;
        Field<unsigned>(flagged, 0x1c) |= 0x400000u;
    }
    fields->attractBaseline = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    fields->initialTime = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    PostEvent(0x10);
    Activate_65c210(CurrentEasterEggs());
    PublishGarageRecord();
    char version[0x20];
    ShowVersion(screen, version);
    state.armed = false;
}
SplashScreen* SplashScreen::InitializeArguments(SplashScreen* screen, const volatile unsigned* setupCell) {
    Lifetime state{screen, setupCell};
    platform::RunWithRuntimeCleanup(ConstructStorage, ReleaseBase, &state);
    return state.screen;
}
SplashScreen* NFS_THISCALL SplashScreen::Initialize(void*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SPLASH_PUSH("%%eax") SPLASH_PUSH("%%ecx")
        "call %P[entry]\n\t" SPLASH_ADD("8") "ret $4"
        : : [entry] "i"(&InitializeArguments) : "memory");
}
void SplashScreen::DestroyStorage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    widescreen::InLoadingScreen = false;
    static_cast<volatile SplashScreen*>(screen)->base.table = NFS_AT(rdata_008A0F4C, 0xc);
    state.armed = true;
    UnActivate_65c2a0(CurrentEasterEggs());
    PostEvent(9);
    state.armed = false;
    screen->base.Destroy();
}
void NFS_THISCALL SplashScreen::Destroy(SplashScreen* screen) {
    Lifetime state{screen, nullptr};
    platform::RunWithRuntimeCleanup(DestroyStorage, ReleaseBase, &state);
}
int NFS_THISCALL SplashScreen::SelectResponse(SplashScreen* screen, int, int response) {
    return static_cast<volatile SplashScreen*>(screen)->canContinue ? response : -1;
}

int* SplashScreen::LastEventArguments(SplashScreen* screen, const volatile unsigned* outputCell) {
    SplashScreen* volatile heldScreen = screen;
    int best = 0;
    const volatile auto& registry = message::ActionQueueRegistry::Current();
    unsigned count = registry.count;
    auto** base = registry.entries;
    for (unsigned index = 0; index < count; ++index) {
        auto* const queue = static_cast<message::ActionQueue* volatile*>(base)[index];
        if (queue->ActiveDevice() != 0 && queue->IsEnabled() &&
            nfs::str::CompareNoCase(
                static_cast<const char*>(Field<const void*>(queue, 0x278)),
                Text(NFS_AT(rdata_0089B370))) == 0) {
            if (best == 0 || best == 0x7fffffff || Field<int>(queue, 0x284) > best)
                best = Field<int>(queue, 0x284);
        }
        base = registry.entries;
        count = registry.count;
    }
    const int own = static_cast<int>(static_cast<volatile SplashScreen*>(heldScreen)->attractBaseline);
    const int result = own > best ? own : best;
    auto* const output = reinterpret_cast<int*>(*outputCell);
    *output = result;
    return output;
}
int* NFS_THISCALL SplashScreen::CalculateLastJoyEventTime(SplashScreen*, int*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SPLASH_PUSH("%%eax") SPLASH_PUSH("%%ecx")
        "call %P[entry]\n\t" SPLASH_ADD("8") "ret $4"
        : : [entry] "i"(&LastEventArguments) : "memory");
}
void SplashScreen::NotifyArguments(SplashScreen* screen, volatile unsigned* messageCell) {
    SplashScreen* volatile heldScreen = screen;
    const unsigned message = *messageCell;
    switch (message) {
        case 0x35f8620bu:
            static_cast<volatile SplashScreen*>(heldScreen)->canContinue = 1;
            break;
        case 0x98257537u:
            Report(Field<unsigned>(heldScreen, 0x10), 0x53f13fd1u);
            break;
        case 0x6521e5c2u:
            Report(Field<unsigned>(heldScreen, 0x10), 0x6521e5c2u);
            break;
        case 0xa6813b08u:
            Report(Field<unsigned>(heldScreen, 0x10), 0xa1161aafu);
            break;
        case 0x406415e3u:
        case 0xb5af2461u:
            if (static_cast<volatile SplashScreen*>(heldScreen)->canContinue != 0)
                BootFlowManager::StepBack(
                    Global<BootFlowManager*>(NFS_AT(bss_0091CF48)), 0xff);
            break;
        case 0xc98356bau: {
            unsigned scratch;
            const auto* const sample = CalculateLastJoyEventTime(heldScreen, reinterpret_cast<int*>(&scratch));
            const unsigned now = Global<unsigned>(NFS_AT(publishedWallClockTicks));
            const unsigned stamp = *reinterpret_cast<const volatile unsigned*>(sample);
            const bool ready = TimingReady(heldScreen, messageCell, now, stamp);
            if (Global<unsigned char>(NFS_ADDR(::nfs::world::TrackStreamer::Current().field_b1)) != 0) break;
            if (!ready) break;
            if (static_cast<unsigned char>(BootFlowManager::StartAttract(
                    Global<BootFlowManager*>(NFS_AT(bss_0091CF48)))) == 0)
                static_cast<volatile SplashScreen*>(heldScreen)->attractBaseline = 0x7fffffffu;
            break;
        }
        default: break;
    }
}
void NFS_THISCALL SplashScreen::Notify(SplashScreen*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SPLASH_PUSH("%%eax") SPLASH_PUSH("%%ecx")
        "call %P[entry]\n\t" SPLASH_ADD("8") "ret $16"
        : : [entry] "i"(&NotifyArguments) : "memory");
}
void SplashScreen::ReleaseCreation(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SplashScreen::CreateStorage(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    state.block = static_cast<SplashScreen*>(::nfs::memory::runtime::Allocate(0x38));
    auto* const block = state.block;
    state.armed = true;
    if (block != nullptr)
        state.result = Initialize(block, reinterpret_cast<void*>(*state.setupCell));
    state.armed = false;
}
SplashScreen* SplashScreen::CreateArguments(const volatile unsigned* setupCell) {
    Creation state{setupCell};
    platform::RunWithRuntimeCleanup(CreateStorage, ReleaseCreation, &state);
    return state.result;
}
SplashScreen* SplashScreen::Create(void*) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SPLASH_PUSH("%%eax")
        "call %P[entry]\n\t" SPLASH_ADD("4") "ret"
        : : [entry] "i"(&CreateArguments) : "memory");
}
SplashScreen* SplashScreen::DeleteArguments(SplashScreen* screen, const volatile unsigned char* flagsCell) {
    SplashScreen* volatile heldScreen = screen;
    Destroy(heldScreen);
    if ((*flagsCell & 1) != 0) CodeAt<void(void*)>(0x00652b00u)(heldScreen);
    return heldScreen;
}
SplashScreen* NFS_THISCALL SplashScreen::Delete(SplashScreen*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\t" SPLASH_PUSH("%%eax") SPLASH_PUSH("%%ecx")
        "call %P[entry]\n\t" SPLASH_ADD("8") "ret $4"
        : : [entry] "i"(&DeleteArguments) : "memory");
}

#undef SPLASH_POP
#undef SPLASH_ADD
#undef SPLASH_PUSH

__attribute__((naked, noipa)) void* NFS_THISCALL ConstructScreen_5a3030(void*, unsigned) {
    asm volatile("jmp %P0" : : "i"(&SplashScreen::Initialize) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL Destroy_57dc30(void*) {
    asm volatile("jmp %P0" : : "i"(&SplashScreen::Destroy) : "memory");
}
__attribute__((naked, noipa)) void NFS_THISCALL SplashScreen_NotificationMessage(void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" : : "i"(&SplashScreen::Notify) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL SelectOrFail_57dce0(void*, int, int) {
    asm volatile("jmp %P0" : : "i"(&SplashScreen::SelectResponse) : "memory");
}
__attribute__((naked, noipa)) int* NFS_THISCALL SplashScreen_CalculateLastJoyEventTime(void*, int*) {
    asm volatile("jmp %P0" : : "i"(&SplashScreen::CalculateLastJoyEventTime) : "memory");
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x005a3030, nfs::frontend::ConstructScreen_5a3030);
NFS_DIAGNOSTIC_CODE(0x005a3030, nfs::frontend::ConstructScreen_5a3030);
NFS_BIND_CODE(0x0057dc30, nfs::frontend::Destroy_57dc30);
NFS_DIAGNOSTIC_CODE(0x0057dc30, nfs::frontend::Destroy_57dc30);
NFS_BIND_CODE(0x005a32a0, nfs::frontend::SplashScreen_NotificationMessage);
NFS_DIAGNOSTIC_CODE(0x005a32a0, nfs::frontend::SplashScreen_NotificationMessage);
NFS_BIND_CODE(0x0057dce0, nfs::frontend::SelectOrFail_57dce0);
NFS_DIAGNOSTIC_CODE(0x0057dce0, nfs::frontend::SelectOrFail_57dce0);
NFS_BIND_CODE(0x0057dd00, nfs::frontend::SplashScreen_CalculateLastJoyEventTime);
NFS_DIAGNOSTIC_CODE(0x0057dd00, nfs::frontend::SplashScreen_CalculateLastJoyEventTime);
NFS_BIND_CODE(0x0058ec80, nfs::frontend::SplashScreen::Delete);
NFS_DIAGNOSTIC_CODE(0x0058ec80, nfs::frontend::SplashScreen::Delete);
NFS_BIND_CODE(0x005a4710, nfs::frontend::SplashScreen::Create);
NFS_DIAGNOSTIC_CODE(0x005a4710, nfs::frontend::SplashScreen::Create);
