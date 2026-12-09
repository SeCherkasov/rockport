#include "game/anim/directory/control_scenarios.h"
#include "core/original_data/location.h"
#include "game/runtime/original_data/objects.h"
#include "game/anim/controllers/world_controller.h"
#include "game/anim/world_scene/entity_tree.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/anim/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
// The existing controller entry has a void source signature. Only this narrow
// physical call captures its incidental EAX; no unsigned provider ABI is inferred.
void NFS_THISCALL SeekTo_44bab0(void*, float);

namespace {
template<auto HashLocation>
volatile unsigned& WorldAnimationMessageHash() {
    return *reinterpret_cast<volatile unsigned*>(HashLocation.Address());
}

template<auto HashLocation, auto NameLocation>
unsigned InitializeWorldAnimationMessageHash() {
    const unsigned key = str::Hash(reinterpret_cast<const char*>(NameLocation.Address()));
    WorldAnimationMessageHash<HashLocation>() = key;
    return key;
}

unsigned GenericControlMessageHash() {
    return WorldAnimationMessageHash<NFS_COPY_LOCATION(data_0090DAF8)>();
}

typedef unsigned AliasedWord __attribute__((may_alias));
struct __attribute__((may_alias)) ControlledAnimation {
    void* volatile table;
    unsigned char unknown04[0x10];
    CWorldAnimCtrl* volatile controller;
};
static_assert(offsetof(ControlledAnimation, controller) == 0x14);
static_assert(offsetof(WorldSceneEntityLink, entity) == 8);

bool BelowEpsilon(unsigned status) {
    // Native TEST AH,05 / JNP: unordered and equality both fail.
    return ((status >> 8) ^ (status >> 10)) & 1u;
}

unsigned CompareScale(unsigned reply, const float* message,
                      volatile unsigned char& flag) {
    const auto& epsilon = *reinterpret_cast<const volatile double*>(NFS_AT(rdata_008938E0));
    asm volatile("flds 4(%[message]); movb $1,%[flag]; fabs; "
                 "fcompl %[epsilon]; fnstsw %%ax"
                 : "+a"(reply), [flag] "+m"(flag)
                 : [message] "r"(message), [epsilon] "m"(epsilon)
                 : "st", "memory");
    return reply;
}
unsigned CompareEnd(unsigned reply, const float* message) {
    const auto& one = *reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface));
    const auto& epsilon = *reinterpret_cast<const volatile double*>(NFS_AT(rdata_008938E0));
    asm volatile("flds (%[message]); fsubs %[one]; fabs; "
                 "fcompl %[epsilon]; fnstsw %%ax"
                 : "+a"(reply)
                 : [message] "r"(message), [one] "m"(one), [epsilon] "m"(epsilon)
                 : "st", "memory");
    return reply;
}
unsigned CompareStart(unsigned reply, const float* message, volatile unsigned& mode) {
    const auto& epsilon = *reinterpret_cast<const volatile double*>(NFS_AT(rdata_008938E0));
    asm volatile("flds (%[message]); movl $0,%[mode]; fabs; "
                 "fcompl %[epsilon]; fnstsw %%ax"
                 : "+a"(reply), [mode] "=m"(mode)
                 : [message] "r"(message), [epsilon] "m"(epsilon)
                 : "st", "memory");
    return reply;
}
unsigned Seek(CWorldAnimCtrl* controller, const float* message, unsigned reply) {
    // Round directly into the pending native argument, after its reservation.
    asm volatile("flds 0x60(%%ecx); push %%ecx; fmuls (%[message]); "
                 "fstps (%%esp); xor %%edx,%%edx; call %P[seek]"
                 : "+a"(reply), "+c"(controller)
                 : [message] "r"(message), [seek] "i"(&SeekTo_44bab0)
                 : "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
unsigned Run(CWorldAnimCtrl* controller, const unsigned& capturedScale) {
    unsigned reply;
    // Keep the division wide until the final publication, with native intervening
    // state writes and their order. The scale is the pre-callback raw snapshot.
    asm volatile("flds 0x60(%[controller]); mov 0x34(%[controller]),%%eax; "
                 "fdivs %[scale]; and $0xfffffe7f,%%eax; "
                 "movl $0x3f800000,0x5c(%[controller]); "
                 "mov %%eax,0x34(%[controller]); movl $1,0x10(%[controller]); "
                 "fstps 0x40(%[controller])"
                 : "=&a"(reply)
                 : [controller] "r"(controller), [scale] "m"(capturedScale)
                 : "cc", "memory", "st");
    return reply;
}
}  // namespace

unsigned GenericNISControlScenario::HandleEvent(void* members, unsigned event,
                                                const float* message) {
    volatile unsigned words[3] = {reinterpret_cast<unsigned>(members), event,
                                 reinterpret_cast<unsigned>(message)};
    return HandleEventBorrowed(words);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned GenericNISControlScenario::HandleEventBorrowed(volatile unsigned* words) {
    unsigned reply = words[1];
    if (reply != GenericControlMessageHash())
        return reply;

    const auto* const message = reinterpret_cast<const float*>(words[2]);
    auto& flag = *reinterpret_cast<volatile unsigned char*>(&words[1]);
    reply = CompareScale(reply, message, flag);
    if (!BelowEpsilon(reply)) flag = 0;
    reply = CompareEnd(reply, message);
    if (BelowEpsilon(reply)) words[2] = 1;
    else {
        reply = CompareStart(reply, message, words[2]);
        if (!BelowEpsilon(reply)) words[2] = ~0u;
    }
    const unsigned capturedScale = *reinterpret_cast<const volatile AliasedWord*>(message + 1);
    auto* const head = reinterpret_cast<WorldSceneLink*>(words[0] + 0x14u);
    WorldSceneLink* link = head->next;
    while (link != head) {
        auto* const entity = static_cast<ControlledAnimation*>(
            reinterpret_cast<WorldSceneEntityLink*>(link)->entity);
        using ReadId = unsigned NFS_THISCALL(void*);
        void* const table = entity->table;
        auto* const readId = *reinterpret_cast<ReadId* volatile*>(
            static_cast<unsigned char*>(table) + 0xcu);
        reply = readId(entity);
        if (*reinterpret_cast<const volatile AliasedWord*>(message + 2) == reply) {
            CWorldAnimCtrl* const controller = entity->controller;
            if (controller != nullptr) {
                reply = (reply & 0xffffff00u) | flag;
                if ((reply & 0xffu) != 0) {
                    reply = words[2];
                    if (reply == 1) {
                        reply = controller->lengthWord;
                        controller->cursorWord = reply;
                        controller->playbackState = 2;
                        controller->directionState = 1;
                    } else if (reply == 0) {
                        controller->cursorWord = 0;
                        controller->playbackState = 2;
                        controller->directionState = 0;
                    } else reply = Seek(controller, message, reply);
                } else reply = Run(controller, capturedScale);
            }
        }
        link = link->next;
    }
    return reply;
}

__attribute__((naked, noipa))
unsigned NFS_THISCALL GenericNISControlScenario::HandleEventEntry(
    GenericNISControlScenario*, void*, unsigned, const float*) {
    asm volatile("push %%ecx; lea 8(%%esp),%%eax; push %%eax; "
                 "call %P0; add $4,%%esp; pop %%ecx; ret $12"
                 : : "i"(&GenericNISControlScenario::HandleEventBorrowed) : "memory");
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044d320, nfs::anim::GenericNISControlScenario::HandleEventEntry);
NFS_DIAGNOSTIC_CODE(0x0044d320, nfs::anim::GenericNISControlScenario::HandleEventEntry);

// WAM_START_TRIGGER
NFS_BIND_CODE(0x00884940, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB1C), NFS_COPY_LOCATION(rdata_00893B64)>);
NFS_DIAGNOSTIC_CODE(0x00884940, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB1C), NFS_COPY_LOCATION(rdata_00893B64)>);
// WAM_STOP_TRIGGER
NFS_BIND_CODE(0x00884960, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DADC), NFS_COPY_LOCATION(rdata_00893B78)>);
NFS_DIAGNOSTIC_CODE(0x00884960, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DADC), NFS_COPY_LOCATION(rdata_00893B78)>);
// WAM_FIRST_FRAME
NFS_BIND_CODE(0x00884980, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB0C), NFS_COPY_LOCATION(rdata_00893B8C)>);
NFS_DIAGNOSTIC_CODE(0x00884980, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB0C), NFS_COPY_LOCATION(rdata_00893B8C)>);
// WAM_LAST_FRAME
NFS_BIND_CODE(0x008849a0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAFC), NFS_COPY_LOCATION(rdata_00893B9C)>);
NFS_DIAGNOSTIC_CODE(0x008849a0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAFC), NFS_COPY_LOCATION(rdata_00893B9C)>);
// WAM_SOUND_TRIGGER_START
NFS_BIND_CODE(0x008849c0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB2C), NFS_COPY_LOCATION(rdata_00893BAC)>);
NFS_DIAGNOSTIC_CODE(0x008849c0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB2C), NFS_COPY_LOCATION(rdata_00893BAC)>);
// WAM_SOUND_TRIGGER_STOP
NFS_BIND_CODE(0x008849e0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAEC), NFS_COPY_LOCATION(rdata_00893BC4)>);
NFS_DIAGNOSTIC_CODE(0x008849e0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAEC), NFS_COPY_LOCATION(rdata_00893BC4)>);
// WAM_NIS_GENERIC_CONTROL_MSG
NFS_BIND_CODE(0x00884a00, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAF8), NFS_COPY_LOCATION(rdata_00893BDC)>);
NFS_DIAGNOSTIC_CODE(0x00884a00, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DAF8), NFS_COPY_LOCATION(rdata_00893BDC)>);
// WAM_FWD_REV_TRACK_CONTROL_MSG
NFS_BIND_CODE(0x00884a20, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB18), NFS_COPY_LOCATION(rdata_00893BF8)>);
NFS_DIAGNOSTIC_CODE(0x00884a20, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(data_0090DB18), NFS_COPY_LOCATION(rdata_00893BF8)>);
// WAM_START_TRIGGER
NFS_BIND_CODE(0x00886470, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D900), NFS_COPY_LOCATION(rdata_00893B64)>);
NFS_DIAGNOSTIC_CODE(0x00886470, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D900), NFS_COPY_LOCATION(rdata_00893B64)>);
// WAM_STOP_TRIGGER
NFS_BIND_CODE(0x00886490, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8C8), NFS_COPY_LOCATION(rdata_00893B78)>);
NFS_DIAGNOSTIC_CODE(0x00886490, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8C8), NFS_COPY_LOCATION(rdata_00893B78)>);
// WAM_FIRST_FRAME
NFS_BIND_CODE(0x008864b0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8CC), NFS_COPY_LOCATION(rdata_00893B8C)>);
NFS_DIAGNOSTIC_CODE(0x008864b0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8CC), NFS_COPY_LOCATION(rdata_00893B8C)>);
// WAM_LAST_FRAME
NFS_BIND_CODE(0x008864d0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8E8), NFS_COPY_LOCATION(rdata_00893B9C)>);
NFS_DIAGNOSTIC_CODE(0x008864d0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8E8), NFS_COPY_LOCATION(rdata_00893B9C)>);
// WAM_SOUND_TRIGGER_START
NFS_BIND_CODE(0x008864f0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D910), NFS_COPY_LOCATION(rdata_00893BAC)>);
NFS_DIAGNOSTIC_CODE(0x008864f0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D910), NFS_COPY_LOCATION(rdata_00893BAC)>);
// WAM_SOUND_TRIGGER_STOP
NFS_BIND_CODE(0x00886510, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8D4), NFS_COPY_LOCATION(rdata_00893BC4)>);
NFS_DIAGNOSTIC_CODE(0x00886510, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D8D4), NFS_COPY_LOCATION(rdata_00893BC4)>);
// WAM_NIS_GENERIC_CONTROL_MSG
NFS_BIND_CODE(0x00886530, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D924), NFS_COPY_LOCATION(rdata_00893BDC)>);
NFS_DIAGNOSTIC_CODE(0x00886530, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D924), NFS_COPY_LOCATION(rdata_00893BDC)>);
// WAM_FWD_REV_TRACK_CONTROL_MSG
NFS_BIND_CODE(0x00886550, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D494), NFS_COPY_LOCATION(rdata_00893BF8)>);
NFS_DIAGNOSTIC_CODE(0x00886550, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0091D494), NFS_COPY_LOCATION(rdata_00893BF8)>);
// WAM_START_TRIGGER
NFS_BIND_CODE(0x00886840, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920438), NFS_COPY_LOCATION(rdata_00893B64)>);
NFS_DIAGNOSTIC_CODE(0x00886840, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920438), NFS_COPY_LOCATION(rdata_00893B64)>);
// WAM_STOP_TRIGGER
NFS_BIND_CODE(0x00886860, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_009203FC), NFS_COPY_LOCATION(rdata_00893B78)>);
NFS_DIAGNOSTIC_CODE(0x00886860, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_009203FC), NFS_COPY_LOCATION(rdata_00893B78)>);
// WAM_FIRST_FRAME
NFS_BIND_CODE(0x00886880, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0092042C), NFS_COPY_LOCATION(rdata_00893B8C)>);
NFS_DIAGNOSTIC_CODE(0x00886880, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_0092042C), NFS_COPY_LOCATION(rdata_00893B8C)>);
// WAM_LAST_FRAME
NFS_BIND_CODE(0x008868a0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920408), NFS_COPY_LOCATION(rdata_00893B9C)>);
NFS_DIAGNOSTIC_CODE(0x008868a0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920408), NFS_COPY_LOCATION(rdata_00893B9C)>);
// WAM_SOUND_TRIGGER_START
NFS_BIND_CODE(0x008868c0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920454), NFS_COPY_LOCATION(rdata_00893BAC)>);
NFS_DIAGNOSTIC_CODE(0x008868c0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920454), NFS_COPY_LOCATION(rdata_00893BAC)>);
// WAM_SOUND_TRIGGER_STOP
NFS_BIND_CODE(0x008868e0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920400), NFS_COPY_LOCATION(rdata_00893BC4)>);
NFS_DIAGNOSTIC_CODE(0x008868e0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920400), NFS_COPY_LOCATION(rdata_00893BC4)>);
// WAM_NIS_GENERIC_CONTROL_MSG
NFS_BIND_CODE(0x00886900, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920404), NFS_COPY_LOCATION(rdata_00893BDC)>);
NFS_DIAGNOSTIC_CODE(0x00886900, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920404), NFS_COPY_LOCATION(rdata_00893BDC)>);
// WAM_FWD_REV_TRACK_CONTROL_MSG
NFS_BIND_CODE(0x00886920, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920434), NFS_COPY_LOCATION(rdata_00893BF8)>);
NFS_DIAGNOSTIC_CODE(0x00886920, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00920434), NFS_COPY_LOCATION(rdata_00893BF8)>);
// WAM_START_TRIGGER
NFS_BIND_CODE(0x008890b0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E64), NFS_COPY_LOCATION(rdata_00893B64)>);
NFS_DIAGNOSTIC_CODE(0x008890b0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E64), NFS_COPY_LOCATION(rdata_00893B64)>);
// WAM_STOP_TRIGGER
NFS_BIND_CODE(0x008890d0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E5C), NFS_COPY_LOCATION(rdata_00893B78)>);
NFS_DIAGNOSTIC_CODE(0x008890d0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E5C), NFS_COPY_LOCATION(rdata_00893B78)>);
// WAM_FIRST_FRAME
NFS_BIND_CODE(0x008890f0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E3C), NFS_COPY_LOCATION(rdata_00893B8C)>);
NFS_DIAGNOSTIC_CODE(0x008890f0, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E3C), NFS_COPY_LOCATION(rdata_00893B8C)>);
// WAM_LAST_FRAME
NFS_BIND_CODE(0x00889110, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E40), NFS_COPY_LOCATION(rdata_00893B9C)>);
NFS_DIAGNOSTIC_CODE(0x00889110, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E40), NFS_COPY_LOCATION(rdata_00893B9C)>);
// WAM_SOUND_TRIGGER_START
NFS_BIND_CODE(0x00889130, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E7C), NFS_COPY_LOCATION(rdata_00893BAC)>);
NFS_DIAGNOSTIC_CODE(0x00889130, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E7C), NFS_COPY_LOCATION(rdata_00893BAC)>);
// WAM_SOUND_TRIGGER_STOP
NFS_BIND_CODE(0x00889150, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E60), NFS_COPY_LOCATION(rdata_00893BC4)>);
NFS_DIAGNOSTIC_CODE(0x00889150, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E60), NFS_COPY_LOCATION(rdata_00893BC4)>);
// WAM_NIS_GENERIC_CONTROL_MSG
NFS_BIND_CODE(0x00889170, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E78), NFS_COPY_LOCATION(rdata_00893BDC)>);
NFS_DIAGNOSTIC_CODE(0x00889170, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E78), NFS_COPY_LOCATION(rdata_00893BDC)>);
// WAM_FWD_REV_TRACK_CONTROL_MSG
NFS_BIND_CODE(0x00889190, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E38), NFS_COPY_LOCATION(rdata_00893BF8)>);
NFS_DIAGNOSTIC_CODE(0x00889190, nfs::anim::InitializeWorldAnimationMessageHash<
    NFS_COPY_LOCATION(bss_00988E38), NFS_COPY_LOCATION(rdata_00893BF8)>);
