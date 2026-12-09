#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/text_tokens.h"
#include "core/original_data/shared/legacy_aspect_ratio.h"
#include "game/sim/cinematic_storage.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/camera/controllers/camera_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/trackpathmanager.h"
#include "core/original_data/location.h"
#include "game/camera/controllers/camera_track_car_moment.h"
#include "game/camera/controllers/camera_arc_clearance.h"
#include "game/camera/controllers/cameraai_director.h"
#include "game/camera/controllers/camera_moment_messages.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
long double LengthOf_410180(const float*);
float LargerThenCapped(float, float, float);
}
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::sweep06 {
void* NFS_THISCALL UCrc32_UCrc32(void*, const char*);
}
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void*);
}
namespace nfs::sweep28 {
void NFS_STDCALL NotifyIfBeyond_70a6e0(float, float);
}
namespace nfs::world {
void* NFS_THISCALL TrackPathManager_FindZone(void*, const float*, int, void*);
}
namespace nfs::camera {
unsigned char Allows_469e30();
template<unsigned Offset, auto Constant>
unsigned NFS_THISCALL GreaterThanConstant(void*);

namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(object) + offset);
}
struct SpecialCarInterface;
struct SpecialCarCallbacks {
    unsigned char unk00[0x30];
    int NFS_THISCALL (*special)(SpecialCarInterface*);
};
struct SpecialCarInterface {
    const SpecialCarCallbacks* volatile callbacks;
};

// Retain the provider's ST0 reply until this caller's own FST/FCOMP. A C++
// float-return call could insert an additional F32 rounding before that pair.
__attribute__((naked, noipa))
long double CallClearance(TrackMomentCar*, volatile float*, volatile float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "pushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\tpushl $0x40400000\n\tpushl 8(%%ebp)\n\t"
        "movl 12(%%ebp),%%eax\n\tmovl $0,(%%eax)\n\t"
        "movl 16(%%ebp),%%eax\n\tmovl $0,(%%eax)\n\t"
        "call %P[call]\n\taddl $16,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [call] "i" (&MeasureCameraArcClearance) : "memory");
}
__attribute__((naked, noipa)) long double CallClamp(unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "pushl $0x40800000\n\tpushl $0x3f800000\n\tpushl 8(%%ebp)\n\t"
        "call %P[call]\n\taddl $12,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [call] "i" (&math::LargerThenCapped) : "memory");
}
// The provider takes two F32 words, but this caller must transport their
// payloads without evaluating them as C++ floats (native 47A1E8..47A1F2).
typedef unsigned RawArcWord __attribute__((may_alias));
__attribute__((naked, noipa)) void NotifyArcWords(unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "pushl 12(%%ebp)\n\tpushl 8(%%ebp)\n\tcall %P[notify]\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [notify] "i" (&sweep28::NotifyIfBeyond_70a6e0) : "memory");
}
unsigned StoreAndCompare(long double value, volatile float& rounded,
                         const volatile float& boundary) {
    unsigned short status;
    asm volatile("fldt %[value]\n\tfsts %[rounded]\n\tfcomps %[boundary]\n\tfnstsw %%ax"
        : "=a" (status), [rounded] "=m" (rounded)
        : [value] "m" (value), [boundary] "m" (boundary) : "st", "memory");
    return status;
}
unsigned Compare(const volatile float& value, const volatile float& boundary) {
    unsigned short status;
    asm volatile("flds %[value]\n\tfcomps %[boundary]\n\tfnstsw %%ax"
        : "=a" (status) : [value] "m" (value), [boundary] "m" (boundary)
        : "st", "memory");
    return status;
}
bool Below(unsigned status) { return (status & 0x0500u) == 0x0100u; }
bool Above(unsigned status) { return (status & 0x4100u) == 0; }

void MakeTrackPoint(const float* position, float* point) {
    // Z is transported as a word; only X and Y pass through x87.
    asm volatile(
        "flds 0(%[position])\n\tfchs\n\tflds 4(%[position])\n\t"
        "movl 8(%[position]),%%eax\n\tfxch %%st(1)\n\t"
        "fstps 4(%[point])\n\tfstps 8(%[point])\n\tmovl %%eax,0(%[point])"
        : : [position] "r" (position), [point] "r" (point)
        : "eax", "st", "st(1)", "memory");
}
__attribute__((noipa)) void SubmitIncoming(TrackMomentCar* const volatile* actualCar) {
    CameraTrackCarMoment::SubmitArguments(*actualCar);
}
} // namespace

void CameraTrackCarMoment::SubmitArguments(TrackMomentCar* const volatile& actualCar) {
    if (NFS_OBJ(iceManagerStorage, .field_28) > 0) return;
    if (Allows_469e30() == 0) return;
    if (Global<const volatile int>(::nfs::sim::CinematicDirectorAddress()) != 0) return;

    CameraTrackCarMoment attempt(actualCar);
    if (!attempt.ResolveDirector() || !attempt.MeasureMotion() ||
        !attempt.MeasureClearance()) return;
    if (attempt.CanRaiseMoment()) attempt.SubmitMoment();
    attempt.ReportArc();
}

