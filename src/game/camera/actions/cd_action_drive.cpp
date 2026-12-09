#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/array/original_data/impact_object_registry.h"
#include "game/car/original_data/vehicle_registry_storage.h"
#include "game/sim/object_index_storage.h"
#include "game/camera/original_data/interface_tables.h"
#include "game/race/status/race_publication.h"
#include "game/camera/actions/camera_action_deletion_entries.h"
#include "game/render/postprocess/visual_treatment.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "game/sim/registered_interface.h"
#include "game/sim/physics/collision_events.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/runtime_memory.h"
#include "game/camera/motion/camera_impact_shake.h"
#include "game/camera/actions/cd_action_drive.h"
#include "game/camera/actions/camera_action_motion.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "core/field.h"
#include "core/opaque.h"
#include "core/x87.h"
#include "platform/runtime_cleanup.h"
#include "game/math/vectors/spanvector.h"
#include "game/containers/linked_list.h"
#include "game/message/events/hermes_handler.h"
#include "game/sim/dispatcher.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"
#include "game/world/original_data/objects.h"
// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
bool NFS_THISCALL HasPositive_4684d0(void* self);
}  // namespace nfs::camera
namespace nfs::frontend {
long double NFS_THISCALL RemainingTime_5fe090(void* self);
unsigned Identity_56ebc0(unsigned value);
}  // namespace nfs::frontend
namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);
float LargerThenCapped(float left, float right, float cap);
float* Subtract3IntoFirst(float* result, const float* left, const float* right);
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void NFS_THISCALL ArmDefaultTimedEvent(void* self, float duration);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::race {
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void* self, const void* wanted);
}  // namespace nfs::race
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep06 {
void NFS_THISCALL CameraAnchor_SetModel(void* self, unsigned key);
}  // namespace nfs::sweep06

namespace nfs::camera {
// Witnessed mover prefix only, not its allocation extent or a second owner.
struct DriveMoverPrefix {
    unsigned char unk_00[0x10];
    volatile float range, time;
    unsigned char unk_18[8];
    float position[3];
    unsigned char unk_2c[4];
    unsigned resetPosition[3];
    unsigned char unk_3c[4];
    float impact[3];
    unsigned char unk_4c[4];
    float axis[3];
    unsigned char unk_5c[0x38];
    volatile unsigned referenceId;
    unsigned char attribute[0x14];
    volatile float firstRate, lean, secondRate, thirdRate;
    volatile unsigned char tire, steering, carKind, shift, surface, held, changed, nearby;
    volatile float blend;
};
static_assert(offsetof(DriveMoverPrefix, range)==0x10);
static_assert(offsetof(DriveMoverPrefix, time)==0x14);
static_assert(offsetof(DriveMoverPrefix, position)==0x20);
static_assert(offsetof(DriveMoverPrefix, resetPosition)==0x30);
static_assert(offsetof(DriveMoverPrefix, impact)==0x40);
static_assert(offsetof(DriveMoverPrefix, axis)==0x50);
static_assert(offsetof(DriveMoverPrefix, referenceId)==0x94);
static_assert(offsetof(DriveMoverPrefix, attribute)==0x98);
static_assert(offsetof(DriveMoverPrefix, firstRate)==0xac);
static_assert(offsetof(DriveMoverPrefix, lean)==0xb0);
static_assert(offsetof(DriveMoverPrefix, tire)==0xbc);
static_assert(offsetof(DriveMoverPrefix, nearby)==0xc3);
static_assert(offsetof(DriveMoverPrefix, blend)==0xc4);
namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base)+offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object),offset);
}
long double Wide(float value) { return value; }
void Countdown(volatile float& timer, const volatile float& delta) {
    unsigned short status;
    asm volatile("flds %[timer]\n\tfsubs %[dt]\n\tfsts %[timer]\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
        : [timer] "+m"(timer), "=a"(status) : [dt] "m"(delta) : "memory", "st");
    // TEST AH,05/JNP: ordered negative; unordered preserves the stored NaN.
    if ((status & 0x0500)==0x0100) {
        asm volatile("movl $0,%0" : "=m"(timer) : : "memory");
    }
}

struct Construction {
    CDActionDrive* self;
    const volatile DriveConstructionArguments* arguments;
    int stage;
    void* rawBlock;
    void* heldParameters;
    unsigned flag;
};
static_assert(offsetof(Construction, arguments)==4);
static_assert(offsetof(Construction, stage)==8);
static_assert(offsetof(Construction, rawBlock)==12);
static_assert(offsetof(Construction, heldParameters)==16);
static_assert(offsetof(Construction, flag)==20);

