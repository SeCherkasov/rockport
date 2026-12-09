#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/ai/original_data/objects.h"
#include "game/frontend/screens/modal_presentation_state.h"
#include "game/math/scalar/turn_units.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/math/vectors/vector_transform.h"
#include "game/ai/legacy/gps.h"
#include "game/sim/world.h"
#include "game/render/geometry/frame_arena.h"
#include "game/render/scene/model_renderer.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/field.h"
#include "game/math/vectors/spanvector.h"
#include "core/original.h"
#include "game/math/scalar/sine.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void* result, const void* source);
}  // namespace nfs::camera
namespace nfs::math {
float* NFS_THISCALL Scale3InPlaceOwn(float* self, float amount);
float* NFS_THISCALL Subtract3_4102f0(const float* self, float* out, const float* rhs);
void CrossIntoFirst(float* result, const float* left, const float* right);
void NormaliseThree(float* result, const float* source);
void NormaliseThreeScaled(float* result, const float* source, float scale);
void UMath_ScaleAdd(const float* a, float amount, const float* b, float* result);
}  // namespace nfs::math
namespace nfs::ai {
namespace {

inline long double Wide(float value) { return value; }

// Every `fstp DWORD PTR` of the original is a rounding, and at -O3 a named
// float is not one: the value stays on the register stack at full width.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

template <class T>
inline volatile T& At(void* self, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

template <class T>
inline volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

using LengthFn = decltype(::nfs::math::Length3);
using CarryFn = void(const float*, float, const float*, float*);
using InvertFn = void*(void*, const void*);
using SubtractFn = float* NFS_THISCALL(const float*, float*, const float*);
using NormaliseFn = void(float*, const float*);
using ScaledNormaliseFn = void(float*, const float*, float);
using CrossFn = void(float*, const float*, const float*);
using ScaleFn = float* NFS_THISCALL(float*, float);

struct __attribute__((may_alias)) ArrowViewPrefix {
    unsigned unknown0;
    volatile int kind;
    unsigned char unknown8[0x3c];
    void* volatile firstLink;
};
static_assert(offsetof(ArrowViewPrefix, firstLink) == 0x44);
struct __attribute__((may_alias)) TrackedArrowRecord {
    unsigned char unknown0[0xc];
    volatile int kind;
    unsigned char unknown10[0xc];
    void* volatile frame;
};
static_assert(offsetof(TrackedArrowRecord, frame) == 0x1c);
union ArrowVector {
    unsigned words[3];
    float values[3];
};
unsigned WordOf(float value) {
    unsigned word;
    __builtin_memcpy(&word, &value, 4);
    return word;
}
long double ReadFloat(const volatile unsigned& word) {
    long double value;
    asm volatile("flds %1" : "=t"(value) : "m"(word) : "memory");
    return value;
}
void StoreFloat(volatile unsigned& word, long double value) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
unsigned short Compare(long double value, const volatile float& other) {
    unsigned short status;
    asm volatile("fcomps %2\n\tfnstsw %0"
        : "=a"(status) : "t"(value), "m"(other) : "st", "memory");
    return status;
}

void UpdatePhase(Gps& gps, unsigned mode) {
    if (mode == 1u) {
        unsigned advanced;
        asm volatile("flds %[progress]\n\tfadd %%st(0),%%st\n\t"
                     "fadds %[rate]\n\tfmuls %[dt]\n\tfadds %[phase]\n\t"
                     "fsts %[advanced]\n\tfstps %[phase]"
            : [advanced] "=m"(advanced), [phase] "+m"(gps.phaseWord)
            : [progress] "m"(gps.progressWord),
              [rate] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat1p5))),
              [dt] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_009259BC)))
            : "st", "memory");
        StoreFloat(gps.phaseWord,
            CodeAt<long double(unsigned, unsigned)>(0x005c81b0u)(advanced, 0x3f800000u));
        return;
    }
    if ((Compare(ReadFloat(gps.phaseWord),
            *reinterpret_cast<const float*>(NFS_AT(sharedFloatZero))) & 0x4100u) != 0u)
        return;
    unsigned decayed;
    asm volatile("flds %[dt]\n\tfmuls %[rate]\n\tfsubrs %[phase]\n\tfstps %[decayed]"
        : [decayed] "=m"(decayed)
        : [phase] "m"(gps.phaseWord),
          [rate] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat1p5))),
          [dt] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_009259BC)))
        : "st", "memory");
    StoreFloat(gps.phaseWord,
        CodeAt<long double(unsigned, unsigned)>(0x00401dc0u)(decayed, 0u));
}
long double NegateStep(long double step) {
    long double answer;
    asm volatile("fmuls %2" : "=t"(answer) : "0"(step),
        "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne))));
    return answer;
}
unsigned short CompareWide(long double left, long double right) {
    unsigned short status;
    asm volatile("fcompp\n\tfnstsw %0" : "=a"(status)
        : "t"(left), "u"(right) : "st", "st(1)", "memory");
    return status;
}
void WrapHeading(Gps& gps) {
    // Native reloads the heading between its first FCOMP and FNSTSW.
    asm volatile("flds %[heading]\n\tfcomps %[pi]\n\tflds %[heading]\n\t"
                 "fnstsw %%ax\n\ttestb $0x41,%%ah\n\tjne 1f\n\t"
                 "fsubs %[turn]\n\tjmp 3f\n\t"
                 "1: fcomps %[negativePi]\n\tfnstsw %%ax\n\t"
                 "testb $5,%%ah\n\tjp 4f\n\tflds %[heading]\n\tfadds %[turn]\n\t"
                 "3: fstps %[heading]\n\t4:"
        : [heading] "+m"(gps.headingWord)
        : [pi] "m"(::nfs::math::piRadians),
          [negativePi] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedNegativePi))),
          [turn] "m"(::nfs::math::turnUnits.radiansPerTurn)
        : "eax", "st", "cc", "memory");
}

