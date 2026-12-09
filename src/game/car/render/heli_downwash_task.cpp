#include "game/car/render/heli_downwash_task.h"
#include <cstddef>
#include "core/hook.h"
#include "game/car/render/imodel.h"
#include "game/math/scalar/interval.h"
#include "game/sim/effect.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* Scale3InPlace(float*, float);
long double NFS_THISCALL WWorldPos_HeightAtPoint(void*, const float*);
}

namespace nfs::car {
namespace {
using AliasWord = unsigned __attribute__((may_alias));
using AliasFloat = float __attribute__((may_alias));
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
template<class Entry> Entry* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* volatile*>(object);
    return *reinterpret_cast<Entry* volatile*>(
        static_cast<unsigned char*>(table) + offset);
}
struct __attribute__((may_alias)) DownwashVector {
    float x;
    float y;
    float z;
};
AliasWord& WordAt(DownwashVector& vector, unsigned index) {
    return reinterpret_cast<AliasWord*>(&vector)[index];
}
const volatile AliasWord& InputWord(const void* vector, unsigned index) {
    return static_cast<const volatile AliasWord*>(vector)[index];
}

struct __attribute__((may_alias)) DownwashView {
    unsigned char unk_00[0x2c];
    void* volatile body;
    unsigned char unk_30[0x10];
    void* volatile originSource;
    unsigned char unk_44[8];
    IModel model;
    unsigned char unk_58[0x28];
    sim::SimEffect effect;
    unsigned unk_d8;
    void* volatile subject;
    unsigned char unk_e0[0xc];
    void* volatile task;
    unsigned char unk_f0[0x10];
    void* volatile headingSource;
};
static_assert(sizeof(DownwashVector) == 12);
static_assert(offsetof(DownwashView, body) == 0x2c);
static_assert(offsetof(DownwashView, originSource) == 0x40);
static_assert(offsetof(DownwashView, model) == 0x4c);
static_assert(offsetof(DownwashView, effect) == 0x80);
static_assert(offsetof(DownwashView, effect) + offsetof(sim::SimEffect, spent) == 0xcc);
static_assert(offsetof(DownwashView, subject) == 0xdc);
static_assert(offsetof(DownwashView, task) == 0xec);
static_assert(offsetof(DownwashView, headingSource) == 0x100);

using Query = void* NFS_THISCALL(void*);
using Vector = const void* NFS_THISCALL(void*);
using Suppressed = bool NFS_THISCALL(void*);

bool SnapshotHasGroundReference(DownwashView& view) {
    void* const body = view.body;
    const void* const position = Slot<Query>(body, 0x4c)(body);
    // Native copies all fifteen words before testing its private flag byte.
    volatile unsigned snapshot[15];
    for (unsigned i = 0; i != 15; ++i) snapshot[i] = InputWord(position, i);
    return (snapshot[12] & 1u) != 0;
}

void* SampleGroundFrame(DownwashView& view, DownwashVector& origin,
                       volatile unsigned& actualWord) {
    void* const source = view.originSource;
    const void* const from = Slot<Vector>(source, 0xc)(source);
    WordAt(origin, 0) = InputWord(from, 0);
    const unsigned y = InputWord(from, 1);
    void* const body = Held(view.body);
    WordAt(origin, 1) = y;
    WordAt(origin, 2) = InputWord(from, 2);
    void* const position = Slot<Query>(body, 0x4c)(body);
    const long double height = math::WWorldPos_HeightAtPoint(position, &origin.x);
    void* headingSource;
    // Keep height wide, capture the target between FLDS and FSUB, then make
    // the two native F32 publications in altitude/ground-height order.
    asm volatile(
        "flds %[y]\n\t"
        "movl %[source],%[held]\n\t"
        "fsub %%st(1),%%st\n\t"
        "fstps %[altitude]\n\t"
        "fstps %[y]"
        : [held] "=&r"(headingSource), [y] "+m"(origin.y),
          [altitude] "=m"(*reinterpret_cast<volatile AliasFloat*>(&actualWord))
        : [source] "m"(view.headingSource), "t"(height)
        : "st", "memory");
    return headingSource;
}

// Transport seams preserve the accepted callees' raw arguments and ST0 width.
// A typed float return here would introduce an extra F32 boundary before FSUBR.
__attribute__((naked, noipa)) long double RampWide(unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" :: "i"(&math::InverseLerp_401ae0));
}
__attribute__((naked, noipa)) float* ScaleHeading(float*, unsigned) {
    asm volatile("jmp %P0" :: "i"(&math::Scale3InPlace));
}

bool PrepareHeading(DownwashView& view, void* source, DownwashVector& heading,
                    volatile unsigned& actualWord) {
    const void* const aim = Slot<Vector>(source, 0x80)(source);
    WordAt(heading, 0) = InputWord(aim, 0);
    const unsigned y = InputWord(aim, 1);
    const unsigned altitude = actualWord;
    WordAt(heading, 1) = y;
    WordAt(heading, 2) = InputWord(aim, 2);
    const long double ramp = RampWide(altitude, 0x40a00000u, 0x41f00000u);
    unsigned short status;
    asm volatile(
        "fsubrs %[one]\n\t"
        "fsts %[strength]\n\t"
        "fcomps %[minimum]\n\t"
        "fnstsw %%ax"
        : "=a"(status),
          [strength] "=m"(*reinterpret_cast<volatile AliasFloat*>(&actualWord))
        : "t"(ramp),
          [one] "m"(*reinterpret_cast<const AliasFloat*>(NFS_AT(sharedUnitAndBaseInterface))),
          [minimum] "m"(*reinterpret_cast<const AliasFloat*>(NFS_AT(sharedFloatZero)))
        : "st", "memory");
    if ((status & 0x4100u) != 0) {
        view.effect.spent = 1;
        return false;
    }
    ScaleHeading(&heading.x, actualWord);
    return true;
}
}  // namespace

bool HeliDownwashTask::Run(void* behavior, volatile unsigned& taskWord) {
    auto* const view = Held(static_cast<DownwashView*>(behavior));
    const unsigned task = taskWord;
    if (task != reinterpret_cast<unsigned>(view->task)) return false;
    if (Slot<Suppressed>(&view->model, 0x24)(&view->model) ||
        view->headingSource == nullptr) {
        view->effect.Stop();
        return true;
    }
    if (!SnapshotHasGroundReference(*view)) {
        view->effect.spent = 1;
        return true;
    }
    DownwashVector origin;
    void* const headingSource = SampleGroundFrame(*view, origin, taskWord);
    DownwashVector heading;
    if (PrepareHeading(*view, headingSource, heading, taskWord)) {
        void* const subject = view->subject;
        view->effect.spent = 0;
        view->effect.Set(subject, &origin, &heading, 0, 0, 0);
    }
    return true;
}

__attribute__((naked)) bool NFS_THISCALL HeliDownwashTask::OnTask(void*, void*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P0\n\taddl $8,%%esp\n\tleave\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $8"
        :: "i"(&HeliDownwashTask::Run));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00693990, nfs::car::HeliDownwashTask::OnTask);
NFS_DIAGNOSTIC_CODE(0x00693990, nfs::car::HeliDownwashTask::OnTask);