// Pending key/part precede the visible interface stores and arm0.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeHolder([[maybe_unused]] Construction* state) {
    asm volatile(
        "movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\tleal 0x18(%ecx),%edx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_CODE(4204576) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0,8(%eax)\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%edx)\n\t"
        "addl $4,%ecx\n\tmovl %ecx,4(%edx)\n\t"
        "call " NFS_ASM_CODE(6125872) "\n\t.cfi_adjust_cfa_offset -8\n\tret $4");
}
// The zero is pending before arm2 and the four derived table publications.
__attribute__((naked,noipa)) void NFS_STDCALL InitializeReference([[maybe_unused]] Construction* state) {
    asm volatile(
        "movl 4(%esp),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tmovl $2,8(%eax)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x30, 0x00895150) ",(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x14, 0x00895134) ",0x18(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x10, 0x00895130) ",0x20(%ecx)\n\t"
        "movl $" NFS_ASM_AT(rdata_00895120, +0x8, 0x00895128) ",0x24(%ecx)\n\taddl $0x34,%ecx\n\t"
        "call " NFS_ASM_CODE(7891264) "\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}

// Two words physically precede publication+48/Hash. Hash fills the actual
// pending cell, then the remaining three words complete the subscription.
__attribute__((naked,noipa)) void NFS_STDCALL PublishAndSubscribe(
    [[maybe_unused]] Construction* state, [[maybe_unused]] void* node) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "pushl %ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-16\n\t"
        "movl 16(%esp),%esi\n\tmovl (%esi),%edi\n\tmovl 20(%esp),%ebx\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(rdata_00895310, +0x0, 0x00895310) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $3,8(%esi)\n\tmovl %ebx,0x48(%edi)\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\taddl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "movl %eax,(%esp)\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_CODE(4665888) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4690240) "\n\tmovl 0x48(%edi),%ecx\n\t"
        "movl %eax,0x78(%edi)\n\tmovl 0x44(%edi),%eax\n\t"
        "addl $20,%esp\n\t.cfi_adjust_cfa_offset -20\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7323520) "\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
// Native holds parameters+8 before the four pending words; the owner is
// read from original S8 only after those words and its callback may mutate it.
__attribute__((naked,noipa)) void* NFS_STDCALL BuildAction([[maybe_unused]] Construction* state) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "pushl %ebx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 3,-16\n\t"
        "movl 16(%esp),%esi\n\tmovl (%esi),%edi\n\tmovl 16(%esi),%eax\n\tmovl 8(%eax),%ebx\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl 20(%esi)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%esi),%eax\n\tmovl 4(%eax),%ecx\n\tmovl (%ecx),%edx\n\tcall *0x14(%edx)\n\t"
        "pushl 0xc(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 0x30(%edi)\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%esi),%ecx\n\t"
        "pushl %ebx\n\t.cfi_adjust_cfa_offset 4\n\tcall " NFS_ASM_CODE(4725712) "\n\t.cfi_adjust_cfa_offset -28\n\t"
        "popl %ebx\n\t.cfi_restore 3\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $4");
}
__attribute__((naked,noipa)) void* NFS_STDCALL PublishActionAndAllocateHelper(
    [[maybe_unused]] Construction* state, [[maybe_unused]] void* action) {
    asm volatile("movl 4(%esp),%edx\n\tmovl (%edx),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "pushl $0x90\n\t.cfi_adjust_cfa_offset 4\n\tmovl $3,8(%edx)\n\tmovl %eax,0x28(%ecx)\n\t"
        "call " NFS_ASM_CODE(6630096) "\n\taddl $4,%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}

// Raw float stack words: no early FLD/FSTP or parameter copy at the caller.
__attribute__((naked,noipa)) void NFS_STDCALL UpdateMoverRaw(
    [[maybe_unused]] CDActionDrive* self, [[maybe_unused]] const volatile float* delta,
    [[maybe_unused]] float* frame) {
    asm volatile("movl 4(%%esp),%%ecx\n\tmovl 8(%%esp),%%eax\n\tmovl 12(%%esp),%%edx\n\t"
        "pushl 0x40(%%ecx)\n\t.cfi_adjust_cfa_offset 4\n\tpushl 0x3c(%%ecx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\tpushl (%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 0x30(%%ecx),%%ecx\n\tcall %c[updateRange]\n\t.cfi_adjust_cfa_offset -16\n\tret $12" : : [updateRange] "i"(&attrib::CameraAnchor::UpdateRange));
}
__attribute__((naked,noipa)) long double NFS_STDCALL ClampFacingWide([[maybe_unused]] float facing) {
    asm volatile("movl 4(%esp),%eax\n\tpushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4202592) "\n\taddl $12,%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4");
}
__attribute__((naked,noipa)) long double NFS_STDCALL RampAngleWide([[maybe_unused]] float angle) {
    asm volatile("movl 4(%esp),%eax\n\tpushl $0x42b40000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0\n\t.cfi_adjust_cfa_offset 4\n\tpushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(4201184) "\n\taddl $12,%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4");
}
// Two ramp words are already pending while the speed callback returns ST0.
__attribute__((naked,noipa)) long double NFS_STDCALL SpeedRamp([[maybe_unused]] void* car) {
    asm volatile("movl 4(%esp),%ecx\n\tpushl $0x41a00000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x41200000\n\t.cfi_adjust_cfa_offset 4\n\tmovl (%ecx),%edx\n\tcall *0x98(%edx)\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\tfstps (%esp)\n\t"
        "call " NFS_ASM_CODE(4201184) "\n\taddl $12,%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $4");
}
// Preserve Y/X/Z publication and x87 Y/Z conversion; X stays a raw DWORD.
__attribute__((naked,noipa)) void NFS_STDCALL PublishAcquiredPosition(
    [[maybe_unused]] CDActionDrive* self, [[maybe_unused]] const void* position) {
    asm volatile("movl 4(%esp),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "flds 4(%eax)\n\tmovl 0x30(%ecx),%ecx\n\tflds 8(%eax)\n\tmovl (%eax),%edx\n\t"
        "fxch %st(1)\n\tfstps 0x34(%ecx)\n\tmovl %edx,0x30(%ecx)\n\tfstps 0x38(%ecx)\n\tret $8");
}
__attribute__((naked,noipa)) void NFS_STDCALL PublishTiming(
    [[maybe_unused]] CDActionDrive* self, [[maybe_unused]] void* timing) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "movl 12(%esp),%esi\n\tmovl 16(%esp),%edi\n\tmovl %edi,%ecx\n\tmovl (%ecx),%edx\n\t"
        "call *0x1c(%edx)\n\tmovl 0x30(%esi),%eax\n\tfstps 0x14(%eax)\n\t"
        "movl %edi,%ecx\n\tmovl (%ecx),%edx\n\tcall *4(%edx)\n\tmovl %eax,0x74(%esi)\n\t"
        "popl %edi\n\t.cfi_restore 7\n\t.cfi_adjust_cfa_offset -4\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
// C++ operand order must not sample original S4 before the callback.
__attribute__((naked,noipa)) long double NFS_STDCALL ImpactRate(
    [[maybe_unused]] void* source, [[maybe_unused]] const volatile float* delta) {
    asm volatile(
        "movl 4(%esp),%ecx\n\tmovl 8(%esp),%eax\n\t"
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\tmovl %eax,%esi\n\t"
        "movl (%ecx),%edx\n\tcall *8(%edx)\n\tfdivs (%esi)\n\tfchs\n\t"
        "popl %esi\n\t.cfi_restore 6\n\t.cfi_adjust_cfa_offset -4\n\tret $8");
}
struct DriveRegistry {
    void** volatile begin;
    unsigned unk_04;
    volatile int count;
};
static_assert(offsetof(DriveRegistry,count)==8);
DriveRegistry& NearbyCars() {
    return *reinterpret_cast<DriveRegistry*>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(4u)));
}
DriveRegistry& Impacts() {
    return *reinterpret_cast<DriveRegistry*>(NFS_AT(impactObjectRegistry,
        offsetof(::nfs::array::Array, data)));
}
void** RegistryEnd(void** begin,int count) {
    return reinterpret_cast<void**>(reinterpret_cast<unsigned>(begin)+(static_cast<unsigned>(count)<<2));
}
void** NextEntry(void** entry) { return reinterpret_cast<void**>(reinterpret_cast<unsigned>(entry)+4u); }
int PreviousMode(int mode) { return __builtin_bit_cast(int,static_cast<unsigned>(mode)-1u); }

struct SurfaceUpdate { CDActionDrive* self; void* local; bool armed; };
void UnwindSurface(void* raw) {
    auto& p=*static_cast<SurfaceUpdate*>(raw);
    if (p.armed) { p.armed=false; reinterpret_cast<::nfs::attrib::CollectionHandle*>(p.local)->Release(); }
}
void PublishSurface(void* raw) {
    auto& p=*static_cast<SurfaceUpdate*>(raw);
    CodeAt<void NFS_THISCALL(void*,void*)>(0x004681b0)(p.self->mover,p.local);
    p.armed=false;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(p.local));
}
using DrivePlainFn = void NFS_THISCALL(void* self);
using DriveBoolFn = bool NFS_THISCALL(void* self);
using DriveByteFn = unsigned char NFS_THISCALL(void* self);
using DriveWordFn = void* NFS_THISCALL(void* self);
using DriveIntFn = int NFS_THISCALL(void* self);
using DriveWideFn = long double NFS_THISCALL(void* self);
using DriveTakeFn = void NFS_THISCALL(void* self, int value);
using DriveTakePtrFn = void NFS_THISCALL(void* self, void* value);
using DriveQueryFn = int NFS_THISCALL(void* self, float* out);
using DrivePlaceFn = void NFS_THISCALL(void* self, float* place,
                                              int flag);
using DriveRecordFn = void* NFS_THISCALL(void* self,
                                                const void* wanted);
using DriveFindFn = void* NFS_THISCALL(void* list, unsigned key);
using DriveSubFn = float*(float* result, const float* left,
                                 const float* right);
using DriveLengthFn = decltype(::nfs::math::Length3);
using DriveNormFn = void(float* result, const float* source);
using DriveClampFn = float(float value, float low, float cap);
using DrivePulseFn = void NFS_THISCALL(void* self, float duration);
using DrivePickFn = unsigned(unsigned value);
using DriveCopyFn = void(void* destination, const void* source);
using DriveRampFn = float(float value, float low, float high);
using DriveMoverFn = void NFS_THISCALL(void* self, float elapsed,
                                              void* frame, const float* point,
                                              unsigned);

static bool BeginFrame(CDActionDrive* drive, const volatile float& dt) {
    void* const self = drive;
    using namespace ::nfs;
    static_cast<volatile unsigned char&>(CurrentDriveCameraState().primaryBlendActive) = 0;
    static_cast<volatile unsigned char&>(CurrentDriveCameraState().secondaryBlendActive) = 0;

    Countdown(drive->field_58, dt);
    Countdown(drive->field_5c, dt);
    Countdown(drive->field_60, dt);

    // 0x004727C5..0x004727F6: no owner -- let go of the car and stop.
    if (drive->field_44 == nullptr) {
        void* const car = drive->field_4c;
        if (car == nullptr) {
            return false;
        }
        void* const inner = static_cast<unsigned char*>(self) + 0x18;
        Slot<DriveTakePtrFn>(inner, 0x8)(inner, car);
        drive->field_4c = nullptr;
        return false;
    }

    drive->AcquireCar();
    drive->mover->held = 0;
    {
        void* const car = drive->field_4c;
        if (car != nullptr && Slot<DriveBoolFn>(car, 0x7c)(car)) {
            drive->mover->held = 1;
        }
    }

    // 0x00472824..0x004728A3: stop for a racer that is out of the race.
    {
        void* const view = drive->field_28;
        if (Slot<DriveBoolFn>(view, 0x24)(view)) {
            void* const status = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            if (status == nullptr) {
                return true;
            }
            if (::nfs::Named<DriveBoolFn>(&::nfs::camera::HasPositive_4684d0)(status) &&
                ::nfs::Named<DriveWideFn>(&::nfs::frontend::RemainingTime_5fe090)(
                    Global<void*>(::nfs::race::PublishedRaceStatus::Address())) <= 0.0L) {
                void* const owner = drive->field_44;
                void* const who = Slot<DriveWordFn>(owner, 0x4)(owner);
                void* const info = ::nfs::Named<DriveRecordFn>(&::nfs::race::FindRecordByPairValue_5e8b20)(
                    Global<void*>(::nfs::race::PublishedRaceStatus::Address()), who);
                if (info != nullptr && At<unsigned char>(info, 0x21) == 0) {
                    return false;
                }
            }
        }
        if (Global<void*>(::nfs::race::PublishedRaceStatus::Address()) != nullptr) {
            void* const owner = drive->field_44;
            void* const who = Slot<DriveWordFn>(owner, 0x4)(owner);
            void* const info = ::nfs::Named<DriveRecordFn>(&::nfs::race::FindRecordByPairValue_5e8b20)(
                Global<void*>(::nfs::race::PublishedRaceStatus::Address()), who);
            if (info != nullptr && At<unsigned char>(info, 0x22) != 0) {
                return false;
            }
        }
    }
    return true;
}

static void FindNearbyCars(CDActionDrive* drive) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x004728A9..0x00472A8A: whether one of the objects in the list at
    // 0x0092CE9C (begin) / 0x0092CEA4 (count) sits close ahead.
    drive->mover->nearby = 0;
    {
        void* const car = drive->field_4c;
        void* const first = Slot<DriveWordFn>(car, 0xac)(car);
        void* const second =
            first == nullptr
                ? nullptr
                : Slot<DriveWordFn>(first, 0xa0)(first);
        float reach = 0.0f;
        if (second != nullptr &&
            Slot<DriveQueryFn>(second, 0x40)(second, &reach) != 0 &&
            reach > 3.0f &&
            reach < static_cast<long double>(
                        drive->mover->range) *
                        0.25f) {
            void** carriedBegin=NearbyCars().begin;
            for (void** entry=carriedBegin;
                 entry!=RegistryEnd(carriedBegin,NearbyCars().count);
                 entry=NextEntry(entry)) {
                {
                    void* const other = *entry;
                    if (other == nullptr) {
                        goto null_nearby_entry;
                    }
                    // Refresh after each non-null path, immediately before the back edge.
                    if (!Slot<DriveBoolFn>(other, 0x88)(other)) {
                        goto next_nearby_entry;
                    }
                    if (*static_cast<unsigned*>(
                            Slot<DriveWordFn>(other, 0x44)(other)) !=
                        NFS_OBJ(carVehicleKindHash)) {
                        goto next_nearby_entry;
                    }
                    const float* const where = static_cast<const float*>(
                        Slot<DriveWordFn>(other, 0xc)(other));
                    DriveMoverPrefix* const mover = drive->mover;
                    // 0x0047297A: the place in the camera's axes.
                    float place[3];
                    place[0] = where[2];
                    place[1] = -where[0];
                    place[2] = where[1];
                    float apart[3];
                    ::nfs::Named<DriveSubFn>(&::nfs::math::Subtract3IntoFirst)(
                        apart, place,
                        mover->position);
                    const long double length =
                        ::nfs::Named<DriveLengthFn>(&::nfs::math::Length3)(apart);
                    if (!(length > 3.0L)) {
                        goto next_nearby_entry;
                    }
                    if (!(length < static_cast<long double>(
                                       mover->range) *
                                       0.25f)) {
                        goto next_nearby_entry;
                    }
                    // 0x004729EC: facing against the mover's axis at +0x50.
                    float unit[3];
                    ::nfs::Named<DriveNormFn>(&::nfs::math::NormaliseThree)(unit, apart);
                    DriveMoverPrefix* const axis = drive->mover;
                    const long double dot =
                        (static_cast<long double>(unit[1]) *
                             axis->axis[1] +
                         static_cast<long double>(unit[2]) *
                             axis->axis[2]) +
                        static_cast<long double>(unit[0]) * axis->axis[0];
                    volatile float facing = static_cast<float>(dot);
                    if (!(dot > 0.7f)) {
                        goto next_nearby_entry;
                    }
                    // 0x00472A31: the side offset, sine of the angle times the
                    // distance in the first two axes.
                    const long double cosine =
                        ClampFacingWide(facing);
                    const long double sine = SquareRoot(1.0L - cosine * cosine);
                    const long double across = apart[0] * sine;
                    const long double along = apart[1] * sine;
                    if (!(SquareRoot(along * along + across * across) < 2.75L)) {
                        goto next_nearby_entry;
                    }
                    drive->mover->nearby = 1;
                    static_cast<volatile unsigned char&>(CurrentDriveCameraState().forcedRoadsideProfile) = 1;
                    break;
                    }
            next_nearby_entry:
                carriedBegin=NearbyCars().begin;
            null_nearby_entry:
                ;
            }
        }
    }

}

