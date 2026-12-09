#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/text_tokens.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/original_data/action_resource_names.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/math/vectors/vector_constants.h"
#include "game/render/scene/scene_view.h"
#include "game/camera/controllers/camera_director_action_registry.h"
#include "game/camera/controllers/camera_moment_messages.h"

#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::hash { unsigned long long Hash64String(const char*); }
namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::camera {
unsigned char Allows_469e30();
}
namespace nfs::frontend { void NFS_THISCALL Hermes_Message_Deliver(void*); }
namespace nfs::message { void* NFS_THISCALL InitId_469cd0(void*); }

namespace nfs::camera {
namespace {

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
const volatile float& Scalar(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}
unsigned short Compare(const volatile float& value, const volatile float& bound) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
                 : "=a"(status) : "m"(value), "m"(bound) : "st", "memory");
    return status;
}
bool Greater(const volatile float& value, const volatile float& bound) {
    return (Compare(value, bound) & 0x4100u) == 0;
}
bool Less(const volatile float& value, const volatile float& bound) {
    return (Compare(value, bound) & 0x0500u) == 0x0100u;
}

struct Stage;
struct StageTable {
    void* unk00[2];
    unsigned char NFS_THISCALL (*running)(Stage*);
};
struct __attribute__((may_alias)) Stage { const StageTable* volatile callbacks; };
struct Session;
struct SessionTable {
    void* unk00[15];
    unsigned char NFS_THISCALL (*active)(Session*);
    void* unk40[2];
    Stage* NFS_THISCALL (*stage)(Session*);
    void* unk4c[3];
    void NFS_THISCALL (*announce)(Session*, const char*);
    void* unk5c[2];
    unsigned char NFS_THISCALL (*published)(Session*);
};
struct __attribute__((may_alias)) Session { const SessionTable* volatile callbacks; };
static_assert(offsetof(SessionTable, stage) == 0x48);
static_assert(offsetof(SessionTable, announce) == 0x58);
static_assert(offsetof(SessionTable, published) == 0x64);

struct TrackCar;
struct TrackParticipant;
struct ParticipantTable {
    void* unk00[4];
    TrackCar* NFS_THISCALL (*car)(TrackParticipant*);
};
struct __attribute__((may_alias)) TrackParticipant {
    const ParticipantTable* volatile callbacks;
    unsigned char unk04[8];
    volatile int count;
};
struct __attribute__((may_alias)) TrackCar {
    unsigned char unk00[0x10];
    volatile float distance;
    unsigned char unk14[0xac];
    volatile unsigned char nearReady;
    unsigned char unkC1[2];
    volatile unsigned char ready;
};
static_assert(offsetof(TrackCar, ready) == 0xc3);
} // namespace

struct CameraAI_Director::SelectionScratch {
    // 479900: the token/pending-pointer cell, reused name/message record, moment.
    volatile unsigned frameWord;
    union {
        volatile DirectorShotName name;
        alignas(4) unsigned char finished[0x10];
    };
    alignas(4) unsigned char moment[0x48];
};

volatile DirectorShotName& CameraAI_Director::ShotStorage() {
    return *reinterpret_cast<volatile DirectorShotName*>(&shotLow);
}

void CameraAI_Director::AdoptShot(const volatile DirectorShotName& name) {
    shotText = name.text;
    shotLow = name.low;
    shotHigh = name.high;
    shotHash = name.folded;
}

__attribute__((naked, noipa)) void CameraAI_Director::NameShot(
    [[maybe_unused]] CameraAI_Director* owner, [[maybe_unused]] const char* text) {
    // Keep both cdecl hash words pending until the name has been published.
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov 20(%%esp),%%esi\n\tmov 24(%%esp),%%ebp\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[wide]\n\tpush %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%eax,%%edi\n\tmov %%edx,%%ebx\n\tcall %P[narrow]\n\t"
        "mov %%ebp,0x1c(%%esi)\n\t"
        "mov %%edi,0x10(%%esi)\n\tmov %%ebx,0x14(%%esi)\n\t"
        "mov %%eax,0x18(%%esi)\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [wide] "i"(&hash::Hash64String), [narrow] "i"(&::nfs::HashString) : "memory");
}

