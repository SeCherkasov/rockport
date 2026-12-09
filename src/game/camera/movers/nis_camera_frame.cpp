#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/view_state_publication_gate.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/runtime/flow/manager.h"
#include "game/sim/cinematic_storage.h"
#include "game/camera/controllers/camera_frame_state.h"
#include "game/render/postprocess/motion_blur_permission.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/vectors/vector_transform.h"
#include "game/camera/controllers/camera_eye_placement.h"
#include "game/camera/controllers/camera_ground_settler.h"
#include "game/camera/controllers/ice_manager.h"
#include "core/fill.h"
#include "game/math/matrices/matrix.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/x87.h"
#include "game/camera/movers/nis_camera_mover.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::math {
void* Identity_4450c0(void* matrix);;
using Identity_4450c0Fn = void*(void* matrix);;
}  // namespace nfs::math
namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);;
using Shuffle_45ecf0Fn = void(void* a, void* b, void* c);;
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float TwoPowSixths(float index);;
using TwoPowSixthsFn = float(float index);;
}  // namespace nfs::math

namespace nfs::camera {
void NFS_THISCALL Clear_469210(void* self);;
using Clear_469210Fn = void NFS_THISCALL(void* self);;
}  // namespace nfs::camera
namespace nfs::math {
void ComposeTransform(void* result, const void* rows, const float* translation);;
using ComposeTransformFn = void(void* result, const void* rows, const float* translation);;
void QuaternionToAffine_471960(void* result, const void* quaternion);;
using QuaternionToAffine_471960Fn = void(void* result, const void* quaternion);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
int Modulo_469330(int value, int modulus);
void NFS_THISCALL SampleSlot84_46dd10(void* self, float* result, float t);
void NFS_THISCALL SampleSlot88_46ddd0(void* self, float* result, float t);
}  // namespace nfs::camera
namespace nfs::math {
long double Distance3(const float* a, const float* b);
void CopyMatrix4x4_444fe0(void* destination, const void* source);
void CrossIntoFirst(float* result, const float* left, const float* right);
void LerpThree(float* result, const float* from, const float* to, float fraction);
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::world {
long double NFS_THISCALL Progress_47b030(void* self);
}  // namespace nfs::world



// NIS camera shot evaluation and publication, native482EC0.
namespace nfs::camera {
namespace {

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(At<void*>(object, 0), offset);
}

}  // namespace

// 0x0046D800 (camera/viewframe.cpp): the look-at frame; aim in eax, result
// in esi, eye in edi, one cdecl word (the roll from _ftol), bare `ret`.
NFS_PASS_EAX_ESI_EDI_CDECL_R(1, void, BuildViewFrame_482ec0Call,
                             ([[maybe_unused]] int roll,
                              [[maybe_unused]] const float* aim,
                              [[maybe_unused]] float* result,
                              [[maybe_unused]] const float* eye),
                             0x0046d800u)

namespace {

// 0x0064B680 (init/gameflow.cpp): IsPaused; ecx is the manager at 0x00925E70
// and is not read; answer in al.
using Paused482ec0Fn = bool NFS_THISCALL(void* manager);
// Slots +0x48 and +0x30 of the world and of its view: thiscall, no words.
using View482ec0Fn = void* NFS_THISCALL(void* object);
// 0x00444FE0 (math/copymatrix4x4.cpp): cdecl, destination, source.
using CopyMatrix482ec0Fn = void(void* destination, const void* source);
// 0x0047B030 and 0x0047B3A0 (camera/camerahelpers2.cpp): the NIS progress,
// thiscall, no words, answer in st(0).
using Progress482ec0Fn = long double NFS_THISCALL(void* self);
// 0x00460BF0 bStringHash, cdecl, one word, answer in eax.
using Hash482ec0Fn = unsigned(const char* text);
// 0x00460CA0 bStrNCpy, cdecl, three words.
using Copy482ec0Fn = char* (char* destination, const char* source, int count);
// 0x0046DD10 / 0x0046DDD0: thiscall, `ret 0x8`, result and t.
using Sample482ec0Fn = void NFS_THISCALL(void* self, float* result, float t);
// 0x004696C0 (math/geom5.cpp): cdecl, result, from, to, fraction.
using Lerp482ec0Fn = void(float* result, const float* from, const float* to,
                          float fraction);
// 0x00469760: cdecl identity matrix.
using Identity482ec0Fn = void* (float* matrix);
// 0x0045F490 bNormalize: cdecl, result, source.
using Normalise482ec0Fn = void(float* result, const float* source);
// 0x0045F7C0 bCross: cdecl, result, left, right.
using Cross482ec0Fn = void(float* result, const float* left,
                           const float* right);
// 0x00466A60 bCopy: cdecl, result, rows, translation.
using Compose482ec0Fn = void(float* result, const void* rows,
                             const float* translation);
// 0x0045ED20 (jmp 0x006BD940) and 0x0045ECF0 bMulMatrix: cdecl, three words.
// 0x0046A480 (camera/spreadthreefields.cpp): thiscall, `ret 0xc`; the three
// words
// are copied as integers by the original.
using Write482ec0Fn = void NFS_THISCALL(void* self, unsigned a, unsigned b,
                                        unsigned c);
// 0x0046C380 (camera/stepthreecurves.cpp): thiscall, `ret 0xc`.
using Step482ec0Fn = void NFS_THISCALL(void* self, float step, unsigned b,
                                       unsigned c);
// 0x004693F0 (math/geom8.cpp): cdecl, value, low, high.
using Clamp482ec0Fn = void(float* value, const void* low, const void* high);
// 0x0046DE90 (math/fields.cpp): thiscall, one word, answer in st(0).
using Curve482ec0Fn = long double NFS_THISCALL(void* self, float t);
// 0x00478290 (camera/findbyhash.cpp): thiscall, one word, answer in eax.
using Find482ec0Fn = void* NFS_THISCALL(void* self, unsigned hash);
// 0x00469330: cdecl, value and count, the value wrapped into [0, count).
using Wrap482ec0Fn = int(int value, int count);
// 0x004699D0 (camera/gameplay.cpp): thiscall, one word, answer in eax.
using Element482ec0Fn = float* NFS_THISCALL(void* self, int index);
// 0x00469210: thiscall, no words, clears sixteen words at ecx.
using Clear482ec0Fn = void NFS_THISCALL(float* matrix);
// 0x00471960 (math/quaterniontoaffine.cpp): cdecl, result, quaternion.
using Quaternion482ec0Fn = void(float* result, const float* quaternion);
// 0x0046D5E0 (world/scalebycotangent.cpp): cdecl, the whole eax pushed, the
// low word read; answer in st(0).
using Cotangent482ec0Fn = long double(unsigned angle);
// 0x0046D680 (math/curve.cpp): cdecl, one float, answer in st(0).
using PowSixths482ec0Fn = float(float index);
// 0x0045F340 bDistBetween: cdecl, two words, answer in st(0).
using Distance482ec0Fn = long double(const float* a, const float* b);
// 0x004700D0 (math/framedeltas.cpp): thiscall, `ret 0x8`.
using Publish482ec0Fn = void NFS_THISCALL(void* self, const float* frame,
                                          float step);

}  // namespace

struct NISCameraMover::Frame {
    void* target;
    unsigned char kindThree;
    float lens[16];
    float progress, t, scale;
    float eye[4], aim[4];
    float frame[16], view[16];
    int playing;
    float amplitude, frequency;
};

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) bool NISCameraMover::SampleShot(Frame& shot, volatile float& step) {
    void* const self = this;
    void*& target = shot.target;
    unsigned char& kindThree = shot.kindThree;
    float& progress = shot.progress;
    float& t = shot.t;
    float& scale = shot.scale;
    float* const lens = shot.lens;
    float* const eye = shot.eye;

    static_assert(offsetof(Frame, aim) == offsetof(Frame, eye) + 16);
    // Keep the first numeric gate ahead of every read of the incoming step.
    // The +m formal is a compiler barrier; the original never writes it.
    int pausedSlot;

    unsigned queryPaused;
    asm volatile("movzbl " NFS_ASM_AT(iceManagerStorage, +0x78, 0x008ee398) ", %%eax\n\t"
                 "movl %%eax, %[paused]\n\t"
                 "fildl %[paused]\n\t"
                 "movl " NFS_ASM_AT(iceManagerStorage, +0x24, 0x008ee344) ", %%edx\n\t"
                 "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fucompp\n\t"
                 "movl %%edx, %[target]\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x44, %%ah\n\t"
                 "setnp %%al\n\t"
                 "movzbl %%al, %%eax"
                 : "=&a"(queryPaused), [paused] "=m"(pausedSlot),
                   [target] "=m"(target), [step] "+m"(step)
                 :
                 : "edx", "cc", "memory", "st", "st(1)");
    if (queryPaused != 0 &&
        ::nfs::CodeAt<Paused482ec0Fn>(0x0064b680u)(
            reinterpret_cast<void*>(NFS_AT(publishedGameFlow)))) {
        return false;
    }

    // 0x482F0B..0x482F3B: [esp+0x1b] and the clear of 0x009110A0.
    kindThree = 0;
    if (target != nullptr) {
        void* const kind = At<void*>(target, 0x8);
        if (kind != nullptr && At<int>(kind, 0x4) == 3) {
            kindThree = 1;
        }
        if (kind == nullptr || At<int>(kind, 0x4) != 2) {
            ::nfs::camera::CurrentCameraTrackDisplayState().directionFlip = 0;
        }
    }

    obstructed = 0;
    PrepareNISCameraCut(this, 0, 0);

    // The original identity is sixteen raw DWORD stores, with no x87 use.

    asm volatile(
                 "movl $0x3f800000, 0(%[lens])\n\t"
                 "movl $0, 4(%[lens])\n\t"
                 "movl $0, 8(%[lens])\n\t"
                 "movl $0, 12(%[lens])\n\t"
                 "movl $0, 16(%[lens])\n\t"
                 "movl $0x3f800000, 20(%[lens])\n\t"
                 "movl $0, 24(%[lens])\n\t"
                 "movl $0, 28(%[lens])\n\t"
                 "movl $0, 32(%[lens])\n\t"
                 "movl $0, 36(%[lens])\n\t"
                 "movl $0x3f800000, 40(%[lens])\n\t"
                 "movl $0, 44(%[lens])\n\t"
                 "movl $0, 48(%[lens])\n\t"
                 "movl $0, 52(%[lens])\n\t"
                 "movl $0, 56(%[lens])\n\t"
                 "movl $0x3f800000, 60(%[lens])"
                 :
                 : [lens] "r"(lens)
                 : "memory");

    // 0x482F4D..0x48303D: either mode 3 wants the view matrix of the world.
    if (eyeMode == 3 || aimMode == 3) {
        void* const world = Global<void*>(::nfs::sim::CinematicDirectorAddress());
        if (world == nullptr) {
            return false;
        }
        void* const view = Slot<View482ec0Fn>(world, 0x48)(world);
        if (view == nullptr) {
            return false;
        }
        void* const matrix = Slot<View482ec0Fn>(view, 0x30)(view);
        ::nfs::Named<CopyMatrix482ec0Fn>(&::nfs::math::CopyMatrix4x4_444fe0)(lens, matrix);
    }

    // One DWORD rounding immediately consumes the selected wide progress.

    const long double progressWide = target != nullptr
        ? ::nfs::Named<Progress482ec0Fn>(&::nfs::world::Progress_47b030)(target)
        : ::nfs::Named<Progress482ec0Fn>(&::nfs::camera::Progress_47b3a0)(
              reinterpret_cast<void*>(NFS_AT(iceManagerStorage)));
    asm volatile("fstps %[progress]"
                 : [progress] "=m"(progress), [step] "+m"(step)
                 : "t"(progressWide)
                 : "memory", "st");

    // Preserve the wide span through its absolute-size gate and quotient.

    unsigned atEnd;
    asm volatile("movl $0, (%[t])\n\t"
                 "flds 184(%[self])\n\t"
                 "fsubs 180(%[self])\n\t"
                 "fld %%st(0)\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x5, %%ah\n\t"
                 "jp 1f\n\t"
                 "fchs\n\t"
                 "1: fcomps " NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x41, %%ah\n\t"
                 "jne 2f\n\t"
                 "flds (%[progress])\n\t"
                 "fsubs 180(%[self])\n\t"
                 "fdiv %%st(1), %%st\n\t"
                 "fstps (%[t])\n\t"
                 "2: fstp %%st(0)\n\t"
                 "flds (%[progress])\n\t"
                 "fcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x1, %%ah\n\t"
                 "sete %%al\n\t"
                 "movzbl %%al, %%eax"
                 : "=&a"(atEnd), [step] "+m"(step)
                 : [self] "r"(self), [progress] "r"(&progress), [t] "r"(&t)
                 : "cc", "memory", "st", "st(1)");
    if (atEnd != 0) {
        const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
        const unsigned hash = ::nfs::Named<Hash482ec0Fn>(&::nfs::str::Hash)(empty);
        NFS_OBJ(iceManagerStorage, .field_60) = hash;
        ::nfs::CodeAt<Copy482ec0Fn>(0x00460ca0u)(
            &NFS_OBJ(iceManagerStorage, .field_64[0]), empty, 0xd);
        NFS_OBJ(iceManagerStorage, .field_71) = 0;
        ::nfs::render::NISMotionBlurPermission() = 1;
    }

    // Horner operations, status gates and the two non-pop stores retain
    // the original wide value until comparison; renderer pointers reload.

    asm volatile("movl 172(%[self]), %%edx\n\t"
                 "flds (%[t])\n\t"
                 "fmuls 16(%%edx)\n\t"
                 "fadds 20(%%edx)\n\t"
                 "fmuls (%[t])\n\t"
                 "fadds 24(%%edx)\n\t"
                 "fmuls (%[t])\n\t"
                 "fadds 28(%%edx)\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x1, %%ah\n\t"
                 "jne 3f\n\t"
                 "fcoms " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x1, %%ah\n\t"
                 "jne 1f\n\t"
                 "fstp %%st(0)\n\t"
                 "flds " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\t"
                 "1: fmuls " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
                 "movl 28(%[self]), %%edx\n\t"
                 "fsts (%[scale])\n\t"
                 "fsts 204(%%edx)\n\t"
                 "fcomps " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x5, %%ah\n\t"
                 "jp 4f\n\t"
                 "jmp 2f\n\t"
                 "3: fstp %%st(0)\n\t"
                 "2: movl $0x3c23d70a, (%[scale])\n\t"
                 "4: movl 148(%[self]), %%edx\n\t"
                 "flds (%[t])\n\t"
                 "fmuls 16(%%edx)\n\t"
                 "fadds 20(%%edx)\n\t"
                 "fmuls (%[t])\n\t"
                 "fadds 24(%%edx)\n\t"
                 "fmuls (%[t])\n\t"
                 "fadds 28(%%edx)\n\t"
                 "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\t"
                 "testb $0x1, %%ah\n\t"
                 "jne 5f\n\t"
                 "movl 28(%[self]), %%edx\n\t"
                 "fstps 188(%%edx)\n\t"
                 "jmp 6f\n\t"
                 "5: fstp %%st(0)\n\t"
                 "6:"
                 : [step] "+m"(step)
                 : [self] "r"(self), [t] "r"(&t), [scale] "r"(&scale)
                 : "eax", "edx", "cc", "memory", "st");

    // Raw t is held across Evaluate and both sample calls; zero vectors
    // are integer words and never touch the x87 stack.

    unsigned phase;
    asm volatile("movl %1, %0" : "=D"(phase) : "m"(t) : "memory");
    void* sampleSelf = self;
    float* sampleEye = eye;
    asm volatile(
        "pushl %%edi\n\t"
        "movl %%esi, %%ecx\n\t"
        "call %P[integerCurve]\n\t"
        "testw %%ax, %%ax\n\t"
        "jbe 1f\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ", %%ecx\n\t"
        "testl %%ecx, %%ecx\n\t"
        "jne 1f\n\t"
        "movl 0x1c(%%esi), %%ecx\n\t"
        "movw %%ax, 0xc4(%%ecx)\n\t"
        "1: pushl %%edi\n\t"
        "pushl %%ebx\n\t"
        "movl %%esi, %%ecx\n\t"
        "movl $0, 0(%%ebx)\n\t"
        "movl $0, 4(%%ebx)\n\t"
        "movl $0, 8(%%ebx)\n\t"
        "movl $0, 12(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4644112) "\n\t"
        "pushl %%edi\n\t"
        "leal 16(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esi, %%ecx\n\t"
        "movl $0, 0(%%eax)\n\t"
        "movl $0, 4(%%eax)\n\t"
        "movl $0, 8(%%eax)\n\t"
        "movl $0, 12(%%eax)\n\t"
        "call " NFS_ASM_CODE(4644304) "\n\t"
        : "+S"(sampleSelf), "+b"(sampleEye), "+D"(phase)
        : [integerCurve] "i" (&NISCameraMover::EvaluateIntegerCurveEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");


    return true;
}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::BuildCarFrame(Frame& shot) {
    void* const self = this;
    unsigned char& kindThree = shot.kindThree;
    float& progress = shot.progress;
    float* const frame = shot.frame;
    // [esp+0x70]: the frame of the followed car, sixteen zero words first.

    ::nfs::FillWords(frame, 0u, 16u);

    // 0x483204..0x4833F0.
    void* const record = cut;
    unsigned char* const carFrame = At<unsigned char*>(self, 0x80);
    if (record != nullptr && At<unsigned char>(record, 0x8) != 0) {
        ::nfs::Named<::nfs::math::ComposeTransformFn>(&::nfs::math::ComposeTransform)(
            frame, static_cast<unsigned char*>(self) + 0xd0,
            reinterpret_cast<float*>(carFrame));
    } else if (record != nullptr && At<unsigned char>(record, 0x9) != 0 &&
               kindThree != 0) {
        // 0x4832EF..0x4833D9: ease the kept position and axis towards the
        // car's, then build an orthonormal frame round the axis.
        struct LerpWords { unsigned fraction; const float* progress;
                           float* position; float* axis; } words;
        words.progress = &progress;
        void* lerpSelf = self;
        float* lerpFrame = frame;
        LerpWords* lerpWords = &words;
        // One single fraction store, raw arguments and the original17 pending
        // words; pointer bookkeeping uses stable bases throughout the calls.
        asm volatile(
            "movl 4(%%edi), %%eax\n\t"
            "flds (%%eax)\n\t"
            "movl 128(%%ebx), %%edx\n\t"
            "fmuls " NFS_ASM_AT(rdata_00894604, +0x0, 0x00894604) "\n\t"
            "leal 272(%%ebx), %%eax\n\t"
            "movl %%eax, 8(%%edi)\n\t"
            "fadds " NFS_ASM_AT(earlySharedFloat0p1, +0x0, 0x00890cd4) "\n\t"
            "fstps (%%edi)\n\t"
            "movl (%%edi), %%ecx\n\t"
            "pushl %%ecx\n\t"
            "pushl %%edx\n\t"
            "pushl %%eax\n\t"
            "pushl %%eax\n\t"
            "call " NFS_ASM_CODE(4626112) "\n\t"
            "movl (%%edi), %%eax\n\t"
            "movl 128(%%ebx), %%ecx\n\t"
            "pushl %%eax\n\t"
            "addl $16, %%ecx\n\t"
            "pushl %%ecx\n\t"
            "leal 288(%%ebx), %%eax\n\t"
            "movl %%eax, 12(%%edi)\n\t"
            "pushl %%eax\n\t"
            "pushl %%eax\n\t"
            "call " NFS_ASM_CODE(4626112) "\n\t"
            "pushl %%esi\n\t"
            "call " NFS_ASM_CODE(4626272) "\n\t"
            "movl 12(%%edi), %%eax\n\t"
            "pushl %%eax\n\t"
            "pushl %%eax\n\t"
            "call " NFS_ASM_CODE(4584592) "\n\t"
            "movl 12(%%edi), %%edx\n\t"
            "movl (%%edx), %%eax\n\t"
            "movl 4(%%edx), %%ecx\n\t"
            "movl 8(%%edx), %%edx\n\t"
            "movl %%eax, (%%esi)\n\t"
            "leal (%%esi), %%eax\n\t"
            "movl %%ecx, 4(%%esi)\n\t"
            "pushl %%eax\n\t"
            "leal 32(%%esi), %%ecx\n\t"
            "movl %%edx, 8(%%esi)\n\t"
            "pushl %%ecx\n\t"
            "leal 16(%%esi), %%edx\n\t"
            "pushl %%edx\n\t"
            "movl $0, 12(%%esi)\n\t"
            "call " NFS_ASM_CODE(4585408) "\n\t"
            "leal 16(%%esi), %%eax\n\t"
            "pushl %%eax\n\t"
            "leal (%%esi), %%ecx\n\t"
            "pushl %%ecx\n\t"
            "leal 32(%%esi), %%edx\n\t"
            "pushl %%edx\n\t"
            "call " NFS_ASM_CODE(4585408) "\n\t"
            "movl 8(%%edi), %%edx\n\t"
            "movl (%%edx), %%eax\n\t"
            "movl 4(%%edx), %%ecx\n\t"
            "movl 8(%%edx), %%edx\n\t"
            "addl $68, %%esp\n\t"
            "movl %%eax, 48(%%esi)\n\t"
            "movl %%ecx, 52(%%esi)\n\t"
            "movl %%edx, 56(%%esi)\n\t"
            "movl $0x3f800000, 60(%%esi)\n\t"
            : "+b"(lerpSelf), "+S"(lerpFrame), "+D"(lerpWords)
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
              "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        ::nfs::Named<::nfs::math::ComposeTransformFn>(&::nfs::math::ComposeTransform)(
            frame, carFrame + 0x10, reinterpret_cast<float*>(carFrame));
    }

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::ApplyPointModes(Frame& shot, volatile float& step) {
    void* const self = this;
    float* const lens = shot.lens;
    float* const frame = shot.frame;
    float* const eye = shot.eye;
    float* const aim = shot.aim;
    // 0x4833F3..0x483454: the eye by mode +0xBC: 0 in the car frame, 2 plus
    // the car position, 3 in the view matrix, 1 as it is.
    switch (eyeMode) {
    case 0:
        ::nfs::math::eMulVector3(eye, frame, eye);
        break;
    case 2: {
        const float* const at = At<float*>(self, 0x80);
        asm volatile(
            "flds 4(%[at])\n\t"
            "flds 8(%[at])\n\t"
            "flds (%[out])\n\t"
            "fadds (%[at])\n\t"
            "fstps (%[out])\n\t"
            "flds 4(%[out])\n\t"
            "fadd %%st(2), %%st\n\t"
            "fstps 4(%[out])\n\t"
            "flds 8(%[out])\n\t"
            "fadd %%st(1), %%st\n\t"
            "fstps 8(%[out])\n\t"
            "fstp %%st(0)\n\t"
            "fstp %%st(0)\n\t"
            : "+m"(step)
            : [at] "r"(at), [out] "r"(eye)
            : "cc", "memory", "st", "st(1)", "st(2)");
        break;
    }
    case 3:
        ::nfs::math::eMulVector3(eye, lens, eye);
        break;
    default:
        break;
    }

    // 0x483454..0x4834B5: the same for the aim by mode +0xC0.
    switch (aimMode) {
    case 0:
        ::nfs::math::eMulVector3(aim, frame, aim);
        break;
    case 2: {
        const float* const at = At<float*>(self, 0x80);
        asm volatile(
            "flds 4(%[at])\n\t"
            "flds 8(%[at])\n\t"
            "flds (%[out])\n\t"
            "fadds (%[at])\n\t"
            "fstps (%[out])\n\t"
            "flds 4(%[out])\n\t"
            "fadd %%st(2), %%st\n\t"
            "fstps 4(%[out])\n\t"
            "flds 8(%[out])\n\t"
            "fadd %%st(1), %%st\n\t"
            "fstps 8(%[out])\n\t"
            "fstp %%st(0)\n\t"
            "fstp %%st(0)\n\t"
            : "+m"(step)
            : [at] "r"(at), [out] "r"(aim)
            : "cc", "memory", "st", "st(1)", "st(2)");
        break;
    }
    case 3:
        ::nfs::math::eMulVector3(aim, lens, aim);
        break;
    default:
        break;
    }

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::SmoothPoints(Frame& shot, volatile float& step) {
    void* const self = this;
    float& scale = shot.scale;
    float* const eye = shot.eye;
    float* const aim = shot.aim;
    // 0x4834B5..0x4835A0: retain the raw writes, per-callback object
    // reloads and the caller's ordered offset/eye/aim DWORD roundings.
    {
        void* const flags = cut;
        if (flags != nullptr && At<unsigned char>(flags, 0x9) != 0) {
            struct SmoothingFrame {
                float offset[4];
                float* eye;
                float* aim;
            } smoothing;
            static_assert(__builtin_offsetof(SmoothingFrame, eye) == 16);
            static_assert(__builtin_offsetof(SmoothingFrame, aim) == 20);
            static_assert(sizeof(SmoothingFrame) == 24);
            smoothing.eye = eye;
            smoothing.aim = aim;
            // Raw private word: keep the asm memory operand based on stable EBP.
            unsigned scaleBits;
            __builtin_memcpy(&scaleBits, &scale, sizeof scaleBits);
            asm volatile("movl 128(%%ebx), %%eax\n\t"
                         "movl 104(%%eax), %%ecx\n\t"
                         "movl 100(%%eax), %%edx\n\t"
                         "addl $96, %%eax\n\t"
                         "movl (%%eax), %%eax\n\t"
                         "pushl %%ecx\n\t"
                         "movl 176(%%ebx), %%ecx\n\t"
                         "pushl %%edx\n\t"
                         "pushl %%eax\n\t"
                         "movl $0, 12(%%edi)\n\t"
                         "call " NFS_ASM_CODE(4629632) "\n\t"
                         "flds %[scale]\n\t"
                         "fmuls (%%esi)\n\t"
                         "pushl $0\n\t"
                         "pushl $0\n\t"
                         "pushl %%ecx\n\t"
                         "movl 176(%%ebx), %%ecx\n\t"
                         "fstps (%%esp)\n\t"
                         "call " NFS_ASM_CODE(4637568) "\n\t"
                         "movl 176(%%ebx), %%eax\n\t"
                         "flds (%%eax)\n\t"
                         "movl 88(%%eax), %%ecx\n\t"
                         "flds 44(%%eax)\n\t"
                         "movl %%ecx, 8(%%edi)\n\t"
                         "fxch %%st(1)\n\t"
                         "pushl $" NFS_ASM_AT(data_008EE2C8, +0x38, 0x008ee300) "\n\t"
                         "fmuls " NFS_ASM_AT(data_008EE310, +0x0, 0x008ee310) "\n\t"
                         "leal 0(%%edi), %%edx\n\t"
                         "pushl $" NFS_ASM_AT(data_008EE2C8, +0x28, 0x008ee2f0) "\n\t"
                         "pushl %%edx\n\t"
                         "fstps 0(%%edi)\n\t"
                         "fmuls " NFS_ASM_AT(data_008EE314, +0x0, 0x008ee314) "\n\t"
                         "fstps 4(%%edi)\n\t"
                         "flds 8(%%edi)\n\t"
                         "fmuls " NFS_ASM_AT(data_008EE318, +0x0, 0x008ee318) "\n\t"
                         "fstps 8(%%edi)\n\t"
                         "call " NFS_ASM_CODE(4625392) "\n\t"
                         "movl 16(%%edi), %%eax\n\t"
                         "flds 0(%%eax)\n\t"
                         "addl $12, %%esp\n\t"
                         "fsubs 0(%%edi)\n\t"
                         "fstps 0(%%eax)\n\t"
                         "flds 4(%%eax)\n\t"
                         "fsubs 4(%%edi)\n\t"
                         "fstps 4(%%eax)\n\t"
                         "flds 8(%%eax)\n\t"
                         "fsubs 8(%%edi)\n\t"
                         "fstps 8(%%eax)\n\t"
                         "movl 20(%%edi), %%eax\n\t"
                         "flds 0(%%eax)\n\t"
                         "fsubs 0(%%edi)\n\t"
                         "fstps 0(%%eax)\n\t"
                         "flds 4(%%eax)\n\t"
                         "fsubs 4(%%edi)\n\t"
                         "fstps 4(%%eax)\n\t"
                         "flds 8(%%eax)\n\t"
                         "fsubs 8(%%edi)\n\t"
                         "fstps 8(%%eax)"
                         : [step] "+m"(step)
                         : "b"(self), "D"(&smoothing), "S"(&step),
                           [scale] "m"(scaleBits)
                         : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                           "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        }
    }


}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::BuildView(Frame& shot, volatile float& step) {
    void* const self = this;
    float& t = shot.t;
    int& playing = shot.playing;
    float& amplitude = shot.amplitude;
    float& frequency = shot.frequency;
    float* const view = shot.view;
    float* const eye = shot.eye;
    float* const aim = shot.aim;
    // 0x4835A4..0x483689: the look-at frame [esp+0xb0], rolled by the
    // curve at +0x8C in 1/65536 turns.
    playing = NFS_OBJ(iceManagerStorage, .field_28);  // [esp+0x2c]
    int roll;
    void* curveSelf = self;
    asm volatile(
        "pushl %[t]\n\t"
        "movl %%esi, %%ecx\n\t"
        "call " NFS_ASM_CODE(4644496) "\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        : "=a"(roll), "+S"(curveSelf), "+m"(step)
        : [t] "m"(t)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

    ::nfs::FillWords(view, 0u, 16u);
    BuildViewFrame_482ec0Call(roll, aim, view, eye);

    // 0x483689..0x483702: the two shake amplitudes, [esp+0x20] and
    // [esp+0x14], not below zero.

    asm volatile(
        "movl 152(%[self]), %%eax\n\t"
        "flds (%[t])\n\t"
        "fmuls 16(%%eax)\n\t"
        "fadds 20(%%eax)\n\t"
        "fmuls (%[t])\n\t"
        "fadds 24(%%eax)\n\t"
        "fmuls (%[t])\n\t"
        "fadds 28(%%eax)\n\t"
        "fstps (%[amplitude])\n\t"
        "movl 156(%[self]), %%eax\n\t"
        "flds (%[t])\n\t"
        "fmuls 16(%%eax)\n\t"
        "fadds 20(%%eax)\n\t"
        "fmuls (%[t])\n\t"
        "fadds 24(%%eax)\n\t"
        "fmuls (%[t])\n\t"
        "fadds 28(%%eax)\n\t"
        "fstps (%[frequency])\n\t"
        "flds (%[amplitude])\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "movl $0, (%[amplitude])\n\t"
        "1:\n\t"
        "flds (%[frequency])\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 2f\n\t"
        "movl $0, (%[frequency])\n\t"
        "2:\n\t"
        : "+m"(step)
        : [self] "r"(self), [t] "r"(&t), [amplitude] "r"(&amplitude), [frequency] "r"(&frequency)
        : "eax", "cc", "memory", "st");

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::ApplyShake(Frame& shot) {
    void* const self = this;
    void*& target = shot.target;
    float& progress = shot.progress;
    float& amplitude = shot.amplitude;
    float& frequency = shot.frequency;
    float* const view = shot.view;
    // 0x483702..0x483913: a named shake track of the NIS manager, or the
    // procedural shake of the render camera.
    void* const shakeRecord = cut;
    void* track = nullptr;
    const bool named = shakeRecord != nullptr &&
                       At<unsigned>(shakeRecord, 0xc) != 0;
    if (named) {
        track = ::nfs::Named<Find482ec0Fn>(&::nfs::camera::FindByHash_478290)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)),
            At<unsigned>(shakeRecord, 0xc));
    }
    if (named && track != nullptr) {
        // Keep the named track's raw rate/count arguments and ordered x87
        // operations separate from the ordinary integer/provider skeleton.
        struct NamedShakeFrame {
            float quaternion[4];
            float move[4];
            float shake[16];
            float* element;
            float amplitude;
            float progress;
            float frequency;
        } namedFrame;
        static_assert(__builtin_offsetof(NamedShakeFrame, move) == 16);
        static_assert(__builtin_offsetof(NamedShakeFrame, shake) == 32);
        static_assert(__builtin_offsetof(NamedShakeFrame, element) == 96);
        static_assert(__builtin_offsetof(NamedShakeFrame, amplitude) == 100);
        static_assert(__builtin_offsetof(NamedShakeFrame, progress) == 104);
        static_assert(__builtin_offsetof(NamedShakeFrame, frequency) == 108);
        static_assert(sizeof(NamedShakeFrame) == 112);

        // These private DWORD inputs must not acquire an extra FP round trip.
        asm volatile("movl %[progress], %%eax\n\t"
                     "movl %%eax, 104(%[frame])\n\t"
                     "movl %[frequency], %%eax\n\t"
                     "movl %%eax, 108(%[frame])"
                     :
                     : [frame] "r"(&namedFrame), [progress] "m"(progress), [frequency] "m"(frequency)
                     : "eax", "memory");
        const volatile float* const rate = target != nullptr
            ? &At<float>(target, 0x10)
            : &NFS_OBJ(iceManagerStorage, .field_58);
        float* element;
        asm volatile("flds (%%ebx)\n\t"
                     "fmuls 104(%%edi)\n\t"
                     "movswl 12(%%esi), %%edx\n\t"
                     "pushl %%edx\n\t"
                     "fmuls 108(%%edi)\n\t"
                     "fmuls " NFS_ASM_AT(sharedFloatThirty, +0x0, 0x00894d58) "\n\t"
                     "call " NFS_ASM_TRUNCATE_X87 "\n\t"
                     "pushl %%eax\n\t"
                     "call " NFS_ASM_CODE(4625200) "\n\t"
                     "movl %%esi, %%ecx\n\t"
                     "addl $8, %%esp\n\t"
                     "pushl %%eax\n\t"
                     "call " NFS_ASM_CODE(4626896)
                     : "=&a"(element)
                     : "b"(rate), "S"(track), "D"(&namedFrame)
                     : "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");

        unsigned amplitudeBits;
        __builtin_memcpy(&amplitudeBits, &amplitude, sizeof amplitudeBits);
        // The first vector uses a rounded X and wide Y/Z in the length.
        // The raw X/Z scratch words are later reused as move X/Z slots.
        // Three pending cdecl calls are balanced by the original ADD 32.
        asm volatile("movl %%ebx, %%eax\n\t"
                     "flds (%%eax)\n\t"
                     "flds 4(%%eax)\n\t"
                     "movl %%eax, 96(%%edi)\n\t"
                     "movl 8(%%eax), %%eax\n\t"
                     "fxch %%st(1)\n\t"
                     "movl %[amplitude], %%ecx\n\t"
                     "movl %%ecx, 100(%%edi)\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "movl %%eax, 24(%%edi)\n\t"
                     "fstps 16(%%edi)\n\t"
                     "movl 16(%%edi), %%ecx\n\t"
                     "movl %%ecx, 0(%%edi)\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "leal 32(%%edi), %%ecx\n\t"
                     "flds 24(%%edi)\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "fld %%st(1)\n\t"
                     "fstps 4(%%edi)\n\t"
                     "fsts 8(%%edi)\n\t"
                     "flds 16(%%edi)\n\t"
                     "fmuls 16(%%edi)\n\t"
                     "fld %%st(2)\n\t"
                     "fmul %%st(3), %%st\n\t"
                     "faddp %%st, %%st(1)\n\t"
                     "fld %%st(1)\n\t"
                     "fmul %%st(2), %%st\n\t"
                     "faddp %%st, %%st(1)\n\t"
                     "fsqrt\n\t"
                     "fstp %%st(2)\n\t"
                     "fstp %%st(0)\n\t"
                     "fsubrs " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
                     "fsqrt\n\t"
                     "fstps 12(%%edi)\n\t"
                     "call " NFS_ASM_CODE(4624912) "\n\t"
                     "leal 0(%%edi), %%edx\n\t"
                     "pushl %%edx\n\t"
                     "leal 32(%%edi), %%eax\n\t"
                     "pushl %%eax\n\t"
                     "call " NFS_ASM_CODE(4659552) "\n\t"
                     "movl 96(%%edi), %%eax\n\t"
                     "flds 12(%%eax)\n\t"
                     "movl 20(%%eax), %%ecx\n\t"
                     "flds 16(%%eax)\n\t"
                     "movl %%ecx, 24(%%edi)\n\t"
                     "fxch %%st(1)\n\t"
                     "leal 16(%%edi), %%edx\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "pushl %%edx\n\t"
                     "leal 32(%%edi), %%eax\n\t"
                     "pushl %%eax\n\t"
                     "fstps 16(%%edi)\n\t"
                     "movl %%eax, %%ecx\n\t"
                     "pushl %%ecx\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "movl $0, 28(%%edi)\n\t"
                     "fstps 20(%%edi)\n\t"
                     "flds 24(%%edi)\n\t"
                     "fmuls 100(%%edi)\n\t"
                     "fstps 24(%%edi)\n\t"
                     "call " NFS_ASM_CODE(4614752) "\n\t"
                     "movl %%esi, %%edx\n\t"
                     "pushl %%edx\n\t"
                     "leal 32(%%edi), %%eax\n\t"
                     "pushl %%eax\n\t"
                     "movl %%edx, %%ecx\n\t"
                     "pushl %%ecx\n\t"
                     "call " NFS_ASM_CODE(4582640) "\n\t"
                     "addl $32, %%esp"
                     :
                     : "b"(element), "S"(view), "D"(&namedFrame),
                       [amplitude] "m"(amplitudeBits)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                       "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    } else if (!named) {
        // Keep the procedural camera's raw amplitude/zero publications
        // and pointer reloads interleaved with the original frequency products.
        const volatile float* const rate = target != nullptr
            ? &At<float>(target, 0x10)
            : &NFS_OBJ(iceManagerStorage, .field_58);
        struct ProceduralInputs {
            const float* frequency; const float* amplitude;
            const float* progress; const volatile float* rate;
        } inputs{&frequency, &amplitude, &progress, rate};
        void* proceduralSelf = self;
        float* proceduralView = view;
        ProceduralInputs* proceduralInputs = &inputs;
        asm volatile(
            "movl 28(%%esi), %%eax\n\t"
            "movl (%%edi), %%edx\n\t"
            "flds (%%edx)\n\t"
            "movl 4(%%edi), %%edx\n\t"
            "movl (%%edx), %%edx\n\t"
            "fmuls " NFS_ASM_AT(rdata_00895298, +0x0, 0x00895298) "\n\t"
            "movl $0, 128(%%eax)\n\t"
            "movl $0, 132(%%eax)\n\t"
            "movl %%edx, 136(%%eax)\n\t"
            "movl %%edx, %%ecx\n\t"
            "movl %%ecx, 140(%%eax)\n\t"
            "movl 28(%%esi), %%eax\n\t"
            "fstps 120(%%eax)\n\t"
            "movl $0, 112(%%eax)\n\t"
            "movl (%%edi), %%edx\n\t"
            "flds (%%edx)\n\t"
            "movl $0, 116(%%eax)\n\t"
            "fmuls " NFS_ASM_AT(rdata_00895294, +0x0, 0x00895294) "\n\t"
            "fstps 124(%%eax)\n\t"
            "movl 28(%%esi), %%eax\n\t"
            "movl $0, 160(%%eax)\n\t"
            "movl $0, 164(%%eax)\n\t"
            "movl $0, 168(%%eax)\n\t"
            "movl $0, 172(%%eax)\n\t"
            "movl 28(%%esi), %%eax\n\t"
            "movl $0, 144(%%eax)\n\t"
            "movl $0, 148(%%eax)\n\t"
            "movl $0, 152(%%eax)\n\t"
            "movl $0, 156(%%eax)\n\t"
            "movl 12(%%edi), %%edx\n\t"
            "flds (%%edx)\n\t"
            "movl 8(%%edi), %%edx\n\t"
            "fmuls (%%edx)\n\t"
            "pushl $0x3f800000\n\t"
            "pushl %%ecx\n\t"
            "movl 28(%%esi), %%ecx\n\t"
            "fstps (%%esp)\n\t"
            "pushl %%ebx\n\t"
            "call " NFS_ASM_CODE(4617248) "\n\t"
            : "+S"(proceduralSelf), "+b"(proceduralView),
              "+D"(proceduralInputs)
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::KeepEyeClear(Frame& shot) {
    void* const self = this;
    void*& target = shot.target;
    int& playing = shot.playing;
    float* const view = shot.view;
    // 0x483913..0x4839C5: keep the eye clear of the car and the ground.
    void* const kind = target != nullptr ? At<void*>(target, 0x8) : nullptr;
    if (kind != nullptr && At<int>(kind, 0x4) == 2) {
        obstructed =
            PlaceCameraEye(
                static_cast<CameraMover*>(self), view,
                static_cast<const float*>(At<void*>(self, 0x80)));
        unsigned char* const at = At<unsigned char*>(self, 0x80);
        obstructed |=
            SettleCameraAgainstGround(reinterpret_cast<CameraGroundSettler*>(self),
                                      view, reinterpret_cast<const float*>(at),
                                      reinterpret_cast<const float*>(at + 0x50));
    } else {
        void* flags = cut;
        if (flags != nullptr && At<unsigned char>(flags, 0x7) != 0 &&
            playing <= 8) {
            PlaceCameraEye(
                static_cast<CameraMover*>(self), view,
                static_cast<const float*>(At<void*>(self, 0x80)));
        }
        flags = cut;
        if (flags != nullptr && At<unsigned char>(flags, 0x6) != 0 &&
            playing <= 8) {
            unsigned char* const at = At<unsigned char*>(self, 0x80);
            SettleCameraAgainstGround(reinterpret_cast<CameraGroundSettler*>(self),
                                      view, reinterpret_cast<const float*>(at),
                                      reinterpret_cast<const float*>(at + 0x50));
        }
    }

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::PublishFocus(Frame& shot) {
    void* const self = this;
    float& t = shot.t;
    // 0x4839C5..0x483B90: ordered curves and focus publication. The
    // private words model B+14/1C/24/28/2C, not original frame identity.
    // Keep the existing t word address for each read; outgoing helper words
    // are separate real PUSH slots, including Cotangent's writable formal.
    {
        unsigned focusWords[12];
        void* focusSelf = self;
        const float* focusT = &t;
        unsigned* focusScratch = focusWords;
        asm volatile(
        "movl 0xa8(%%ebx), %%eax\n\t"
        "flds (%%esi)\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "fadds 0x14(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x18(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x1c(%%eax)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x1, %%ah\n\t"
        "jne .Lnisfocus_483a01_%=\n\t"
        "fmuls " NFS_ASM_AT(rdata_00895290, +0x0, 0x00895290) "\n\t"
        "movl 0x1c(%%ebx), %%eax\n\t"
        "fstps 0xc8(%%eax)\n\t"
        "jmp .Lnisfocus_483a03_%=\n\t"
        ".Lnisfocus_483a01_%=:\n\t"
        "fstp %%st(0)\n\t"
        ".Lnisfocus_483a03_%=:\n\t"
        "movl 0xa4(%%ebx), %%eax\n\t"
        "flds (%%esi)\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "fadds 0x14(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x18(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x1c(%%eax)\n\t"
        "fsts 0x1c(%%edi)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x1, %%ah\n\t"
        "jne .Lnisfocus_483b6a_%=\n\t"
        "flds 0x1c(%%edi)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloat37, +0x0, 0x0089528c) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lnisfocus_483b6a_%=\n\t"
        "movl 0xa0(%%ebx), %%eax\n\t"
        "flds (%%esi)\n\t"
        "fmuls 0x10(%%eax)\n\t"
        "fadds 0x14(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x18(%%eax)\n\t"
        "fmuls (%%esi)\n\t"
        "fadds 0x1c(%%eax)\n\t"
        "fcoms " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lnisfocus_483a7e_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
        ".Lnisfocus_483a7e_%=:\n\t"
        "movl (%%esi), %%ecx\n\t"
        "fmuls " NFS_ASM_AT(sharedMillisecondsPerSecond, +0x0, 0x00894200) "\n\t"
        "pushl %%ecx\n\t"
        "movl %%ebx, %%ecx\n\t"
        "fstps 0x24(%%edi)\n\t"
        "call %P[integerCurve]\n\t"
        "pushl %%eax\n\t"
        "call " NFS_ASM_CODE(4642272) "\n\t"
        "fsts 0x14(%%edi)\n\t"
        "fmuls 0x14(%%edi)\n\t"
        "movl 0x1c(%%edi), %%edx\n\t"
        "pushl %%edx\n\t"
        "fstps 0x28(%%edi)\n\t"
        "call " NFS_ASM_CODE(4642432) "\n\t"
        "fmuls " NFS_ASM_AT(earlySharedFloat0p03, +0x0, 0x00890eac) "\n\t"
        "addl $0x8, %%esp\n\t"
        "fdivrs 0x28(%%edi)\n\t"
        "fadds 0x14(%%edi)\n\t"
        "fsts 0x1c(%%edi)\n\t"
        "fsubs 0x14(%%edi)\n\t"
        "fmuls 0x24(%%edi)\n\t"
        "fstps 0x2c(%%edi)\n\t"
        "flds 0x1c(%%edi)\n\t"
        "fadds 0x24(%%edi)\n\t"
        "flds 0x14(%%edi)\n\t"
        "fadd %%st, %%st(0)\n\t"
        "fsubrp %%st, %%st(1)\n\t"
        "fdivrs 0x2c(%%edi)\n\t"
        "fmuls " NFS_ASM_AT(earlySharedFloat0p001, +0x0, 0x00890d60) "\n\t"
        "fstps 0x14(%%edi)\n\t"
        "flds " NFS_ASM_AT(sharedFloat100000, +0x0, 0x00892fa4) "\n\t"
        "flds 0x1c(%%edi)\n\t"
        "fsubs 0x24(%%edi)\n\t"
        "fsts 0x28(%%edi)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloat1eMinus5, +0x0, 0x008910cc) "\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne .Lnisfocus_483b1e_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds 0x2c(%%edi)\n\t"
        "fdivs 0x28(%%edi)\n\t"
        "fmuls " NFS_ASM_AT(earlySharedFloat0p001, +0x0, 0x00890d60) "\n\t"
        ".Lnisfocus_483b1e_%=:\n\t"
        "fcoms 0x14(%%edi)\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x5, %%ah\n\t"
        "jp .Lnisfocus_483b35_%=\n\t"
        "fstp %%st(0)\n\t"
        "flds 0x14(%%edi)\n\t"
        "fadds " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
        ".Lnisfocus_483b35_%=:\n\t"
        "cmpl $0, " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) "\n\t"
        "jne .Lnisfocus_483b8e_%=\n\t"
        "flds 0x14(%%edi)\n\t"
        "movl 0x1c(%%ebx), %%eax\n\t"
        "fadd %%st(1), %%st\n\t"
        "fmuls " NFS_ASM_AT(cameraCurveHalfRecord, +0x0, 0x00894594) "\n\t"
        "fstps 0xb4(%%eax)\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ", %%eax\n\t"
        "cmpl $0, %%eax\n\t"
        "jne .Lnisfocus_483b8e_%=\n\t"
        "fsubs 0x14(%%edi)\n\t"
        "movl 0x1c(%%ebx), %%ecx\n\t"
        "fstps 0xb8(%%ecx)\n\t"
        "jmp .Lnisfocus_483b90_%=\n\t"
        ".Lnisfocus_483b6a_%=:\n\t"
        "cmpl $0, " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) "\n\t"
        "jne .Lnisfocus_483b90_%=\n\t"
        "movl 0x1c(%%ebx), %%edx\n\t"
        "movl $0, 0xb4(%%edx)\n\t"
        "cmpl $0, " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) "\n\t"
        "jne .Lnisfocus_483b90_%=\n\t"
        "movl 0x1c(%%ebx), %%eax\n\t"
        "movl $0, 0xb8(%%eax)\n\t"
        "jmp .Lnisfocus_483b90_%=\n\t"
        ".Lnisfocus_483b8e_%=:\n\t"
        "fstp %%st(0)\n\t"
        ".Lnisfocus_483b90_%=:\n\t"
        : "+b"(focusSelf), "+S"(focusT), "+D"(focusScratch)
        : [integerCurve] "i" (&NISCameraMover::EvaluateIntegerCurveEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }

}

// Keep EBP stable for unwind across the retained outgoing PUSH packets.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void NISCameraMover::PublishFrame(Frame& shot, volatile float& step) {
    void* const self = this;
    float& scale = shot.scale;
    float* const view = shot.view;
    float* const eye = shot.eye;
    float* const aim = shot.aim;
    // 483B90..483BCE: retain the distance wide across the gate and
    // round the final scale product once, directly into its outgoing word.
    const volatile float* incomingStep;
    asm volatile("leal %1, %0" : "=r"(incomingStep)
                 : "m"(step) : "memory");
    struct TailPointers { const float* eye; const float* aim;
                          const float* scale; const volatile float* incoming; };
    TailPointers tail{eye, aim, &scale, incomingStep};
    void* publishSelf = self;
    float* publishView = view;
    TailPointers* tailSlots = &tail;
    asm volatile(
        "pushl 4(%%edi)\n\t"
        "pushl (%%edi)\n\t"
        "call " NFS_ASM_CODE(4584256) "\n\t"
        "movl " NFS_ASM_AT(viewStatePublicationGate, +0x0, 0x00911020) ", %%eax\n\t"
        "addl $8, %%esp\n\t"
        "testl %%eax, %%eax\n\t"
        "jne 1f\n\t"
        "movl 28(%%esi), %%eax\n\t"
        "fstps 176(%%eax)\n\t"
        "jmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "2: movl 8(%%edi), %%edx\n\t"
        "flds (%%edx)\n\t"
        "pushl %%ecx\n\t"
        "movl 12(%%edi), %%edx\n\t"
        "fmuls (%%edx)\n\t"
        "fstps (%%esp)\n\t"
        "pushl %%ebx\n\t"
        "movl 28(%%esi), %%ecx\n\t"
        "call %P[publish]\n\t"
        : "+S"(publishSelf), "+b"(publishView), "+D"(tailSlots)
        : [publish] "i"(&::nfs::math::PublishFrameDeltas_4700d0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void NISCameraMover::UpdateArgument(volatile float& actualStep) {
    Frame shot;
    if (!SampleShot(shot, actualStep)) return;
    BuildCarFrame(shot);
    ApplyPointModes(shot, actualStep);
    SmoothPoints(shot, actualStep);
    BuildView(shot, actualStep);
    ApplyShake(shot);
    KeepEyeClear(shot);
    PublishFocus(shot);
    PublishFrame(shot, actualStep);
}

// LEA of the noipa thiscall formal retains the true incoming step cell.
void __attribute__((noipa)) NFS_THISCALL Update_482ec0(void* self, float step) {
    volatile float* incoming;
    asm volatile("leal %1,%0" : "=r"(incoming) : "m"(step) : "memory");
    static_cast<NISCameraMover*>(self)->UpdateArgument(*incoming);
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x00482ec0, nfs::camera::Update_482ec0);
NFS_DIAGNOSTIC_CODE(0x00482ec0, nfs::camera::Update_482ec0);