static void UpdateSteering(CDActionDrive* drive) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x00472A91..0x00472B13: the car's gear/steer interface (key
    // 0x00403F90).
    {
        void* const car = drive->field_4c;
        if (car != nullptr) {
            void* const part = ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(car, 0x4), CodeAddress(0x00403f90u));
            if (part != nullptr) {
                void* const view = drive->field_28;
                Slot<DriveTakeFn>(view, 0x14)(view, 0);
                if (Slot<DriveBoolFn>(part, 0x38)(part)) {
                    void* const owner = drive->field_4c;
                    if (!Slot<DriveBoolFn>(owner, 0x20)(owner)) {
                        void* const again = drive->field_28;
                        Slot<DriveTakeFn>(again, 0x14)(again, 1);
                    }
                }
                drive->mover->steering = 0;
                if (At<float>(Slot<DriveWordFn>(part, 0x8)(part),
                              0x1c) > 0.0f ||
                    At<float>(Slot<DriveWordFn>(part, 0x8)(part),
                              0x18) > 0.0f) {
                    drive->mover->steering = 1;
                }
            }
        }
    }

}

static void UpdateBlendsAndMode(CDActionDrive* drive, const volatile float& dt) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x00472B1D..0x00472B6B: the pulse timer at +0x68.
    // Each field is stored and then read back from memory, so the value
    // that is compared afterwards is the rounded one: the stores go through
    // volatile slots to keep GCC from comparing its wide register copy.
    if (drive->field_68 > 0.0f) {
        volatile float next = static_cast<float>(
            static_cast<long double>(drive->field_68) - dt);
        drive->field_68 = next;
    }
    if (drive->field_68 > 0.0f && drive->field_68 < 0.05f) {
        drive->field_68 = 0.0f;
        void* const treatment =
            ::nfs::render::VisualTreatment::Acquire();
        if (treatment != nullptr) {
            ::nfs::Named<DrivePulseFn>(&::nfs::math::ArmDefaultTimedEvent)(treatment, 0.2f);
        }
    }

    // 0x00472B6E..0x00472BE3: the blend at +0x6C moves toward +0x70.
    if (drive->field_70 != 0) {
        if (drive->field_6c < 1.0f) {
            volatile float next = static_cast<float>(
                static_cast<long double>(dt) / NFS_OBJ(cameraDriveBlendTime) *
                    4.0f +
                drive->field_6c);
            drive->field_6c = next;
        } else {
            drive->field_6c = 1.0f;
        }
    } else if (drive->field_6c > 0.0f) {
        volatile float next = static_cast<float>(
            drive->field_6c -
            static_cast<long double>(dt) / NFS_OBJ(cameraDriveBlendTime));
        drive->field_6c = next;
    } else {
        drive->field_6c = 0.0f;
    }

    // 0x00472BE6..0x00472C3C.
    if (drive->field_6c > 0.001f) {
        static_cast<volatile unsigned char&>(CurrentDriveCameraState().primaryBlendActive) = 1;
    }
    if (static_cast<volatile unsigned char&>(CurrentDriveCameraState().primaryBlendActive) != 0) {
        void* const target = At<void*>(drive->field_28, 0x1c);
        if (target != nullptr) {
            const long double scale =
                (1.0L - drive->field_6c) * 0.75f + 0.25f;
            At<float>(target, 0xcc) =
                scale > 0.9f ? 1.0f : static_cast<float>(scale);
        }
    }

    // 0x00472C42..0x00472CA5: the second blend at +0x50.
    {
        void* const owner = drive->field_44;
        if (Slot<DriveBoolFn>(owner, 0x40)(owner)) {
            const long double value =
                static_cast<long double>(dt) * 4.0f + drive->field_50;
            volatile float next = static_cast<float>(value);
            if (value < 1.0L) {
                drive->field_50 = next;
            } else {
                drive->field_50 = 1.0f;
            }
        } else {
            const long double value =
                static_cast<long double>(drive->field_50) - dt;
            volatile float next = static_cast<float>(value);
            if (value > 0.0L) {
                drive->field_50 = next;
            } else {
                drive->field_50 = 0.0f;
            }
        }
    }
    if (drive->field_50 > 0.001f) {
        static_cast<volatile unsigned char&>(CurrentDriveCameraState().secondaryBlendActive) = 1;
    }

    // 0x00472CAC..0x00472D29: the view mode picked from the owner's record.
    {
        void* const owner = drive->field_44;
        void* const record = Slot<DriveWordFn>(owner, 0x14)(owner);
        if (record != nullptr) {
            const unsigned mode = ::nfs::Named<DrivePickFn>(&::nfs::frontend::Identity_56ebc0)(
                At<unsigned>(record, 0xc));
            void* const car = drive->field_4c;
            void* const part =
                car == nullptr
                    ? nullptr
                    : ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                          At<void*>(car, 0x4), CodeAddress(0x00403f90u));
            if (part == nullptr) {
                void* const view = drive->field_28;
                Slot<DriveTakeFn>(view, 0x20)(view,
                                                     static_cast<int>(mode));
            } else if (Slot<DriveBoolFn>(part, 0x3c)(part)) {
                void* const again = drive->field_28;
                Global<int>(NFS_AT(data_008EE4B4)) = static_cast<int>(mode);
                Slot<DriveTakeFn>(again, 0x20)(again, 6);
            } else {
                Slot<DrivePlainFn>(part, 0x38)(part);
                const int kept = Global<int>(NFS_AT(data_008EE4B4));
                void* const again = drive->field_28;
                if (kept > -1) {
                    Slot<DriveTakeFn>(again, 0x20)(again, kept);
                    Global<int>(NFS_AT(data_008EE4B4)) = -1;
                } else {
                    Slot<DriveTakeFn>(again, 0x20)(
                        again, static_cast<int>(mode));
                }
            }
        }
    }

}