__attribute__((naked, noipa)) unsigned char CameraAI_Director::MatchesShot(
    [[maybe_unused]] CameraAI_Director* owner, [[maybe_unused]] const char* text) {
    // 479BBD/C0 and 479E72/75: refresh action/vptr before retiring hash words.
    asm volatile(
        "push %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-8\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-12\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-16\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-20\n\t"
        "mov 20(%%esp),%%esi\n\tmov 24(%%esp),%%ebp\n\t"
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[wide]\n\tpush %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        "mov %%eax,%%edi\n\tmov %%edx,%%ebx\n\tcall %P[narrow]\n\t"
        "mov 0x20(%%esi),%%ecx\n\tmov (%%ecx),%%edx\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tcall *12(%%edx)\n\t"
        "mov (%%eax),%%ecx\n\tcmp %%edi,%%ecx\n\tjne 1f\n\t"
        "mov 4(%%eax),%%edx\n\tcmp %%ebx,%%edx\n\tsete %%al\n\tjmp 2f\n\t"
        "1:\n\txor %%eax,%%eax\n\t2:\n\t"
        "pop %%ebp\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 5\n\t"
        "pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 3\n\tret"
        :: [wide] "i"(&hash::Hash64String), [narrow] "i"(&::nfs::HashString) : "memory");
}

__attribute__((naked, noipa)) void CameraAI_Director::InitializeTrackToken(
    [[maybe_unused]] CameraAI_Director* owner, [[maybe_unused]] volatile unsigned* token) {
    // 479ABD..AD0: the countdown is visible to the token constructor.
    asm volatile("mov 4(%%esp),%%edx\n\tmov 8(%%esp),%%ecx\n\t"
                 "push %[text]\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "movl $0x40000000,0x2b8(%%edx)\n\t"
                 "call " NFS_ASM_CODE(4203456) "\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: [text] "i"(NFS_AT(momentStreamEventToken)) : "memory");
}

void CameraAI_Director::OfferTrackCar(SelectionScratch& scratch) {
    render::SceneView* const track = render::SceneViewRegistry::Get(static_cast<unsigned>(slot));
    if (track == nullptr) return;
    void* const first = track->firstCameraMover;
    if (first == &track->firstCameraMover || first == nullptr) return;
    auto* const participant = reinterpret_cast<TrackParticipant*>(
        reinterpret_cast<unsigned>(first) - 4u);
    if (participant == nullptr || participant->count != 1) return;
    TrackCar* const car = participant->callbacks->car(participant);
    if (car == nullptr || Allows_469e30() == 0) return;
    if (!Greater(car->distance, Scalar(NFS_AT(sharedFloat20)))) {
        if (!Greater(car->distance, Scalar(NFS_AT(sharedCameraAndMathFloat10)))) return;
        if (car->nearReady == 0) return;
    }
    if (car->ready == 0) return;

    using MakeName = volatile DirectorShotName* NFS_THISCALL(volatile DirectorShotName*, const char*);
    using AssignName = void NFS_THISCALL(volatile DirectorShotName*, const volatile DirectorShotName*);
    const volatile DirectorShotName* const builtName = CodeAt<MakeName>(0x00453760u)(
        &scratch.name, Text(::nfs::camera::action_resources::kTrackCarActionName.Address()));
    CodeAt<AssignName>(0x004024e0u)(&ShotStorage(), builtName);

    InitializeTrackToken(this, &scratch.frameWord);
    const unsigned a = ::nfs::math::vectorConstants.zeroWords[0];
    const unsigned b = ::nfs::math::vectorConstants.zeroWords[1];
    const unsigned c = ::nfs::math::vectorConstants.zeroWords[2];
    const unsigned d = ::nfs::math::vectorConstants.zeroWords[3];
    void* const built = ConstructGamePlayMoment(scratch.moment, a,b,c,d, a,b,c,d, a,b,c,d, 0,0x2d8acb81u);
    const unsigned actualToken = scratch.frameWord;
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(built) + 4) = actualToken;
    frontend::Hermes_Message_Deliver(built);
}

