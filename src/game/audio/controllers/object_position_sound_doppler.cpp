#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/controllers/object_position_sound_detail.h"
namespace nfs::math { long double Distance3(const float*, const float*); }
namespace nfs::audio {
using namespace objectpositiondetail;
namespace {
struct DopplerFrame {
    float first[3]; unsigned gap;
    float second[3];
    float secondRounded;
    long double firstWide, secondDistanceWide;
};
// Native4BF31D..3EA: the first source pointer is pending through both
// difference triples; marker1 is pushed before its previous-distance store.
// Both packets remain pending across the second FST and the start of Y/Z^2.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CaptureDistances(ObjectPositionSoundController* self, DopplerFrame* frame) {
    asm volatile("movl 48(%%esi),%%ecx\n\tmovl 68(%%esi),%%eax\n\tflds (%%ecx)\n\tshll $4,%%eax\n\t"
                 "fsubs %c[a1](%%eax)\n\tmovl 40(%%esi),%%edx\n\tpushl %%edx\n\tfstps (%%edi)\n\t"
                 "flds 4(%%ecx)\n\tfsubs %c[a1]+4(%%eax)\n\tfstps 4(%%edi)\n\t"
                 "flds 8(%%ecx)\n\tfsubs %c[a1]+8(%%eax)\n\tfstps 8(%%edi)\n\t"
                 "flds (%%ecx)\n\tfsubs %c[a2](%%eax)\n\tfstps 16(%%edi)\n\t"
                 "flds 4(%%ecx)\n\tfsubs %c[a2]+4(%%eax)\n\tfstps 20(%%edi)\n\t"
                 "flds 8(%%ecx)\n\tmovl 52(%%esi),%%ecx\n\tfsubs %c[a2]+8(%%eax)\n\t"
                 "leal %c[m1](%%eax),%%eax\n\tpushl %%eax\n\tmovl %%ecx,56(%%esi)\n\tfstps 24(%%edi)\n\t"
                 "call %P[distance]\n\tmovl 68(%%esi),%%eax\n\tfstps 52(%%esi)\n\t"
                 "movl 40(%%esi),%%edx\n\tmovl 60(%%esi),%%ecx\n\tshll $4,%%eax\n\tpushl %%edx\n\t"
                 "addl %[m2],%%eax\n\tpushl %%eax\n\tmovl %%ecx,64(%%esi)\n\tcall %P[distance]\n\t"
                 "fsts 60(%%esi)\n\tflds 4(%%edi)\n\tmovl 76(%%esi),%%ecx\n\tfmuls 4(%%edi)\n\t"
                 "movl 84(%%esi),%%edx\n\tflds 8(%%edi)\n\taddl $16,%%esp\n\tfmuls 8(%%edi)\n\t"
                 "movl %%ecx,80(%%esi)\n\tmovl %%edx,88(%%esi)\n\tfaddp %%st,%%st(1)\n\t"
                 "flds (%%edi)\n\tfmuls (%%edi)\n\tfaddp %%st,%%st(1)\n\tfsqrt\n\tfsts 76(%%esi)\n\t"
                 "flds 24(%%edi)\n\tfmuls 24(%%edi)\n\tflds 20(%%edi)\n\tfmuls 20(%%edi)\n\t"
                 "faddp %%st,%%st(1)\n\tflds 16(%%edi)\n\tfmuls 16(%%edi)\n\tfaddp %%st,%%st(1)\n\t"
                 "fsqrt\n\tfsts %[rounded]\n\tfstps 84(%%esi)\n\tfstpt %[first]\n\tfstpt %[second]"
        : [frame] "=m"(*frame), [rounded] "=m"(frame->secondRounded),
          [first] "=m"(frame->firstWide), [second] "=m"(frame->secondDistanceWide)
        : "S"(self), "D"(frame), [a1] "i"(NFS_AT_INT(bss_00914520)),
          [a2] "i"(NFS_AT_INT(bss_00914540)), [m1] "i"(NFS_AT_INT(bss_00914560)),
          [m2] "i"(kListenerPointOperand), [distance] "i"(&math::Distance3)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
bool Reversed(ObjectPositionSoundController* self, unsigned previous, unsigned current) {
    const float zero = NFS_OBJ(sharedFloatZero);
    // Native4BF41E..45C tests the current field only after the corresponding
    // previous-sign predicate, then rereads previous for the opposite sign.
    if (ReadFloat(self, previous) < zero && ReadFloat(self, current) > zero) return true;
    return ReadFloat(self, previous) > zero && ReadFloat(self, current) < zero;
}
}
void ObjectPositionSoundController::UpdateDoppler() {
    auto* self = this; Hold(self);
    const unsigned mode = SoundChannelFlags::Masks().requested;
    if ((mode & 0x3b) != 0 || (mode & 0x34800) != 0 || self->referencePosition == nullptr) return;
    DopplerFrame frame;
    CaptureDistances(self, &frame);
    if (self->previousFirstDistance > self->firstDistance)
        self->firstLength = frame.firstWide * NFS_OBJ(earlySharedFloatNegativeOne);
    if (frame.secondDistanceWide < Wide(self->previousSecondDistance))
        self->secondLength = Wide(frame.secondRounded) * NFS_OBJ(earlySharedFloatNegativeOne);
    // The signs and published rate words consume rounded fields, not the
    // wide values that supplied the two preceding conditional publications.
    asm volatile("" : : : "memory");
    if (Reversed(self, 0x50, 0x4c)) At<unsigned>(Output(self), 0x3c) |= 0x80000000u;
    if (Reversed(self, 0x58, 0x54)) At<unsigned>(Output(self), 0x3c) |= 0x40000000u;
    const int first = math::IntegerConversion::ToInt32(Wide(ReadFloat(self, 0x4c)) * NFS_OBJ(earlySharedFloatHundred, .value));
    At<int>(Output(self), 0x34) = first;
    const int second = math::IntegerConversion::ToInt32(Wide(ReadFloat(self, 0x54)) * NFS_OBJ(earlySharedFloatHundred, .value));
    At<int>(Output(self), 0x38) = second;
}
}  // namespace nfs::audio

#endif