static void BeginFollowFrame(CDActionDrive* drive, float* frame) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x00472D2C: nothing to follow.
    {
        void* const car = drive->field_4c;
        if (car != nullptr) {
            const int kind = Slot<DriveIntFn>(car, 0x30)(car);
            drive->mover->carKind = kind == 1 ? 1 : 0;
        }
    }

    // 0x00472D53: the frame the mover follows, a copy of +0x38.
    ::nfs::Named<DriveCopyFn>(&::nfs::math::CopyMatrix4x4_444fe0)(frame, drive->field_38);
    ::nfs::CodeAt<DriveTakePtrFn>(0x0045a760u)(
        reinterpret_cast<unsigned char*>(drive->mover) + 0x98,
        Global<void*>(::nfs::attrib::SharedSurfaceCollectionAddress()));
    drive->mover->surface = 0;

}

static void UpdateFollowSurface(CDActionDrive* drive, float* frame) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x00472D86..0x00472EB1: the car's place (key 0x004039C0) moves the
    // frame's origin; the surface under it (key 0x00404040) goes to the
    // mover.
    {
        void* const car = drive->field_4c;
        void* const body =
            car == nullptr
                ? nullptr
                : ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                      At<void*>(car, 0x4), CodeAddress(0x004039c0u));
        if (body != nullptr) {
            void* const owner = drive->field_4c;
            void* const outer = Slot<DriveWordFn>(owner, 0x4)(owner);
            void* const shape = Slot<DriveWordFn>(outer, 0x54)(outer);
            const unsigned* const source = static_cast<const unsigned*>(
                Slot<DriveWordFn>(body, 0x3c)(body));
            float place[3];
            __builtin_memcpy(&place[0], &source[0], 4);
            __builtin_memcpy(&place[1], &source[1], 4);
            __builtin_memcpy(&place[2], &source[2], 4);
            place[0] = 0.0f;
            Slot<DrivePlaceFn>(shape, 0xa0)(shape, place, 0);
            const float* const offset = static_cast<const float*>(
                Slot<DriveWordFn>(shape, 0x20)(shape));
            place[0] = place[0] + offset[0];
            place[1] = place[1] + offset[1];
            place[2] = place[2] + offset[2];
            frame[12] = place[2];
            frame[13] = -place[0];
            frame[14] = place[1];
            void* const surfaces = ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(drive->field_4c,
                          0x4), CodeAddress(0x00404040u));
            if (surfaces != nullptr) {
                const int count =
                    Slot<DriveIntFn>(surfaces, 0x4c)(surfaces);
                if (Slot<DriveIntFn>(surfaces, 0x8)(surfaces) ==
                    count) {
                    void* const again = drive->field_4c;
                    void* const top =
                        Slot<DriveWordFn>(again, 0x4)(again);
                    void* const ground =
                        Slot<DriveWordFn>(top, 0x4c)(top);
                    // An Attrib instance; 0x20 bytes is the room the
                    // original's frame gives it (0x40..0x60).
                    alignas(4) unsigned char surface[0x20];
                    attrib::CollectionHandle::BindSurfaceOrFallback(
                        reinterpret_cast<attrib::CollectionHandle*>(surface),
                        At<attrib::Collection*>(ground, 0x38));
                    SurfaceUpdate update{drive, surface, true};
                    platform::RunWithRuntimeCleanup(PublishSurface, UnwindSurface, &update);
                }
                if (Slot<DriveIntFn>(surfaces, 0x4c)(surfaces) > 0) {
                    drive->mover->surface = 1;
                }
            }
        }
    }

}