void CameraAI_Director::UseIceFallback() {
    NameShot(this, Text(::nfs::camera::action_resources::kIceActionName.Address()));
    shotCountdown = 0.0f;
    blendCountdown = 0.0f;
}

__attribute__((naked, noipa)) void CameraAI_Director::SendFinished(
    [[maybe_unused]] SelectionScratch* scratch) {
    // 479C15..2D: the payload word exists during InitId, and Send consumes it.
    asm volatile("mov 4(%%esp),%%edx\n\tpush %%ecx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tmov %%esp,%%eax\n\t"
                 "lea 4(%%edx),%%ecx\n\tmov %%esp,(%%edx)\n\t"
                 "movl $0x20d60dbf,(%%eax)\n\tcall %P[initialize]\n\t"
                 "mov %%eax,%%ecx\n\tcall " NFS_ASM_CODE(6638320) "\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: [initialize] "i"(&message::InitId_469cd0) : "memory");
}

void CameraAI_Director::NotifyFinished(SelectionScratch& scratch) {
    if (action == nullptr) return;
    if (!MatchesShot(this, Text(::nfs::camera::action_resources::kIceActionName.Address()))) return;
    NFS_OBJ(iceManagerStorage, .field_78) = 0;
    using MakeName = volatile DirectorShotName* NFS_THISCALL(volatile DirectorShotName*, const char*);
    AdoptShot(*CodeAt<MakeName>(0x00453760u)(&scratch.name,
        Text(NFS_AT(rdata_00894C1C, offsetof(copy::Rdata_00894C1C, field_04)))));
    Session* const session = Global<Session*>(::nfs::sim::CinematicDirectorAddress());
    if (session != nullptr)
        session->callbacks->announce(session, Text(NFS_AT(rdata_00894FE0)));
    SendFinished(&scratch);
}

void CameraAI_Director::PrepareSelection(SelectionScratch& scratch) {
    if (Less(shotCountdown, Scalar(NFS_AT(sharedFloatZero)))) {
        shotCountdown = 0.0f;
        NameShot(this, Text(NFS_AT(rdata_00894C1C, offsetof(copy::Rdata_00894C1C, field_04))));
        published = 1;
    }
    if (Less(blendCountdown, Scalar(NFS_AT(sharedFloatZero)))) {
        blendCountdown = 0.0f;
        NameShot(this, Text(NFS_AT(rdata_00894C1C, offsetof(copy::Rdata_00894C1C, field_04))));
        published = 1;
    }
    if (Greater(blendCountdown, Scalar(NFS_AT(sharedFloatZero))) &&
        Less(blendCountdown, Scalar(NFS_AT(earlySharedFloatTwo))))
        NameShot(this, Text(NFS_AT(rdata_00894FFC)));
    if (static_cast<volatile unsigned char&>(CurrentDriveCameraState().secondaryBlendActive) == 0) OfferTrackCar(scratch);

    Session* const session = Global<Session*>(::nfs::sim::CinematicDirectorAddress());
    if (session != nullptr && session->callbacks->active(session) != 0) {
        Stage* const stage = session->callbacks->stage(session);
        if (stage != nullptr) {
            const unsigned char running = stage->callbacks->running(stage);
            const unsigned char visible = session->callbacks->published(session);
            published = visible;
            if (running != 0) { UseIceFallback(); return; }
        }
    }
    const unsigned expectedMode = str::Hash(Text(NFS_AT(sharedZeroSentinel)));
    const unsigned actualMode = NFS_OBJ(iceManagerStorage, .field_60);
    if (actualMode != expectedMode) { UseIceFallback(); return; }
    NotifyFinished(scratch);
}

__attribute__((naked, noipa)) void CameraAI_Director::PublishAction(
    [[maybe_unused]] CameraAI_Director* owner,
    [[maybe_unused]] CameraDirectorAction* made,
    [[maybe_unused]] volatile unsigned* frameWord) {
    // 479D3B..67: capture slot before publication, then build the live key packet.
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "mov 12(%%esp),%%esi\n\tmov 16(%%esp),%%eax\n\t"
        "mov 20(%%esp),%%edi\n\t"
        "mov 8(%%esi),%%ecx\n\tmov %%eax,0x20(%%esi)\n\t"
        "mov 0x10(%%esi),%%edx\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "sub $16,%%esp\n\t.cfi_adjust_cfa_offset 16\n\tmov %%esp,%%eax\n\t"
        "mov %%edx,(%%eax)\n\tmov 0x14(%%esi),%%ecx\n\tmov %%ecx,4(%%eax)\n\t"
        "mov 0x18(%%esi),%%edx\n\tmov %%edx,8(%%eax)\n\t"
        "mov 0x1c(%%esi),%%ecx\n\tmov %%esp,(%%edi)\n\t"
        "mov %%ecx,12(%%eax)\n\t"
        "call " NFS_ASM_CODE(5070048) "\n\tadd $20,%%esp\n\t"
        ".cfi_adjust_cfa_offset -20\n\tpop %%edi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\tpop %%esi\n\t"
        ".cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret" ::: "memory");
}