// The first column is a DWORD copy; the other two components pass through
// x87. The two row forms preserve the original zero/one store position.
template<bool WBeforeY>
void WriteRow(volatile unsigned* destination, const float* source, unsigned w) {
    unsigned first;
    __builtin_memcpy(&first, source, 4);
    asm volatile("flds %[y]\n\tflds %[z]\n\t"
                 "movl %[first],%[outx]\n\t"
                 ".if %c[early]\n\tmovl %[w],%[outw]\n\t.endif\n\t"
                 "fxch %%st(1)\n\tfstps %[outy]\n\t"
                 ".if !%c[early]\n\tmovl %[w],%[outw]\n\t.endif\n\t"
                 "fstps %[outz]"
        : [outx] "=m"(destination[0]), [outy] "=m"(destination[1]),
          [outz] "=m"(destination[2]), [outw] "=m"(destination[3])
        : [first] "r"(first), [y] "m"(source[1]), [z] "m"(source[2]),
          [w] "r"(w), [early] "i"(WBeforeY ? 1 : 0)
        : "st", "st(1)", "memory");
}

void* WriteHeadingRow(volatile unsigned* destination, const float* source,
                      void* volatile* viewCell) {
    unsigned first;
    __builtin_memcpy(&first, source, 4);
    void* submitView;
    // 0x0041AC8E reads original S4 after row2.x, before row2.y/z and row3.
    asm volatile("flds %[y]\n\tflds %[z]\n\tmovl %[first],%[outx]\n\t"
                 "movl (%[cell]),%[view]\n\tfxch %%st(1)\n\t"
                 "fstps %[outy]\n\tmovl $0,%[outw]\n\tfstps %[outz]"
        : [outx] "=m"(destination[0]), [outy] "=m"(destination[1]),
          [outz] "=m"(destination[2]), [outw] "=m"(destination[3]),
          [view] "=&r"(submitView)
        : [first] "r"(first), [y] "m"(source[1]), [z] "m"(source[2]),
          [cell] "r"(viewCell)
        : "st", "st(1)", "memory");
    return submitView;
}

}  // namespace