static void UpdateTelemetry(CDActionDrive* drive) {
    void* const self = drive;
    using namespace ::nfs;
    // 0x00472EB8..0x00472F33: keys 0x00402830 then 0x00404020.
    drive->mover->tire = 0;
    drive->mover->shift = 0;
    {
        void* const car = drive->field_4c;
        void* const outer =
            car == nullptr
                ? nullptr
                : ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                      At<void*>(car, 0x4), CodeAddress(0x00402830u));
        void* const inner =
            outer == nullptr
                ? nullptr
                : ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
                      At<void*>(outer, 0x4), CodeAddress(0x00404020u));
        if (inner != nullptr) {
            const unsigned char flag =
                Slot<DriveByteFn>(inner, 0x20)(inner);
            drive->mover->tire = flag;
            volatile float low = static_cast<float>(
                Slot<DriveWideFn>(inner, 0x4)(inner));
            const long double high =
                Slot<DriveWideFn>(inner, 0x8)(inner) - 500.0f;
            drive->mover->shift =
                high < low ? 1 : 0;
        }
    }

    // 0x00472F39..0x00472FB9: the lean, from the car's speed and slip.
    {
        long double lean = 0.0L;
        void* const car = drive->field_4c;
        if (drive->mover->surface != 0 &&
            car != nullptr) {
            long double slip = Slot<DriveWideFn>(car, 0xb0)(car);
            if (slip < 0.0L) {
                slip = -slip;
            }
            volatile float magnitude = static_cast<float>(slip);
            void* const again = drive->field_4c;
            volatile float byspeed = static_cast<float>(SpeedRamp(again));
            const float angle = static_cast<float>(
                static_cast<long double>(magnitude) * 360.0f);
            const long double byangle =
                RampAngleWide(angle);
            lean = byangle * byspeed;
        }
        drive->mover->lean = static_cast<float>(lean);
    }

}

static void UpdateMoverState(CDActionDrive* drive, const volatile float& dt, float* frame) {
    using namespace ::nfs;
    // 0x00472FBF..0x00472FF5: the steering interface (key 0x00404010),
    // with a change flag.
    drive->mover->changed = 0;
    {
        void* const steer = ::nfs::Named<DriveFindFn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(drive->field_4c, 0x4), CodeAddress(0x00404010u));
        if (steer != nullptr) {
            void* const value = Slot<DriveWordFn>(steer, 0x4)(steer);
            drive->mover->changed =
                value != drive->steeringIdentity ? 1 : 0;
            drive->steeringIdentity = value;
        }
    }

    // 0x00472FF8..0x0047304D.
    drive->mover->firstRate =
        drive->field_58 / drive->field_64;
    drive->mover->secondRate =
        drive->field_5c / drive->field_64;
    drive->mover->thirdRate =
        drive->field_60 / drive->field_64;
    {
        const float blend = drive->field_6c;
        const float other = drive->field_50;
        const float larger = other > blend ? other : blend;
        drive->mover->blend = static_cast<float>(
            1.0L - static_cast<long double>(larger) * 0.4f);
    }

    UpdateMoverRaw(drive, &dt, frame);

}

static void UpdateImpactShake(CDActionDrive* drive, const volatile float& dt) {
    using namespace ::nfs;
    // 0x0047306F..0x004731A5: shake by mode, then by each object in the
    // list at 0x0092C8FC (begin) / 0x0092C904 (count) close to the view.
    const int shake = drive->field_54;
    if (shake != 1 && shake != 2) {
        return;
    }
    ::nfs::camera::SubmitCameraImpactShake(
        shake - 1,
        reinterpret_cast<const float*>(
            reinterpret_cast<unsigned char*>(drive->mover) + 0x40));
    for (void** entry=Impacts().begin;
         entry!=RegistryEnd(Impacts().begin,Impacts().count);
         entry=NextEntry(entry)) {
        void* const source = *entry;
        const float* const where = static_cast<const float*>(
            Slot<DriveWordFn>(source, 0x4)(source));
        const float* const eye = reinterpret_cast<const float*>(
            static_cast<unsigned char*>(
                At<void*>(drive->field_28, 0x1c)) + 0x40);
        // 0x004730B0: the place in the camera's axes less the eye.
        // The first two are read back from their slots (0x004730FF,
        // 0x004730F5), rounded; the third is used at full width once.
        volatile float first = static_cast<float>(
            static_cast<long double>(where[2]) - eye[0]);
        volatile float second = static_cast<float>(
            -static_cast<long double>(where[0]) - eye[1]);
        float apart[3];
        apart[0] = first;
        apart[1] = second;
        const long double height =
            static_cast<long double>(where[1]) - eye[2];
        volatile float third = static_cast<float>(height);
        apart[2] = third;
        volatile float distance = static_cast<float>(SquareRoot(
            (height * third + static_cast<long double>(apart[1]) * apart[1]) +
            static_cast<long double>(apart[0]) * apart[0]));
        if (!(Slot<DriveWideFn>(source, 0xc)(source) + 2.0f >
              distance)) {
            continue;
        }
        if (!(distance > 0.0f)) {
            continue;
        }
        float unit[3];
        ::nfs::Named<DriveNormFn>(&::nfs::math::NormaliseThree)(unit, apart);
        const long double rate =
            ImpactRate(source,&dt);
        float impact[3];
        impact[0] = static_cast<float>(unit[0] * rate);
        impact[1] = static_cast<float>(unit[1] * rate);
        impact[2] = static_cast<float>(unit[2] * rate);
        ::nfs::camera::SubmitCameraImpactShake(PreviousMode(drive->field_54), impact);
    }
}

