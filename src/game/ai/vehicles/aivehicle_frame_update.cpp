#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/turn_units.h"
#include "game/ai/vehicles/aivehicle.h"

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/runtime/original_data/objects.h"

namespace nfs::math { long double TableAngleScrubbed(float, float); }

namespace nfs::ai {
namespace {
using TableAngleFn = long double(float first, float second);
using QueryFn = void* NFS_THISCALL (*)(void*);
using FetchFn = void NFS_THISCALL (*)(void*, unsigned*);

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
inline float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}
template <class Fn>
Fn Slot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn>(table[offset / 4]);
}
}  // namespace

// One invocation owns the raw step and the callback's three-word output.
struct AIVehicle::FrameUpdate {
    AIVehicle* self;
    unsigned argument;
    void* body;
    unsigned place[3];
    void* const* bodyTable;
    float heading;
    static_assert(sizeof place == 0x0c);

    void CaptureBody();
    void CaptureHeading();
    void FilterMotion();
    void ForwardSimplePhysics();
};

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::FrameUpdate::CaptureBody() {
    void* const source = self->field_34;
    body = Slot<QueryFn>(source, 0x54)(source);
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::FrameUpdate::CaptureHeading() {
    Slot<FetchFn>(body, 0x34)(body, place);

    const long double turn = ::nfs::Named<TableAngleFn>(
        &::nfs::math::TableAngleScrubbed)(AsFloat(place[0]), AsFloat(place[2]));
    bodyTable = *reinterpret_cast<void* const* const*>(body);
    // Multiply the ST0 answer before its single DWORD store.
    asm volatile("fmuls %[fullTurn]\n\t"
                 "fstps %[heading]"
                 : [heading] "=m"(heading)
                 : "t"(turn),
                   [fullTurn] "m"(::nfs::math::turnUnits.radiansPerTurn)
                 : "st", "memory");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::FrameUpdate::FilterMotion() {
    const float* const axis =
        static_cast<const float*>(
            reinterpret_cast<QueryFn>(bodyTable[0x28 / 4])(body));

    // Preserve memory operand order, rate FSTs that keep ST0 wide, peak
    // depth two, and each original status-word wrap branch.
    asm volatile(
        "flds %[rate]\n\t"
        "flds %[axis]\n\t"
        "fsubs %[position]\n\t"
        "fmuls %[gain]\n\t"
        "fmuls %[elapsed]\n\t"
        "fadds %[rate]\n\t"
        "fxch %%st(1)\n\t"
        "fmuls %[damping]\n\t"
        "fmuls %[elapsed]\n\t"
        // GAS fsubrp encodes Intel fsubp st(1),st (DE E9).
        "fsubrp %%st, %%st(1)\n\t"
        "fsts %[rate]\n\t"
        "fmuls %[elapsed]\n\t"
        "fadds %[position]\n\t"
        "fstps %[position]\n\t"
        "flds %[heading]\n\t"
        "fcoms %[lower]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 1f\n\t"
        "flds %[headingPosition]\n\t"
        "fcomps %[upper]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "je 2f\n\t"
        "1: fcoms %[upper]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 3f\n\t"
        "flds %[headingPosition]\n\t"
        "fcomps %[lower]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 3f\n\t"
        "2: movl $0, %[headingRate]\n\t"
        "jmp 4f\n\t"
        "3: flds %[headingRate]\n\t"
        "fxch %%st(1)\n\t"
        "fsubs %[headingPosition]\n\t"
        "fmuls %[headingGain]\n\t"
        "fmuls %[elapsed]\n\t"
        "fadds %[headingRate]\n\t"
        "fxch %%st(1)\n\t"
        "fmuls %[headingDamping]\n\t"
        "fmuls %[elapsed]\n\t"
        "fsubrp %%st, %%st(1)\n\t"
        "fsts %[headingRate]\n\t"
        "fmuls %[elapsed]\n\t"
        "fadds %[headingPosition]\n\t"
        "4: fstps %[headingPosition]"
        : [rate] "+m"(At<float>(self, 0xf0)),
          [position] "+m"(At<float>(self, 0xec)),
          [headingRate] "+m"(At<float>(self, 0x100)),
          [headingPosition] "+m"(At<float>(self, 0xfc))
        : [axis] "m"(axis[1]), [elapsed] "m"(argument),
          [gain] "m"(At<float>(self, 0xf4)),
          [damping] "m"(At<float>(self, 0xf8)),
          [headingGain] "m"(At<float>(self, 0x104)),
          [headingDamping] "m"(At<float>(self, 0x108)),
          [heading] "m"(heading),
          [upper] "m"(Global<float>(NFS_AT_INT(sharedHalfPi))),
          [lower] "m"(Global<float>(NFS_AT_INT(rdata_00891658)))
        : "eax", "st", "st(1)", "cc", "memory");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicle::FrameUpdate::ForwardSimplePhysics() {
    // The original forwards the untouched elapsed DWORD after both filters.
    volatile unsigned elapsedWord = argument;
    ::nfs::ai::AIVehicle::UpdateSimplePhysics(
        self, __builtin_bit_cast(float, elapsedWord));
}

// 4292A0: raw elapsed word, two filters, then simple physics.
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL AIVehicle::Update(AIVehicle* self, unsigned argument) {
    FrameUpdate operation;
    operation.self = self;
    operation.argument = argument;
    operation.CaptureBody();
    operation.CaptureHeading();
    operation.FilterMotion();
    operation.ForwardSimplePhysics();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004292a0, nfs::ai::AIVehicle::Update);
NFS_DIAGNOSTIC_CODE(0x004292a0, nfs::ai::AIVehicle::Update);
NFS_BIND_CODE(0x0043ce60, nfs::ai::AIVehicle::Update);
NFS_DIAGNOSTIC_CODE(0x0043ce60, nfs::ai::AIVehicle::Update);
