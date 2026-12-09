#if defined(__i386__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/controllers/object_position_sound_controller.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double Distance2(const float*, const float*);
}
namespace nfs::audio {
unsigned Entry_4d6130(unsigned);
void NFS_THISCALL UpdateHeading_4b5d70(void*);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef unsigned short Half __attribute__((may_alias));
struct __attribute__((may_alias)) PositionOutput {
    Word farDistance, nearDistance;
    Word farHeading, nearHeading;
    Word unk_10;
    Word control14, control18;
    Word unk_1c[3];
    Word control28;
};
static_assert(offsetof(PositionOutput, nearHeading) == 0x0c);
static_assert(offsetof(PositionOutput, control28) == 0x28);

template<class T> inline T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
inline volatile Word& Global(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
inline volatile ObjectPositionSoundController* View(ObjectPositionSoundController* self) {
    return self;
}
inline volatile PositionOutput* Output(ObjectPositionSoundController* self) {
    return Held(reinterpret_cast<volatile PositionOutput*>(View(self)->base.output));
}

// Each pointer is fresh: an output store may alias the controller's output
// member, just as publication of reference can alias its segment member.
unsigned ClearUnavailablePosition(ObjectPositionSoundController* self) {
    Output(self)->nearHeading = 0;
    auto* secondOutput = Output(self);
    secondOutput->nearDistance = ~0u;
    Output(self)->farHeading = 0;
    Output(self)->farDistance = ~0u;
    return reinterpret_cast<unsigned>(secondOutput);
}
unsigned FinishPosition(ObjectPositionSoundController* self, unsigned reply) {
    if (View(self)->unk_2c != nullptr) return reply;
    Output(self)->control14 = 0;
    auto* secondOutput = Output(self);
    secondOutput->control18 = 0;
    Output(self)->control28 = 0;
    return reinterpret_cast<unsigned>(secondOutput);
}
void SelectReferencePair(ObjectPositionSoundController* self,
                         unsigned referenceBase, unsigned headingBase) {
    const unsigned referenceIndex = Held(View(self)->segment);
    Global(NFS_AT(bss_00912134)) = referenceBase + referenceIndex * 8u;
    const unsigned headingIndex = Held(View(self)->segment);
    Global(NFS_AT(bss_00912130)) = headingBase + headingIndex * 8u;
}

// EDX action:0 finished,1 near then far,2 far only. Low EAX preserves the
// native answer on the paths that need no heading/distance callbacks.
__attribute__((noipa, force_align_arg_pointer))
unsigned long long BeginPositionDistances(ObjectPositionSoundController* self,
                                          unsigned liveEntry) {
    if (liveEntry == 0) return ClearUnavailablePosition(self);
    const auto* place = Held(View(self)->position);
    if (place == nullptr) return ClearUnavailablePosition(self);
    Global(NFS_AT(bss_00912828)) =
        *reinterpret_cast<const volatile Word*>(place);
    place = Held(View(self)->position);
    const unsigned y = Held(reinterpret_cast<const volatile Word*>(place)[1]);
    const unsigned mode = Held(Global(NFS_AT(bss_009121CC)));
    Global(NFS_AT(bss_00912828, 4)) = y;
    if (mode > 3u) return FinishPosition(self, mode);
    if (mode <= 1u) {
        SelectReferencePair(self,
            mode == 0 ? NFS_ADDR(ListenerProjections().points)
                      : NFS_ADDR(ListenerReferences().pointCopies),
            mode == 0 ? NFS_ADDR(ListenerReferences().directionCopies)
                      : NFS_ADDR(ListenerProjections().flatDirections));
        return 1ull << 32;
    }
    SelectReferencePair(self, NFS_ADDR(ListenerReferences().carDeltas),
                         NFS_ADDR(ListenerProjections().flatDirections));
    return 2ull << 32;
}

__attribute__((noipa, force_align_arg_pointer))
unsigned PublishPositionHeading(ObjectPositionSoundController* self,
                                 unsigned near) {
    const unsigned heading = Held(*reinterpret_cast<const volatile Half*>(
        NFS_AT(bss_00912138)));
    auto* output = Output(self);
    if (near != 0) output->nearHeading = heading;
    else output->farHeading = heading;
    return Global(NFS_AT(bss_00912134));
}
__attribute__((noipa, force_align_arg_pointer))
void PublishNearAndSelectFar(ObjectPositionSoundController* self,
                              unsigned distance) {
    Output(self)->nearDistance = distance;
    SelectReferencePair(self, NFS_ADDR(ListenerCarPlanarPositions()),
                         NFS_ADDR(ListenerReferences().flatCarPlaces));
}
__attribute__((noipa, force_align_arg_pointer))
unsigned PublishFarAndFinish(ObjectPositionSoundController* self,
                             unsigned distance) {
    Output(self)->farDistance = distance;
    return FinishPosition(self, distance);
}
}  // namespace

// L=S-8 after the native ESI/EDI saves. Calls with game-visible packets occur
// at L; only the C++ stages run below a separate private outgoing area.
#define POSITION_PRIVATE_STAGE(target, second) \
    "sub $96,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t" \
    "push " second "\n\t.cfi_adjust_cfa_offset 4\n\t" \
    "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\tcall %P" #target "\n\t" \
    "add $104,%%esp\n\t.cfi_adjust_cfa_offset -104\n\t"
#define POSITION_DISTANCE \
    "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
    "push $" NFS_ASM_AT(bss_00912828, +0x0, 0x00912828) "\n\t.cfi_adjust_cfa_offset 4\n\t" \
    "call %P4\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
    "fmuls " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\t" \
    "call " NFS_ASM_TRUNCATE_X87 "\n\t"

unsigned NFS_THISCALL ObjectPositionSoundController::UpdateDistances(
    ObjectPositionSoundController*) {
    asm volatile(
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tmov 0x44(%%esi),%%eax\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 7,-12\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\txor %%edi,%%edi\n\t"
        POSITION_PRIVATE_STAGE(1, "%%eax")
        "test %%edx,%%edx\n\tje 2f\n\tcmp $1,%%edx\n\tjne 1f\n\t"
        "mov %%esi,%%ecx\n\tcall %P2\n\t"
        POSITION_PRIVATE_STAGE(3, "$1")
        POSITION_DISTANCE
        POSITION_PRIVATE_STAGE(5, "%%eax")
        "1: mov %%esi,%%ecx\n\tcall %P2\n\t"
        POSITION_PRIVATE_STAGE(3, "$0")
        POSITION_DISTANCE
        POSITION_PRIVATE_STAGE(6, "%%eax")
        "2: pop %%edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 7\n\t"
        "pop %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret\n\t"
        : : "i"(&Entry_4d6130), "i"(&BeginPositionDistances),
            "i"(&UpdateHeading_4b5d70), "i"(&PublishPositionHeading),
            "i"(&::nfs::math::Distance2), "i"(&PublishNearAndSelectFar),
            "i"(&PublishFarAndFinish));
}
#undef POSITION_DISTANCE
#undef POSITION_PRIVATE_STAGE
}  // namespace nfs::audio
NFS_BIND_CODE(0x004b5e50, nfs::audio::ObjectPositionSoundController::UpdateDistances);
NFS_DIAGNOSTIC_CODE(0x004b5e50, nfs::audio::ObjectPositionSoundController::UpdateDistances);

#endif