// Each unwind transition is protected independently: throwing from a
// temporary destructor must not discard the still-live lower base credits.
void ReleaseConstructionCredit(void* raw) {
    auto& state=*static_cast<Construction*>(raw);
    CDActionDrive* const self=state.self;
    const int credit=state.stage;
    state.stage=credit>=4 ? 3 : credit-1;
    using Member=void NFS_THISCALL(void*);
    switch(credit) {
    case 0: CodeAt<Member>(0x004706d0)(self); break;
    case 1: CodeAt<Member>(0x00468400)(reinterpret_cast<unsigned char*>(self)+0x18); break;
    case 2:
        CameraActionMotionState::Destroy(reinterpret_cast<CameraActionMotionState*>(
            const_cast<unsigned*>(&self->pairTable)));
        break;
    case 3: self->Reference().Destroy(); break;
    case 4: CodeAt<void(void*,unsigned)>(0x00468480)(state.rawBlock,0x14); break;
    case 5: ::nfs::memory::runtime::Release(state.rawBlock); break;
    case 6: ::nfs::memory::runtime::Release(state.rawBlock); break;
    case 7: ::nfs::memory::runtime::Release(state.rawBlock); break;
    }
}
void UnwindConstruction(void* raw) {
    auto& state=*static_cast<Construction*>(raw);
    while(state.stage>=0)
        platform::RunWithRuntimeCleanup(ReleaseConstructionCredit,UnwindConstruction,&state);
}
struct DriveParametersPrefix {
    unsigned char unk_00[8];
    void* record;
    unsigned char unk_0c[0x14];
    void* kindSource;
    unsigned char unk_24[0x298];
    unsigned char initialPulse;
};
struct DriveAttachments {
    unsigned vtable;
    containers::NodeList children;
    void* holder;
};
static_assert(offsetof(DriveParametersPrefix, record)==8);
static_assert(offsetof(DriveParametersPrefix, kindSource)==0x20);
static_assert(offsetof(DriveParametersPrefix, initialPulse)==0x2bc);
static_assert(offsetof(DriveAttachments, children)==4);
static_assert(offsetof(DriveAttachments, holder)==0x10 && sizeof(DriveAttachments)==0x14);
const volatile DriveParametersPrefix* Parameters(void* raw) {
    return static_cast<const volatile DriveParametersPrefix*>(raw);
}
void InitializeScalarState(Construction& state) {
    CDActionDrive* const self=state.self;
    void* const owner=state.arguments->owner;
    void* const parameters=state.arguments->parameters;
    self->field_44=owner;
    self->field_4c=nullptr;
    StoreWord<unsigned>(self,0x50,0);
    self->field_54=__builtin_bit_cast(int,reinterpret_cast<unsigned>(Parameters(parameters)->record));
    StoreWord<unsigned>(self,0x58,0);
    StoreWord<unsigned>(self,0x5c,0);
    StoreWord<unsigned>(self,0x60,0);
    StoreWord<unsigned>(self,0x64,0x40000000);
    StoreWord<unsigned>(self,0x68,0);
    StoreWord<unsigned>(self,0x6c,0);
    self->field_70=0;
    self->steeringIdentity=nullptr;
    static_cast<volatile unsigned char&>(CurrentDriveCameraState().primaryBlendActive)=0;
    static_cast<volatile unsigned char&>(CurrentDriveCameraState().secondaryBlendActive)=0;
    const auto pulse=Parameters(parameters)->initialPulse;
    state.stage=3;
    if(pulse!=0) {
        static_cast<volatile unsigned char&>(CurrentDriveCameraState().primaryBlendActive)=1;
        StoreWord<unsigned>(self,0x6c,0x3f800000);
        Global<unsigned>(NFS_AT(cameraDriveBlendTime))=0x40000000;
        StoreWord<unsigned>(self,0x68,0x3e99999a);
    }
}
void InitializeAttachments(Construction& state) {
    using Allocate=void* NFS_THISCALL(void*,unsigned,unsigned);
    state.rawBlock=::nfs::memory::FastMemAlloc(::nfs::memory::kFastMem,0x14,nullptr);
    state.stage=4;
    auto* const node=static_cast<DriveAttachments*>(state.rawBlock);
    if(node!=nullptr) {
        node->vtable=NFS_AT(attachmentObserverBaseDispatch);
        node->children.head=static_cast<containers::RingLinks*>(containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode)));
        node->children.size=0;
        node->holder=reinterpret_cast<unsigned char*>(state.self)+0x18;
    }
    PublishAndSubscribe(&state,node);
}
void SelectInitialFlag(Construction& state) {
    state.heldParameters=state.arguments->parameters;
    void* const source=Parameters(state.heldParameters)->kindSource;
    state.flag=0;
    if(source!=nullptr) {
        using Query=void* NFS_THISCALL(void*);
        void* const kind=Slot<Query>(source,0x14)(source);
        if(kind!=nullptr && At<int>(kind,0xc)==0xe)
            state.flag=NFS_OBJ(iceManagerStorage,.field_72);
    }
}
void InitializeMover(Construction& state) {
    CDActionDrive* const self=state.self;
    using Make=void* NFS_THISCALL(void*,int);
    state.rawBlock = ::nfs::memory::runtime::Allocate(0x120);
    state.stage=5;
    DriveMoverPrefix* built=nullptr;
    if(state.rawBlock!=nullptr)
        built=static_cast<DriveMoverPrefix*>(CodeAt<Make>(0x004716a0)(state.rawBlock,0));
    state.stage=3;
    self->mover=built;
    if(self->field_6c>NFS_OBJ(sharedFloatZero)) {
        // Opaque preserves the original missing-mover write, without a new guard.
        At<float>(Opaque(built),0xc4)=static_cast<float>(
            static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface,.unity))-
            Wide(self->field_6c)*NFS_OBJ(rdata_00894678,.field_00));
    }
    self->AcquireCar();
}
void InitializeFollowFrame(Construction& state) {
    CDActionDrive* const self=state.self;
    if(self->field_38==nullptr) return;
    alignas(16) float matrix[16];
    math::CopyMatrix4x4_444fe0(matrix,self->field_38);
    void* const body=self->field_4c;
    if(body!=nullptr) {
        using Find=void* NFS_THISCALL(void*,unsigned);
        using Query=void* NFS_THISCALL(void*);
        using Seat=void NFS_THISCALL(void*,float*,int);
        void* const found=Named<Find>(&stl::SortedFindValue8)(At<void*>(body,4),CodeAddress(0x004039c0));
        if(found!=nullptr) {
            void* const object=self->field_4c;
            void* const vehicle=Slot<Query>(object,4)(object);
            void* const rigid=Slot<Query>(vehicle,0x54)(vehicle);
            const unsigned* const spot=static_cast<const unsigned*>(Slot<Query>(found,0x3c)(found));
            float position[3];
            __builtin_memcpy(position,spot,sizeof(position));
            Slot<Seat>(rigid,0xa0)(rigid,position,0);
            const float* const offset=static_cast<const float*>(Slot<Query>(rigid,0x20)(rigid));
            const long double x=Wide(position[0])+offset[0];
            // Native refreshes EDI parameters after the seat/offset callbacks.
            state.heldParameters=state.arguments->parameters;
            volatile float roundedX=static_cast<float>(x);
            const long double y=Wide(position[1])+offset[1];
            volatile float roundedY=static_cast<float>(y);
            matrix[12]=static_cast<float>(Wide(position[2])+offset[2]);
            matrix[13]=-roundedX;
            matrix[14]=roundedY;
        }
    }
    const volatile float zero=0.0f;
    UpdateMoverRaw(self,&zero,matrix);
}
void ConstructBody(void* raw) {
    auto& state=*static_cast<Construction*>(raw);
    CDActionDrive* const self=state.self;
    using One=void NFS_THISCALL(void*,void*);
    using Plain=void NFS_THISCALL(void*);
    CodeAt<One>(0x005d8660)(reinterpret_cast<unsigned char*>(self)+4,nullptr);
    self->vtable=NFS_AT(cameraDirectorActionDispatch);
    InitializeHolder(&state);
    self->holderTable=NFS_AT(registeredInterfaceBaseDispatch);
    state.stage=1;
    self->listenerTable=NFS_AT(sharedBaseCollisionListenerTable);
    CodeAt<Plain>(0x0047b980)(reinterpret_cast<unsigned char*>(self)+0x28);
    self->pairTable=::nfs::camera::interface_tables::kActionMotion.Address();
    InitializeReference(&state);
    InitializeScalarState(state);
    InitializeAttachments(state);
    SelectInitialFlag(state);
    InitializeMover(state);
    InitializeFollowFrame(state);
    state.rawBlock = ::nfs::memory::runtime::Allocate(0xf0);
    state.stage=6;
    void* action=nullptr;
    if(state.rawBlock!=nullptr) action=BuildAction(&state);
    state.rawBlock=PublishActionAndAllocateHelper(&state,action);
    state.stage=7;
    auto* const helper=static_cast<unsigned char*>(state.rawBlock);
    if(helper!=nullptr) {
        DriveMoverPrefix* const carried=self->mover;
        CodeAt<void NFS_THISCALL(void*,int,int)>(0x00470890)(helper,3,5);
        At<unsigned>(helper,0)=::nfs::camera::interface_tables::kRearviewMirror.Address();
        At<void*>(helper,0x80)=carried;
        if(NFS_OBJ(viewStatePublicationGate)==0) At<unsigned>(At<void*>(helper,0x1c),0x2b0)=0;
    }
    self->helper=helper;
    state.stage=-1;
}
struct Destruction { CDActionDrive* self; int stage; };
void ReleaseDestructionCredit(void* raw) {
    auto& state=*static_cast<Destruction*>(raw);
    const int credit=state.stage--;
    CDActionDrive* const self=state.self;
    using Member=void NFS_THISCALL(void*);
    switch(credit) {
    case 3: self->Reference().Destroy(); break;
    case 2:
        CameraActionMotionState::Destroy(self ? reinterpret_cast<CameraActionMotionState*>(
            const_cast<unsigned*>(&self->pairTable)) : nullptr);
        break;
    case 1: CodeAt<Member>(0x00468400)(self ? reinterpret_cast<unsigned char*>(self)+0x18 : nullptr); break;
    case 0: CodeAt<Member>(0x004706d0)(self); break;
    }
}
void UnwindDestruction(void* raw) {
    auto& state=*static_cast<Destruction*>(raw);
    while(state.stage>=0)
        platform::RunWithRuntimeCleanup(ReleaseDestructionCredit,UnwindDestruction,&state);
}
void DestroyBody(void* raw) {
    auto& state=*static_cast<Destruction*>(raw);
    CDActionDrive* const self=state.self;
    self->vtable=::nfs::camera::interface_tables::kDrive.Address();
    self->holderTable=::nfs::camera::interface_tables::kDriveHolder.Address();
    self->listenerTable=::nfs::camera::interface_tables::kDriveListener.Address();
    self->pairTable=::nfs::camera::interface_tables::kDrivePair.Address();
    const unsigned handler=self->subscription;
    state.stage=3;
    if(handler) message::Unsubscribe(handler);
    using Detach=void NFS_THISCALL(void*,void*);
    void* const owner=self->field_44;
    if(owner) CodeAt<Detach>(0x006fc060)(self->attachments,owner);
    void* const car=self->field_4c;
    if(car) CodeAt<Detach>(0x006fc060)(self->attachments,car);
    using Delete=void NFS_THISCALL(void*,int);
    void* const helper=self->helper;
    if(helper) Slot<Delete>(helper,4)(helper,1);
    void* const action=self->field_28;
    if(action) Slot<Delete>(action,4)(action,1);
    DriveMoverPrefix* const mover=self->mover;
    if(mover) {
        reinterpret_cast<attrib::CameraAnchor*>(mover)->Destroy();
        ::nfs::memory::runtime::Release(mover);
    }
    void* const attachments=self->attachments;
    if(attachments) Slot<Delete>(attachments,0)(attachments,1);
    CodeAt<void(void*)>(0x006f8180)(reinterpret_cast<unsigned char*>(self)+0x20);
    state.stage=2;
    self->Reference().Destroy();
    self->pairTable=::nfs::camera::interface_tables::kActionMotion.Address();
    CodeAt<void NFS_THISCALL(void*)>(0x0047bdd0)(reinterpret_cast<unsigned char*>(self)+0x28);
    self->holderTable=NFS_AT(sharedUnitAndBaseInterface,4);
    state.stage=0;
    CodeAt<void NFS_THISCALL(void*,void*)>(0x005d5a50)(self->holderList,reinterpret_cast<unsigned char*>(self)+0x18);
    state.stage=-1;
    self->vtable=NFS_AT(cameraDirectorActionDispatch);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(reinterpret_cast<unsigned char*>(self)+4);
}
} // namespace