void Gps::PublishArrowIncoming(void* volatile* viewCell) {
    void* const self = this;
    auto* const view = static_cast<ArrowViewPrefix*>(*viewCell);
    if (view->kind != 1) {
        return;
    }
    if (Global<int>(::nfs::sim::CinematicDirectorAddress()) != 0) {
        return;
    }
    if (::nfs::frontend::ReadModalPackageDepthVolatile() > 0) {
        return;
    }

    const unsigned mode = guidanceState;
    if (mode == 0) {
        return;
    }

    void* const head = view->firstLink;
    if (head == reinterpret_cast<void*>(reinterpret_cast<unsigned>(view) + 0x44u) ||
        head == nullptr) return;
    auto* const tracked = reinterpret_cast<TrackedArrowRecord*>(
        reinterpret_cast<unsigned>(head) - 4u);
    if (tracked == nullptr || tracked->kind != 1) return;

    ArrowVector world;
    world.words[0] = positionWords[0];
    world.words[1] = positionWords[1];
    world.words[2] = positionWords[2];
    void* const lengthFrame = tracked->frame;

    const float distance = Narrow(::nfs::Named<LengthFn>(&::nfs::math::Length3)(
        reinterpret_cast<const float*>(static_cast<char*>(lengthFrame) + 0x200)));

    UpdatePhase(*this, mode);

    float breath;
    asm volatile("flds %[phase]\n\tfmuls %[turn]\n\tfsin\n\t"
                 "fmuls %[amplitude]\n\tfadds %[one]\n\tfstps %[breath]"
        : [breath] "=m"(breath)
        : [phase] "m"(phaseWord),
          [turn] "m"(::nfs::math::turnUnits.radiansPerTurn),
          [amplitude] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloat0p1))),
          [one] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface)))
        : "st", "memory");
    ::nfs::Named<CarryFn>(&::nfs::math::UMath_ScaleAdd)(
        reinterpret_cast<const float*>(static_cast<char*>(self) + 0x68),
        distance, world.values, world.values);
    // ScaleAdd can replace the tracked record's frame. The second native
    // load is after that callback, independently of the length-frame read.
    void* const frame = tracked->frame;

    float swizzled[3];
    __builtin_memcpy(&swizzled[0], &world.words[2], 4);
    asm volatile("flds %1\n\tfchs\n\tfstps %0"
        : "=m"(swizzled[1]) : "m"(world.values[0]) : "st", "memory");
    __builtin_memcpy(&swizzled[2], &world.words[1], 4);

    alignas(16) unsigned char inverse[0x40];
    ::nfs::Named<InvertFn>(&::nfs::camera::InvertRigidTransform_6bde60)(inverse, frame);

    unsigned short turn =
        static_cast<unsigned short>(At<unsigned short>(frame, 0xc4) >> 1);
    if (::nfs::sim::SimulationWorld::UserMode() == 1u) {
        turn = static_cast<unsigned short>(turn >> 1);
    }

    float spread = 1.0f;
    if (::nfs::render::SceneViewLayout::RequestedCameraMode() == 2u) {
        const void* const shared =
            At<const void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10);
        if (At<unsigned char>(shared, 0x39) != 0) {
            spread = 1.5f;
        }
    }

    const long double wideRadius =
        ::nfs::Named<::nfs::math::CosineOfPackedAngleFn>(
            &::nfs::math::CosineOfPackedAngle)(turn);
    float radius;
    asm volatile("fadd %%st(0),%%st\n\tfstps %0"
        : "=m"(radius) : "t"(wideRadius) : "st", "memory");
    const int sample = ::nfs::math::IntegerConversion::ToInt32(
        Wide(static_cast<short>(turn)) * Constant(NFS_AT_INT(sharedFloatNegativeHalf)));

    float sine;
    float cosine;
    // PUSH EAX carries the complete conversion result, not a narrowed word.
    ::nfs::CodeAt<void(void*, void*, unsigned)>(0x0045dc10u)(
        &sine, &cosine, static_cast<unsigned>(sample));

    float local[4];
    local[0] = 0.0f;
    asm volatile("flds %[sine]\n\tfmuls %[radius]\n\tfstps %[y]\n\t"
                 "flds %[cosine]\n\tfmuls %[radius]\n\tfmuls %[spread]\n\tfstps %[z]"
        : [y] "=m"(local[1]), [z] "=m"(local[2])
        : [sine] "m"(sine), [cosine] "m"(cosine),
          [radius] "m"(radius), [spread] "m"(spread)
        : "st", "memory");
    ::nfs::math::eMulVector3(local, inverse, local);

    float first[3];
    ::nfs::Named<SubtractFn>(&::nfs::math::Subtract3_4102f0)(local, first, swizzled);
    first[2] = 0.0f;
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseThree)(first, first);

    // `fst` at 0x0041AA50: the wide yaw goes on into the subtraction below and
    // the rounded word is what the comparison and the snap store see.
    unsigned firstWord, secondWord;
    __builtin_memcpy(&firstWord, &first[1], sizeof(firstWord));
    __builtin_memcpy(&secondWord, &first[0], sizeof(secondWord));
    asm volatile("" : "+r"(firstWord), "+r"(secondWord));
    using RawAngleFn = long double(unsigned, unsigned);
    const long double wideYaw =
        ::nfs::CodeAt<RawAngleFn>(0x00401850u)(firstWord, secondWord);
    float yaw;
    unsigned apartWord;
    unsigned char active;
    asm volatile(
        "fsts %[yaw]\n\t"
        "movb %[flag], %[active]\n\t"
        "testb %[active], %[active]\n\t"
        "jz 1f\n\t"
        "flds %[heading]\n\t"
        "fsub %%st(1), %%st\n\t"
        "fstps %[apart]\n\t"
        "fstp %%st(0)\n\t"
        "jmp 2f\n\t"
        "1: fstps %[heading]\n\t"
        "2:"
        : [yaw] "=m"(yaw), [apart] "=m"(apartWord),
          [heading] "+m"(At<float>(this, offsetof(Gps, headingWord))), [active] "=&a"(active)
        : "t"(wideYaw), [flag] "m"(At<unsigned char>(self, 0x364))
        : "st", "st(1)", "cc", "memory");

    if (active != 0) {
        const long double wideApart = CodeAt<long double(unsigned)>(0x00401d10u)(apartWord);
        unsigned apartRounded;
        unsigned foldedInput;
        asm volatile("fsts %0\n\tfsubs %3\n\tfstps %1"
            : "=m"(apartRounded), "=m"(foldedInput)
            : "t"(wideApart),
              "m"(::nfs::math::turnUnits.radiansPerTurn)
            : "st", "memory");
        const unsigned folded = WordOf(Narrow(
            CodeAt<long double(unsigned)>(0x00401d10u)(foldedInput)));
        // Native passes apart first and folded second, including NaN ordering.
        const unsigned nearest = WordOf(Narrow(
            CodeAt<long double(unsigned, unsigned)>(0x00401da0u)(apartRounded, folded)));
        const long double blend = CodeAt<long double(unsigned, unsigned, unsigned)>(
            0x00401ae0u)(nearest, 0u, 0x40490fdbu);
        long double sweep;
        asm volatile("fmuls %[slope]\n\tfadds %[base]\n\t"
                     "fmuls %[dt]\n\tfmuls %[turn]"
            : "=t"(sweep)
            : "0"(blend),
              [slope] "m"(*reinterpret_cast<const float*>(NFS_AT(rdata_00891210))),
              [base] "m"(*reinterpret_cast<const float*>(NFS_AT(earlySharedFloatOneEighth))),
              [dt] "m"(*reinterpret_cast<volatile float*>(NFS_AT(bss_009259BC))),
              [turn] "m"(::nfs::math::turnUnits.radiansPerTurn)
            : "memory");
        long double step = sweep;
        if ((Compare(ReadFloat(headingWord), yaw) & 0x4100u) == 0u)
            step = NegateStep(step);
        if ((Compare(ReadFloat(apartRounded),
                ::nfs::math::piRadians) & 0x4100u) == 0u)
            step = NegateStep(step);
        const unsigned short comparison = CompareWide(ReadFloat(nearest), sweep) & 0x4100u;
        if (comparison == 0u || comparison == 0x4100u) {
            asm volatile("fadds %0\n\tfstps %0" : "+m"(headingWord)
                : "t"(step) : "st", "memory");
        } else {
            headingWord = WordOf(yaw);
        }
        WrapHeading(*this);
    }

    const long double angle =
        Wide(At<float>(this, offsetof(Gps, headingWord))) * Constant(NFS_AT_INT(sharedUnitAndBaseInterface));

    float second[3];
    second[0] = 0.0f;
    second[1] = 0.0f;
    second[2] = 1.0f;

    // Native evaluates cosine before sine while retaining the shared angle.
    asm volatile("fld %%st(0)\n\tfcos\n\tfxch %%st(1)\n\tfsin\n\t"
                 "fstps %[y]\n\tfmuls %[scale]\n\tfstps %[x]\n\t"
                 "flds %[y]\n\tfmuls %[scale]\n\tfstps %[y]\n\t"
                 "flds %[z]\n\tfmuls %[scale]\n\tfstps %[z]"
        : [x] "=m"(first[0]), [y] "=m"(first[1]), [z] "+m"(first[2])
        : "t"(angle),
          [scale] "m"(*reinterpret_cast<const float*>(NFS_AT(aiOneFifth)))
        : "st", "st(1)", "memory");

    float third[3];
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(third, second, first);
    ::nfs::Named<ScaledNormaliseFn>(&::nfs::math::NormaliseThreeScaled)(third, third, 0.2f);
    ::nfs::Named<CrossFn>(&::nfs::math::CrossIntoFirst)(second, first, third);
    ::nfs::Named<ScaledNormaliseFn>(&::nfs::math::NormaliseThreeScaled)(second, second, 0.2f);

    void* const record = ::nfs::render::FrameArena::AllocateMatrices(1u);
    if (record == nullptr) {
        return;
    }

    ::nfs::Named<ScaleFn>(&::nfs::math::Scale3InPlaceOwn)(third, breath);
    ::nfs::Named<ScaleFn>(&::nfs::math::Scale3InPlaceOwn)(second, breath);
    ::nfs::Named<ScaleFn>(&::nfs::math::Scale3InPlaceOwn)(first, breath);

    auto* const matrix = static_cast<volatile unsigned*>(record);
    WriteRow<false>(matrix + 0, third, 0u);
    WriteRow<true>(matrix + 4, second, 0u);
    void* const submitView = WriteHeadingRow(matrix + 8, first, viewCell);
    WriteRow<true>(matrix + 12, local, 0x3f800000u);

    // Matrix stores after the native S4 snapshot cannot change this held view.
    ::nfs::render::ModelRenderer::PrepareVisibleElements(submitView,
        reinterpret_cast<::nfs::render::SceneModel*>(At<void*>(self, 0x64)),
        record, nullptr, 0u, nullptr);
    At<unsigned char>(self, 0x364) = 1u;
}

void Gps::PublishArrow(void* view) {
    void* volatile outgoing = view;
    PublishArrowIncoming(&outgoing);
}

}  // namespace nfs::ai
