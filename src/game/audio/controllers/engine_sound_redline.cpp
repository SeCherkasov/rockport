#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::UpdateRedline(const volatile unsigned& word) { UpdateEngineSoundRedline(*this, word); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/controllers/engine_sound_detail.h"
#include "game/audio/curves/envelope_profiles.h"
#include "game/math/scalar/integer_conversion_x87.h"
namespace nfs::math { void NFS_THISCALL PublishClampedInterpolation(void*); }
namespace nfs::audio {
void NFS_THISCALL AdvanceTween_4b0320(void*, float);
void NFS_THISCALL Construct_4b02b0(void*, void*, void*, int, void*);
using namespace enginedetail;
namespace {
// Native4BC731/760/7E0/818: shape is already pending while duration remains
// on ST0 and _ftol runs; the from value is read again after conversion.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void EngageRpm(EngineSoundController* self, unsigned answer) {
    asm volatile("flds %[answer]\n\tpushl $0\n\tfmuls 264(%%esi)\n\tfmuls %[scale]\n\t"
                 "call " NFS_ASM_TRUNCATE_X87 "\n\tpushl %%eax\n\tmovl 264(%%esi),%%eax\n\t"
                 "pushl $0x3e199998\n\tpushl %%eax\n\tleal 244(%%esi),%%ecx\n\tcall %P[start]"
        : : "S"(self), [answer] "m"(answer), [scale] "m"(NFS_OBJ(sharedFloat450)), [start] "i"(&Construct_4b02b0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void EngageTorque(EngineSoundController* self, unsigned answer) {
    asm volatile("flds %[one]\n\tfsubs 236(%%esi)\n\tpushl $0\n\tfmuls %[answer]\n\tfmuls %[scale]\n\t"
                 "call " NFS_ASM_TRUNCATE_X87 "\n\tmovl 236(%%esi),%%ecx\n\tpushl %%eax\n\t"
                 "pushl $0x3f59999a\n\tpushl %%ecx\n\tleal 216(%%esi),%%ecx\n\tcall %P[start]"
        : : "S"(self), [answer] "m"(answer), [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface)),
            [scale] "m"(NFS_OBJ(sharedFloat120)), [start] "i"(&Construct_4b02b0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseRpm(EngineSoundController* self) {
    asm volatile("flds %[one]\n\tmovb $0,212(%%esi)\n\tfsubs 264(%%esi)\n\tpushl $0\n\tfmuls %[scale]\n\t"
                 "call " NFS_ASM_TRUNCATE_X87 "\n\tpushl %%eax\n\tmovl 264(%%esi),%%eax\n\t"
                 "pushl $0x3f800000\n\tpushl %%eax\n\tleal 244(%%esi),%%ecx\n\tcall %P[start]"
        : : "S"(self), [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface)), [scale] "m"(NFS_OBJ(earlySharedFloatFifty)), [start] "i"(&Construct_4b02b0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReleaseTorque(EngineSoundController* self) {
    asm volatile("flds 236(%%esi)\n\tfmuls %[scale]\n\tpushl $0\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\t"
                 "movl 236(%%esi),%%ecx\n\tpushl %%eax\n\tpushl $0\n\tpushl %%ecx\n\t"
                 "leal 216(%%esi),%%ecx\n\tcall %P[start]"
        : : "S"(self), [scale] "m"(NFS_OBJ(earlySharedFloatFifty)), [start] "i"(&Construct_4b02b0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native4BC840..857 transports one held raw word to both Tween RET4 calls.
// Keep that word in EDI across the first callback, without x87 conversion.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AdvanceEnvelopes(EngineSoundController* self, unsigned elapsedWord) {
    asm volatile("pushl %%edi\n\tleal 244(%%esi),%%ecx\n\tcall %P[advance]\n\t"
                 "pushl %%edi\n\tleal 216(%%esi),%%ecx\n\tcall %P[advance]"
        : : "S"(self), "D"(elapsedWord), [advance] "i"(&AdvanceTween_4b0320)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
void EngineSoundController::UpdateRedline(const volatile unsigned& elapsedWord) {
    auto* self = this; Hold(self);
    const unsigned char engaged = self->redlining;
    void* owner = self->base.owner;
    self->previousRedlining = engaged;
    if (At<int>(owner, 0x14) == 3) return;
    if (engaged == 0) {
        const int state = At<int>(self->settings, 0x38);
        const bool ready = state == 0 && At<int>(self->base.car, 0x6c) != At<int>(At<void*>(owner, 0x34), 0x1fc);
        if (ready && Slot<RateFn>(self, 0x44)(self) > NFS_OBJ(rdata_00896470, .field_00)) {
            self->redlining = 1;
            auto& curve = EngineRedlineCurve();
            curve.input = static_cast<float>(At<int>(self->base.car, 0x6c));
            math::PublishClampedInterpolation(&curve);
            const unsigned answer = RawWord(&curve, offsetof(RangeCurve, value));
            EngageRpm(self, answer);
            EngageTorque(self, answer);
            self->risingRpm = 1;
            StoreWord(&self->rpmSlew, 0, 0u);
        }
    } else {
        const bool falling = Slot<RateFn>(self, 0x44)(self) < NFS_OBJ(rdata_00896470, .field_00);
        if ((falling || At<int>(self->settings, 0x38) != 0) && self->redlining != 0) {
            ReleaseRpm(self);
            ReleaseTorque(self);
        }
    }
    // Native4BC840 captures physical incoming S4 once, after all callbacks.
    unsigned held = elapsedWord; Hold(held);
    AdvanceEnvelopes(self, held);
}
}  // namespace nfs::audio

#endif