world::WorldConnectionReference& CDActionDrive::Reference() {
    return *reinterpret_cast<world::WorldConnectionReference*>(reinterpret_cast<unsigned>(this)+0x34);
}
CDActionDrive* CDActionDrive::ConstructArguments(CDActionDrive* self, const volatile DriveConstructionArguments& arguments) {
    Construction state{self,&arguments,-1,nullptr,nullptr,0};
    platform::RunWithRuntimeCleanup(ConstructBody,UnwindConstruction,&state);
    return self;
}
void CDActionDrive::Destroy(CDActionDrive* self) {
    Destruction state{self,-1};
    platform::RunWithRuntimeCleanup(DestroyBody,UnwindDestruction,&state);
}
void CDActionDrive::UpdateArguments(const volatile float& dt) {
    if(!BeginFrame(this,dt)) return;
    FindNearbyCars(this);
    UpdateSteering(this);
    UpdateBlendsAndMode(this,dt);
    if(field_38==nullptr) return;
    float frame[16];
    BeginFollowFrame(this,frame);
    UpdateFollowSurface(this,frame);
    UpdateTelemetry(this);
    UpdateMoverState(this,dt,frame);
    UpdateImpactShake(this,dt);
}
void CDActionDrive::Reset() {
    StoreWord<unsigned>(this,0x50,0);
    StoreWord<unsigned>(this,0x58,0);
    StoreWord<unsigned>(this,0x5c,0);
    StoreWord<unsigned>(this,0x60,0);
    StoreWord<unsigned>(this,0x68,0);
    StoreWord<unsigned>(this,0x6c,0);
    field_70=0;
    steeringIdentity=nullptr;
}
unsigned CDActionDrive::GetMover() const { return reinterpret_cast<unsigned>(field_28); }
void CDActionDrive::ReleaseCar(CDActionDrive* self) {
    void* const block=self ? reinterpret_cast<unsigned char*>(self)+0x20 : nullptr;
    sim::SimulationDispatcher::RemoveObjectListener(reinterpret_cast<unsigned>(block),self->field_4c);
    if(self->field_38) self->Reference().Rebind(0);
    DriveMoverPrefix* const mover=self->mover;
    if(mover) mover->referenceId=0;
    self->field_4c=nullptr;
}
void CDActionDrive::ForgetArguments(void* const volatile& actualTarget) {
    // 472400 holds original S4 in EDX across both field decisions.
    void* const target=actualTarget;
    void* const first=field_44;
    bool firstMatches=target==nullptr && first==nullptr;
    if(target!=nullptr && first!=nullptr) {
        const unsigned targetKey=At<unsigned>(target,4);
        const unsigned firstKey=At<unsigned>(first,4);
        firstMatches=targetKey==firstKey;
    }
    if(firstMatches) field_44=nullptr;
    void* const second=field_4c;
    bool secondMatches=target==nullptr && second==nullptr;
    if(target!=nullptr && second!=nullptr) {
        const unsigned secondKey=At<unsigned>(second,4);
        const unsigned targetKey=At<unsigned>(target,4);
        secondMatches=targetKey==secondKey;
    }
    if(secondMatches) ReleaseCar(this);
}

