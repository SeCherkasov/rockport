#if defined(__x86_64__)
#include "game/anim/sequences/cyclic_pose_pair.h"
#include "game/math/calculation.h"
#include <bit>
namespace nfs::anim {
bool SampleCyclicSamples_4aa580(void* self,unsigned time,void* pose) {
    auto& state=*static_cast<CyclicPosePair*>(self);
    auto& cursor=state.cursor;
    cursor.time=std::bit_cast<float>(time);
    if(cursor.nearer==nullptr)SeekTableSpan(cursor,0.0f);
    return math::WithPrecision([&]<class Real>() {
        volatile float local=Real(cursor.time)+Real(cursor.localTimeOffset);
        const Real quotient=Real(1)/Real(cursor.rate);
        volatile float period=quotient;
        volatile float doubled=quotient+quotient;
        (void)period;
        const int spans=WrapCountBetween(local,0.0f,doubled);
        const float firstScale=std::bit_cast<float>(cursor.firstCount);
        const float secondScale=std::bit_cast<float>(cursor.secondCount);
        volatile float firstPhase=Real(firstScale)*Real(cursor.rate)*Real(local);
        volatile float secondPhase=Real(secondScale)*Real(cursor.rate)*Real(local);
        volatile float firstHigh=Real(firstScale)+Real(firstScale);
        volatile float first=Real(WideWrapBetween(firstPhase,0.0f,firstHigh))-Real(cursor.firstReciprocal);
        volatile float secondHigh=Real(secondScale)+Real(secondScale);
        volatile float second=Real(WideWrapBetween(secondPhase,0.0f,secondHigh))-Real(cursor.secondReciprocal);
        if(!state.SamplePhases(first,second,pose))return false;
        state.StepFacing(static_cast<unsigned>(spans));
        state.TurnRoot(pose);
        return true;
    });
}
}
#else
#include "core/hook.h"
#include "game/string/formatting/formatter.h"
#include "core/original.h"
#include "game/anim/legacy/class_00895c00.h"
#include "game/anim/sequences/cyclic_pose_pair.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep39 {
float NFS_STDCALL WrapBetween_49a7f0(float value, float low, float high);
int NFS_STDCALL WrapCountBetween_49a870(float value, float low, float high);
void NFS_THISCALL SeekTableSpan_49c290(void* self, float where);
}  // namespace nfs::sweep39



// SampleCyclicSamples, zEAXSound.obj.

// 0x004AA580, 336 bytes, the cyclic controller's sampling variant: thiscall,
// two stack words (time, pose) and `ret 0x8`. It opens like 0x004AA420 --
// the time to +0x3C by a plain `mov`, the seek to nought (0x0049C290) while
// the track +0x10 is empty, the local time as time plus +0x40 rounded to
// float -- but the period is 1.0 / +0x38 (the word at 0x0089096C) kept
// rounded, and the span count folds against twice that.
//
// Four debug lines go out through 0x007C5E60 (cdecl, variadic, every float
// widened to double): the local time, +0x40 and the period; +0x30 and +0x34;
// +0x28 and +0x2C; and the two unfolded phases. The first phase is printed
// as it was rounded to float, the second as it stood on the coprocessor
// before its rounding (`fst DWORD` and then `fstp QWORD` of the same
// st(0) at 0x004AA63C).
//
// Each phase is local * +0x38 * +0x28 (resp. +0x2C), folded by 0x0049C670
// into [0, 2 * +0x28] (resp. +0x2C) and less +0x30 (resp. +0x34). Both go
// to 0x0049C390 with the pose; when that fails its own nought is the
// answer, otherwise the span step 0x004A9AF0 and the planar turn 0x0049C620
// follow and the answer is true.

namespace nfs::anim {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float AsFloat4aa580(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

using SeekFn = void NFS_THISCALL(void* self, float where);
using WrapCountFn = int NFS_STDCALL(float value, float low, float high);
using WrapFn = float NFS_STDCALL(float value, float low, float high);
// 0x0049C390, thiscall, `ret 0xC`.
using BlendSamplesFn = bool NFS_THISCALL(void* self, float first,
                                         float second, void* pose);
// 0x0049C620, thiscall, `ret 0x4`.
using TurnFn = void NFS_THISCALL(void* self, void* pose);

}  // namespace

bool NFS_THISCALL SampleCyclicSamples_4aa580(void* self, unsigned time,
                                             void* pose) {
    auto* const cyclic = static_cast<Class_00895C00*>(self);
    cyclic->field_3c = time;
    if (cyclic->field_10 == nullptr) {
        ::nfs::Named<SeekFn>(&::nfs::sweep39::SeekTableSpan_49c290)(self, 0.0f);
    }

    volatile float local = AsFloat4aa580(time) + cyclic->field_40;
    const long double quotient =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) /
        cyclic->field_38;
    volatile float period = quotient;
    volatile float doubled = quotient + quotient;
    const int spans =
        ::nfs::Named<WrapCountFn>(&::nfs::sweep39::WrapCountBetween_49a870)(local, 0.0f, doubled);

    auto* const print = &::nfs::str::format::PrintfFormatter::PrintStandard;
    print(reinterpret_cast<const char*>(NFS_AT(rdata_008961F8)),
          static_cast<double>(local),
          static_cast<double>(cyclic->field_40),
          static_cast<double>(period));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_008961DC)),
          static_cast<double>(cyclic->field_30),
          static_cast<double>(cyclic->field_34));
    print(reinterpret_cast<const char*>(NFS_AT(rdata_008961C4)),
          static_cast<double>(cyclic->field_28),
          static_cast<double>(cyclic->field_2c));

    volatile float firstPhase = static_cast<long double>(cyclic->field_28) *
                                cyclic->field_38 * local;
    const long double secondWide =
        static_cast<long double>(cyclic->field_2c) *
        cyclic->field_38 * local;
    volatile float secondPhase = secondWide;
    print(reinterpret_cast<const char*>(NFS_AT(rdata_008961A4)),
          static_cast<double>(firstPhase), static_cast<double>(secondWide));

    volatile float firstHigh = cyclic->field_28 + cyclic->field_28;
    volatile float first = ::nfs::Named<WrapFn>(&::nfs::sweep39::WrapBetween_49a7f0)(
                               firstPhase, 0.0f, firstHigh) -
                           static_cast<long double>(cyclic->field_30);
    volatile float secondHigh =
        cyclic->field_2c + cyclic->field_2c;
    volatile float second = ::nfs::Named<WrapFn>(&::nfs::sweep39::WrapBetween_49a7f0)(
                                secondPhase, 0.0f, secondHigh) -
                            static_cast<long double>(cyclic->field_34);

    if (!::nfs::CodeAt<BlendSamplesFn>(0x0049c390u)(self, first, second,
                                                     pose)) {
        return false;
    }
    static_cast<CyclicPosePair*>(self)->StepFacing(static_cast<unsigned>(spans));
    ::nfs::CodeAt<TurnFn>(0x0049c620u)(self, pose);
    return true;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004aa580, nfs::anim::SampleCyclicSamples_4aa580);
NFS_DIAGNOSTIC_CODE(0x004aa580, nfs::anim::SampleCyclicSamples_4aa580);

#endif
