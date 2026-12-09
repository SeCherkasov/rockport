#if defined(__x86_64__)
#include "game/audio/controllers/engine_sound_controller.h"
namespace nfs::audio {
void EngineSoundController::UpdateRpm(const volatile unsigned& word) { UpdateEngineSoundRpm(*this, word); }
}
#else
#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/controllers/engine_sound_detail.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
namespace nfs::math { float ClampToMargin(float, float, float); }
namespace nfs::audio {
using namespace enginedetail;
namespace {
using ClampFn = float(float, float, float);
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);      // 0.0f
constexpr auto kCeiling = NFS_DATA_LOCATION(sharedFloat999);   // 999.0f
constexpr auto kFloor = NFS_DATA_LOCATION(rdata_0089643C);     // 60.0f
constexpr auto kKeep = NFS_DATA_LOCATION(sharedFloat0p95);      // 0.95f
constexpr auto kTake = NFS_DATA_LOCATION(earlySharedFloat0p05);      // 0.05f
constexpr auto kSlewTop = NFS_DATA_LOCATION(sharedNumeric200);   // 200.0f
constexpr auto kIdle = NFS_DATA_LOCATION(rdata_00896480);      // 1000.0f
constexpr auto kSpan = NFS_DATA_LOCATION(rdata_008970C8);      // 1/9000
constexpr auto kRamp = NFS_DATA_LOCATION(rdata_0089644B, 0x1);      // 0.7f
constexpr auto kRampScale = NFS_DATA_LOCATION(rdata_008970C4); // 1/0.7

// Native4BC9AB..A1C keeps the three cdecl words across FST and the limit
// load. Compare the wide result after publishing its rounded RPM slew.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned MoveSlew(EngineSoundController* self, unsigned rising) {
    unsigned equal;
    asm volatile("pushl $0x42480000\n\tcmpl $0,%[rising]\n\tje 1f\n\t"
                 "movl 276(%%esi),%%edx\n\tpushl $0x43480000\n\tpushl %%edx\n\t"
                 "call %P[move]\n\tfsts 276(%%esi)\n\tflds %[top]\n\tjmp 2f\n\t"
                 "1: movl 276(%%esi),%%eax\n\tpushl $0\n\tpushl %%eax\n\t"
                 "call %P[move]\n\tfsts 276(%%esi)\n\tflds %[zero]\n\t"
                 "2: addl $12,%%esp\n\tfxch %%st(1)\n\tfucompp\n\tfnstsw %%ax\n\t"
                 "testb $0x44,%%ah\n\tsetnp %%al\n\tmovzbl %%al,%%eax"
        : "=a"(equal)
        : "S"(self), [rising] "m"(rising), [move] "i"(&math::ClampToMargin),
          [top] "m"(Global<const float>(NFS_LOCATION_ADDRESS(kSlewTop))), [zero] "m"(NFS_OBJ(sharedFloatZero))
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return equal;
}
}
void EngineSoundController::UpdateRpm(const volatile unsigned& elapsedWord) {
    auto* engine = this;
    Hold(engine);
    void* self = engine;
    void* const unit = engine->settings;

    // The four bytes the original keeps at [esp+0x8].
    float reading;
    if (unit != nullptr && At<int>(unit, 0x38) != 0) {
        reading = Word(unit, 0x9c);
    } else {
        void* const box = engine->stateSource;
        if (box != nullptr && At<int>(box, 0x84) != 0) {
            reading = Word(box, 0x44);
        } else {
            reading = Word(engine->base.car, 0x64);
        }
    }

    if (engine->quiet != 0 &&
        At<int>(::nfs::Opaque(unit), 0x38) == 0) {
        const float wanted = Word(engine->base.car, 0x64);
        const long double answer = Slot<RateFn>(self, 0x44)(self);

        volatile float answerSlot = static_cast<float>(answer);
        asm volatile("" : "+m"(answerSlot) : : "memory");
        const float held = answerSlot;

        if (wanted > answer + Constant(NFS_LOCATION_ADDRESS(kCeiling))) {
            volatile float slot = answer + Constant(NFS_LOCATION_ADDRESS(kCeiling));
            reading = slot;
        } else if (wanted < Wide(held) - Constant(NFS_LOCATION_ADDRESS(kFloor))) {
            volatile float slot = Wide(held) - Constant(NFS_LOCATION_ADDRESS(kFloor));
            reading = slot;
        } else {
            reading = wanted;
        }
    }

    ::nfs::StoreWord(self, 0x11c, RawWord(self, 0x118));

    const long double total = Wide(reading) + Wide(engine->rpmLfo) +
                              Wide(engine->compression.value) +
                              Wide(engine->rpmLfo);
    engine->rpm = static_cast<float>(total);
    engine->smoothedRpm = static_cast<float>(
        Wide(engine->smoothedRpm) * Constant(NFS_LOCATION_ADDRESS(kKeep)) + total * Constant(NFS_LOCATION_ADDRESS(kTake)));

    // The four bytes the original keeps at [esp+0xc]; it opens holding the
    // reading, and three of the four arms below leave it that way.
    float target = reading;

    void* const again = ::nfs::Opaque(engine->settings);
    const int mode = At<int>(again, 0x38);
    if (mode == 2 || mode == 1) {
        target = Word(again, 0x160);
    } else if (At<int>(::nfs::Opaque(engine->stateSource), 0x84) == 1) {
        target = Word(engine->base.car, 0x64);
    } else if (engine->redlining != 0) {
        const unsigned rising = engine->risingRpm;
        if (MoveSlew(engine, rising) != 0) engine->risingRpm = rising == 0 ? 1 : 0;
        volatile float slot = Wide(reading) - Wide(At<float>(self, 0x114));
        target = slot;
    }

    auto* const ring = reinterpret_cast<math::Average*>(
        static_cast<unsigned char*>(self) + 0xa0);
    ring->Record(__builtin_bit_cast(unsigned, target));
    Slot<TickFn>(ring, 0x04)(ring);

    void* const record = At<void*>(engine->base.owner, 0x34);
    const long double normalised =
        (Wide(Word(self, 0xac)) - Constant(NFS_LOCATION_ADDRESS(kIdle))) * Constant(NFS_LOCATION_ADDRESS(kSpan));

    if (At<int>(record, 0x228) != 0) {
        At<float>(engine->base.car, 0x74) =
            static_cast<float>(normalised);
        return;
    }

    if (engine->rollingStart != 0) {
        At<float>(engine->base.car, 0x74) = At<float>(record, 0x1dc);
        return;
    }

    if (!(engine->countdown > Constant(NFS_LOCATION_ADDRESS(kZero)))) {
        At<float>(engine->base.car, 0x74) =
            static_cast<float>(normalised);
        return;
    }

    // `fst` again: the countdown is put down narrow and tested wide. The
    // Volatile publication plus the barrier requires the later rounded readback.
    const long double left = Wide(engine->countdown) - Wide(FromBits(elapsedWord));
    At<volatile float>(self, 0xc8) = static_cast<float>(left);
    asm volatile("" : : : "memory");
    if (left < Constant(NFS_LOCATION_ADDRESS(kZero))) {
        ::nfs::StoreWord(self, 0xc8, 0u);
    }

    void* const carried = At<void*>(engine->base.owner, 0x34);
    const long double ramp =
        (Constant(NFS_LOCATION_ADDRESS(kRamp)) - Wide(engine->countdown)) * Constant(NFS_LOCATION_ADDRESS(kRampScale));
    At<float>(engine->base.car, 0x74) = static_cast<float>(
        ramp * (normalised - Wide(At<float>(carried, 0x1dc))) +
        Wide(At<float>(carried, 0x1dc)));
}

}  // namespace nfs::audio

#endif