extern "C" CDActionDrive* NFS_THISCALL DriveConstructArguments(CDActionDrive* self, const volatile DriveConstructionArguments& arguments) {
    return CDActionDrive::ConstructArguments(self,arguments);
}
extern "C" void NFS_THISCALL DriveUpdateArguments(CDActionDrive* self, const volatile float& delta) { self->UpdateArguments(delta); }
extern "C" void NFS_THISCALL DriveForgetArguments(CDActionDrive* self, void* const volatile& target) { self->ForgetArguments(target); }

using AcquireCarFn = void* NFS_THISCALL(void* self);
using AcquireKeyFn = unsigned NFS_THISCALL(void* self);
using AcquireHoldFn = void NFS_THISCALL(void* self, void* car);
using AcquireSetFn = void NFS_THISCALL(void* self, unsigned key);
using AcquireFindFn = void* NFS_THISCALL(void* list, unsigned id);
using AcquireFetchFn = unsigned char NFS_THISCALL(void* self, void** out);
using AcquireTimeFn = long double NFS_THISCALL(void* self);
    // 0x004725D0 (CDActionDrive::AquireCar in the reference map). Thiscall, no
// stack words, `ret`. The first half is AquireCar_473ac0's with the owner at
// +0x44, the held car at +0x4C, the reference at +0x34 and the camera anchor
// at +0x30, and one step more: the found car is added as a collision
// listener of the object at +0x20 (0x006FBEA0, name 0x00894C20) before it is
// named to the anchor. Then the car's slot +0x54 is asked for its position
// (slot +0x48, three floats), which goes to the anchor's +0x30..+0x38 -- the
// first word by `mov`, the other two through the coprocessor -- and, when
// the car has a timing (0x0040E440), its slot +0x1C goes, narrowed, to the
// anchor's +0x14 and its slot +0x04 to +0x74 of this object.
using AcquirePlaceFn = void* NFS_THISCALL(void* self);
using AcquirePositionFn = void NFS_THISCALL(void* self, float* position);
using AcquireRecordFn = void* NFS_THISCALL(void* self);
using AcquireHashFn = unsigned(const char* text);
using AcquireWordFn = unsigned NFS_THISCALL(void* self);

void CDActionDrive::AcquireCar() {
    void* const self=this;
    auto* const drive = static_cast<CDActionDrive*>(self);
    void* const owner = drive->field_44;
    if (owner == nullptr) {
        return;
    }
    void* const held = drive->field_4c;
    void* const offered = Slot<AcquireCarFn>(owner, 0x4)(owner);
    const bool same = offered != nullptr
        ? held != nullptr && At<unsigned>(offered, 0x4) == At<unsigned>(held, 0x4)
        : held == nullptr;
    void* const holder = static_cast<unsigned char*>(self) + 0x18;
    if (!same && drive->field_4c != nullptr) {
        Slot<AcquireHoldFn>(holder, 0x8)(holder, drive->field_4c);
        drive->field_4c = nullptr;
    }
    if (drive->field_4c != nullptr) {
        return;
    }
    void* const again = drive->field_44;
    void* const car = Slot<AcquireCarFn>(again, 0x4)(again);
    if (car == nullptr) {
        return;
    }
    unsigned char* const reference = static_cast<unsigned char*>(self) + 0x34;
    drive->Reference().Rebind(Slot<AcquireKeyFn>(car, 0x70)(car));
    if (At<void*>(reference, 0x4) == nullptr) {
        return;
    }
    drive->field_4c =
        ::nfs::Named<AcquireFindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(car, 0x4),
                                         CodeAddress(0x004040e0u));
    if (drive->field_4c == nullptr) {
        return;
    }
    Slot<AcquireHoldFn>(holder, 0x4)(holder, drive->field_4c);
    ::nfs::sim::CollisionEvents::AddListener(
        static_cast<unsigned char*>(self) + 0x20, drive->field_4c,
        reinterpret_cast<const char*>(NFS_AT(rdata_00894C1C, __builtin_offsetof(::nfs::copy::Rdata_00894C1C, field_04))));
    void* const found = drive->field_4c;
    void* const record = Slot<AcquireRecordFn>(found, 0x48)(found);
    const char* name = At<const char*>(At<void*>(record, 0x8), 0x1c);
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    const unsigned modelKey=::nfs::Named<AcquireHashFn>(&::nfs::str::Hash)(name);
    // The hash callback can replace +30; sample it only after the callback.
    DriveMoverPrefix* const modelMover=drive->mover;
    ::nfs::Named<AcquireSetFn>(&::nfs::sweep06::CameraAnchor_SetModel)(modelMover,modelKey);
    drive->mover->referenceId = drive->referenceId;
    void* const place = Slot<AcquirePlaceFn>(car, 0x54)(car);
    alignas(4) unsigned char position[12];
    Slot<AcquirePositionFn>(place, 0x48)(place,
                                       reinterpret_cast<float*>(position));
    PublishAcquiredPosition(drive,position);
    void* timing = nullptr;
    if (::nfs::Named<AcquireFetchFn>(&::nfs::sim::RegisteredInterface::FindNative<::nfs::sim::RegisteredInterface::Kind::Transmission>)(drive->field_4c, &timing) !=
        0) {
        PublishTiming(drive,timing);
    }
}

// 0x00484140: native4 entry; flags are held by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL CDActionDrive::Delete(void* storage, unsigned flags) {
    CDActionDrive::Destroy(static_cast<CDActionDrive*>(storage));
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x7c, nullptr);
    }
    return storage;
}


unsigned NFS_THISCALL CDActionDriveAttachmentListEntry(const void* holder) {
    static_assert(offsetof(CDActionDrive, attachments) -
        offsetof(CDActionDrive, holderTable) == 0x30);
    static_assert(offsetof(DriveAttachments, children) == 4);
    const auto* action = reinterpret_cast<const CDActionDrive*>(
        static_cast<const unsigned char*>(holder) - offsetof(CDActionDrive, holderTable));
    return reinterpret_cast<unsigned>(action->attachments) + offsetof(DriveAttachments, children);
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00481250, nfs::camera::CDActionDriveAttachmentListEntry);
NFS_DIAGNOSTIC_CODE(0x00481250, nfs::camera::CDActionDriveAttachmentListEntry);

NFS_BIND_CODE(0x00484140, nfs::camera::CDActionDrive::Delete);
NFS_DIAGNOSTIC_CODE(0x00484140, nfs::camera::CDActionDrive::Delete);

NFS_BIND_CODE(0x00481260, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionDrive::Delete>);
NFS_DIAGNOSTIC_CODE(0x00481260, nfs::camera::DeleteCameraActionFromInterface<0x18u, &nfs::camera::CDActionDrive::Delete>);
NFS_BIND_CODE(0x00481270, nfs::camera::DeleteCameraActionFromInterface<0x24u, &nfs::camera::CDActionDrive::Delete>);
NFS_DIAGNOSTIC_CODE(0x00481270, nfs::camera::DeleteCameraActionFromInterface<0x24u, &nfs::camera::CDActionDrive::Delete>);