void CameraAI_Director::SettleAction(SelectionScratch& scratch) {
    CameraDirectorAction* const current = action;
    if (current != nullptr) {
        current->callbacks->copyName(current, &scratch.name);
        const char* const text = scratch.name.text;
        if (text != nullptr && *text != '\0') {
            const unsigned high = scratch.name.high;
            const unsigned folded = scratch.name.folded;
            shotText = text;
            shotLow = scratch.name.low;
            shotHigh = high;
            shotHash = folded;
        }
    }
    CameraDirectorAction* const installed = action;
    if (installed != nullptr) {
        const volatile DirectorShotName* const running = installed->callbacks->name(installed);
        const unsigned low = running->low;
        if (low == shotLow) {
            const unsigned high = running->high;
            if (high == shotHigh) return;
        }
    }
    const char* const wanted = shotText;
    if (wanted == nullptr || *wanted == '\0') return;
    DirectorActionRegistration* node = Global<DirectorActionRegistration*>(NFS_AT(bss_009111FC));
    const unsigned key = shotHash;
    if (node == nullptr) return;
    while (node->key != key) {
        node = node->next;
        if (node == nullptr) return;
    }
    CameraDirectorAction* const made = node->create(this);
    if (made == nullptr) return;
    CameraDirectorAction* const previous = action;
    published = 0;
    carriedWord = 0;
    asm volatile("" ::: "memory");
    if (previous != nullptr) {
        previous->callbacks->dispose(previous, 1);
        action = nullptr;
    }
    PublishAction(this, made, &scratch.frameWord);
}

void CameraAI_Director::SelectAction() {
    static_assert(offsetof(SelectionScratch, name) == 4);
    static_assert(offsetof(SelectionScratch, moment) == 0x14);
    static_assert(sizeof(SelectionScratch) == 0x5c);
    SelectionScratch scratch;
    if (NFS_OBJ(iceManagerStorage, .field_28) <= 0) PrepareSelection(scratch);
    SettleAction(scratch);
}

void NFS_THISCALL CameraAI_Director_SelectAction(void* self) {
    static_cast<CameraAI_Director*>(self)->SelectAction();
}

} // namespace nfs::camera

NFS_BIND_CODE(0x00479900, nfs::camera::CameraAI_Director_SelectAction);
NFS_DIAGNOSTIC_CODE(0x00479900, nfs::camera::CameraAI_Director_SelectAction);
