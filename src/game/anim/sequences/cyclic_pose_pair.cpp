#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/resources/animation_scratch_buffers.h"
#include "game/anim/sequences/cyclic_pose_pair.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void MultiplyQuaternions(const float*, const float*, float*);
}
namespace nfs::sweep39 {
void NFS_THISCALL SeekTableSpan_49c290(void*, float);
}
namespace nfs::anim {
namespace {
using CountSpans = int NFS_THISCALL(void*, unsigned, unsigned, unsigned);
// The whole caller consumes physical ST0 before its own FSUB/FSTP32.
// long double transports that value without inserting a float return spill.
using WrapPhase = long double NFS_THISCALL(void*, unsigned, unsigned, unsigned);
using SampleTrack = unsigned NFS_THISCALL(void*, unsigned, void*, const void*);
using BlendPose = void(int, unsigned, void*, void*, void*, const void*);

struct PhasePacket { unsigned high; unsigned value; };
struct LocalTimePacket { unsigned value; unsigned period; };
struct PairSample {
    CyclicPosePair* const state;
    volatile unsigned* const arguments;

    LocalTimePacket PrepareTime() {
        const unsigned incoming = arguments[0];
        state->inputTime = incoming;
        if (state->firstTrack == nullptr)
            ::nfs::sweep39::SeekTableSpan_49c290(state, 0.0f);
        LocalTimePacket time;
        // Seek may change original S4. The rounded local time replaces that
        // same public word, and the span packet holds its next DWORD read.
        asm volatile("flds %[time]\n\tfadds %[offset]\n\tfstps %[time]\n\t"
                     "flds %[two]\n\tmovl %[time],%[held]\n\t"
                     "fdivs %[frequency]\n\tfstps %[period]"
            : [time] "+m"(arguments[0]), [held] "=&r"(time.value),
              [period] "=m"(time.period)
            : [offset] "m"(state->localTimeOffset),
              [two] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatTwo))),
              [frequency] "m"(state->frequency) : "memory", "st");
        return time;
    }
    PhasePacket PreparePhase(const volatile float& length) {
        PhasePacket phase;
        // Round doubled length first. Re-read actual S4 and frequency after
        // the previous callback, then read length again for the product.
        asm volatile("flds %[length]\n\tfadd %%st(0),%%st(0)\n\t"
                     "fstps %[high]\n\tflds %[time]\n\t"
                     "fmuls %[frequency]\n\tfmuls %[length]\n\tfstps %[phase]"
            : [high] "=m"(phase.high), [phase] "=m"(phase.value)
            : [length] "m"(length), [time] "m"(arguments[0]),
              [frequency] "m"(state->frequency) : "memory", "st");
        return phase;
    }
    long double Wrap(const PhasePacket& phase) {
        // Reuse the existing controller boundary with its original ECX and
        // three unchanged DWORD packets; do not substitute the global helper.
        return CodeAt<WrapPhase>(0x0049c670u)(state, phase.value, 0, phase.high);
    }
    static void OffsetPhase(long double wrapped, const volatile float& offset,
                            volatile unsigned& phase) {
        asm volatile("fsubs %[offset]\n\tfstps %[phase]"
            : [phase] "=m"(phase) : "t"(wrapped), [offset] "m"(offset)
            : "memory", "st");
    }
    bool HasSecondContribution() const {
        unsigned char different;
        asm volatile("flds %[zero]\n\tflds %[weight]\n\tfucompp\n\t"
                     "fnstsw %%ax\n\ttest $0x44,%%ah\n\tsetp %[different]"
            : [different] "=qm"(different)
            : [zero] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero))),
              [weight] "m"(state->blendWeight) : "eax", "cc", "memory", "st", "st(1)");
        return different != 0;
    }
    static void SeedPose(void* skeleton, void* pose) {
        ::nfs::anim::SkeletonPose::GetStillPose(skeleton, pose, nullptr);
    }
    static unsigned Sample(void* track, unsigned phase, void* pose) {
        auto* const table = *static_cast<void** volatile*>(track);
        auto* const sample = reinterpret_cast<SampleTrack*>(table[6]);
        // Only AL determines success, but failure forwards the full physical
        // EAX reply. The unsigned boundary captures it without normalization.
        return sample(track, phase, pose, nullptr);
    }
    unsigned SampleAndBlend(unsigned first, void* pose,
                            void* firstSkeleton) {
        SeedPose(firstSkeleton, pose);
        unsigned reply = Sample(state->firstTrack, first, pose);
        if ((reply & 0xffu) == 0) return reply;
        if (HasSecondContribution()) {
            const volatile AnimationScratchBuffer& secondScratch = AnimationScratchBuffers()[1];
            void* const scratch = secondScratch.memory;
            SeedPose(state->skeleton, scratch);
            void* const secondTrack = state->secondTrack;
            const unsigned second = arguments[0];
            reply = Sample(secondTrack, second, scratch);
            if ((reply & 0xffu) == 0) return reply;
            const unsigned weight = state->blendWeight;
            void* const currentSkeleton = state->skeleton;
            const int bones = *reinterpret_cast<const volatile int*>(
                static_cast<const unsigned char*>(currentSkeleton) + 8);
            CodeAt<BlendPose>(0x00499c20u)(bones, weight, pose, scratch, pose, nullptr);
        }
        // A nonzero sentinel only selects the continuation; the final reply
        // comes from the quaternion copy, not from this internal stage.
        return 1;
    }
    unsigned TurnRoot(void* pose, int spans) {
        state->StepFacing(static_cast<unsigned>(spans));
        auto* const root = reinterpret_cast<unsigned*>(static_cast<unsigned char*>(pose) + 0x10);
        unsigned turned[4];
        ::nfs::math::MultiplyQuaternions(reinterpret_cast<const float*>(root),
                                       state->rootRotation, reinterpret_cast<float*>(turned));
        unsigned reply;
        // Native word-read/store order and EAX provenance: word1 supplies
        // the high24 bits; the success instruction changes only AL.
        asm volatile("movl 0(%[turned]),%%edx\n\tmovl 4(%[turned]),%%eax\n\t"
                     "movl 8(%[turned]),%%ecx\n\tmovl %%edx,0(%[root])\n\t"
                     "movl 12(%[turned]),%%edx\n\tmovl %%eax,4(%[root])\n\t"
                     "movl %%ecx,8(%[root])\n\tmovl %%edx,12(%[root])\n\tmovb $1,%%al"
            : "=&a"(reply) : [turned] "r"(turned), [root] "r"(root)
            : "ecx", "edx", "memory");
        return reply;
    }
    unsigned Run() {
        const LocalTimePacket time = PrepareTime();
        const int spans = CodeAt<CountSpans>(0x0049c4c0u)(state, time.value, 0, time.period);
        const PhasePacket firstPacket = PreparePhase(state->firstPhaseScale);
        unsigned first;
        OffsetPhase(Wrap(firstPacket), state->firstPhaseOffset, first);
        const PhasePacket secondPacket = PreparePhase(state->secondPhaseScale);
        const long double secondWrapped = Wrap(secondPacket);
        // Both public pose and current skeleton are held before the second
        // offset FSUB, exactly as4AA4AC..4AA4B9; no original S8 mirror is made.
        void* const pose = reinterpret_cast<void*>(arguments[1]);
        void* const firstSkeleton = state->skeleton;
        // The second rounded phase replaces original S4. Earlier pose/sample
        // callbacks may alter it before its late second-track packet read.
        OffsetPhase(secondWrapped, state->secondPhaseOffset, arguments[0]);
        const unsigned reply = SampleAndBlend(first, pose, firstSkeleton);
        if ((reply & 0xffu) == 0) return reply;
        return TurnRoot(pose, spans);
    }
};
} // namespace
unsigned CyclicPosePair::Run(CyclicPosePair* self, volatile unsigned* arguments) {
    return PairSample{self, arguments}.Run();
}
} // namespace nfs::anim