bool CameraTrackCarMoment::ResolveDirector() {
    auto* const found = static_cast<SpecialCarInterface*>(stl::SortedFindValue8(
        car->interfaces, CodeAddress(0x004040e0u)));
    if (found != nullptr && found->callbacks->special(found) == 1) return false;
    director = CameraRegistry::FindForTargetEntry(
        car->callbacks->directorKey(car));
    if (director == nullptr ||
        GreaterThanConstant<0x2b8u, NFS_COPY_LOCATION(sharedFloatZero)>(director) != 0) return false;
    return static_cast<const volatile unsigned char&>(CurrentDriveCameraState().secondaryBlendActive) == 0;
}

bool CameraTrackCarMoment::MeasureMotion() {
    float velocity[4];
    car->callbacks->velocity(car, velocity);
    const unsigned status = StoreAndCompare(math::LengthOf_410180(velocity), speed,
        Global<const volatile float>(NFS_AT(sharedCameraAndMathFloat10)));
    // Native accepts equal, greater, and unordered; only ordered less exits.
    if (Below(status)) return false;
    const float* const position = car->callbacks->position(car);
    float point[3];
    MakeTrackPoint(position, point);
    zoneKind = world::TrackPathManager_FindZone(
        &::nfs::world::TrackPathManager::Get(), point, 0xc, nullptr) != nullptr;
    return true;
}

bool CameraTrackCarMoment::MeasureClearance() {
    const unsigned status = StoreAndCompare(CallClearance(car, &peak, &reached),
        clearance, Global<const volatile float>(NFS_AT(rdata_00895014)));
    return Below(status) &&
        Below(Compare(peak, Global<const volatile float>(NFS_AT(rdata_00895014)))) &&
        Below(Compare(reached, Global<const volatile float>(NFS_AT(rdata_00895010)))) &&
        Above(Compare(clearance, Global<const volatile float>(NFS_AT(sharedUnitAndBaseInterface))));
}

bool CameraTrackCarMoment::CanRaiseMoment() const {
    const volatile float* const peakLimits =
        nfs::OpaqueAt<const volatile float>(NFS_AT(rdata_00894658));
    if (!Above(Compare(peak, peakLimits[zoneKind]))) return false;
    const volatile float* const distanceLimits =
        nfs::OpaqueAt<const volatile float>(NFS_AT(rdata_00894660));
    unsigned short status;
    asm volatile("flds %[reached]\n\tfmuls %[speed]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "=a" (status)
        : [reached] "m" (reached), [speed] "m" (speed),
          [limit] "m" (distanceLimits[zoneKind]) : "st", "memory");
    return Above(status);
}

void CameraTrackCarMoment::SubmitMoment() {
    SendCameraDirectorShot(director->slot,
        reinterpret_cast<const char*>(NFS_AT(rdata_00894FE8)));
    // SendShot may change the clearance outputs through retained pointers.
    float doubled;
    asm volatile("flds %[reached]\n\tfadd %%st(0),%%st\n\tfstps %[doubled]"
        : [doubled] "=m" (doubled) : [reached] "m" (reached) : "st", "memory");
    const long double clamped = CallClamp(__builtin_bit_cast(unsigned, doubled));
    asm volatile("fldt %[clamped]\n\tfmuls %[factor]\n\tfstps %[countdown]"
        : [countdown] "=m" (director->shotCountdown)
        : [clamped] "m" (clamped),
          [factor] "m" (Global<const volatile float>(NFS_AT(legacyFourThreeAspectRatio)))
        : "st", "memory");

    volatile unsigned stream;
    sweep06::UCrc32_UCrc32(const_cast<unsigned*>(&stream),
        reinterpret_cast<const char*>(NFS_AT(momentStreamEventToken)));
    const unsigned x = ::nfs::math::vectorConstants.ReadZeroWord(0);
    const unsigned y = ::nfs::math::vectorConstants.ReadZeroWord(1);
    const unsigned z = ::nfs::math::vectorConstants.ReadZeroWord(2);
    const unsigned w = ::nfs::math::vectorConstants.ReadZeroWord(3);
    GamePlayMomentMessage storage;
    auto* const message = static_cast<GamePlayMomentMessage*>(ConstructGamePlayMoment(
        &storage, x, y, z, w, x, y, z, w, x, y, z, w, 0u, 0xa3447e3fu));
    message->subject = stream;
    frontend::Hermes_Message_Deliver(message);
}

void CameraTrackCarMoment::ReportArc() {
    void* const world = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (world != nullptr && Field<void* volatile>(world, 0x204u) != nullptr) {
        const unsigned second = *reinterpret_cast<const volatile RawArcWord*>(&reached);
        const unsigned first = *reinterpret_cast<const volatile RawArcWord*>(&peak);
        NotifyArcWords(first, second);
    }
}

// 479F80: cdecl one-word packet; the borrowed pointer is read after Allows.
__attribute__((naked, noipa)) void TrackCarMoment(TrackMomentCar*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[submit]\n\taddl $4,%%esp\n\t"
        "leave\n\t.cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret\n\t"
        : : [submit] "i" (&SubmitIncoming) : "memory");
}
} // namespace nfs::camera

NFS_BIND_CODE(0x00479f80, nfs::camera::TrackCarMoment);
NFS_DIAGNOSTIC_CODE(0x00479f80, nfs::camera::TrackCarMoment);
