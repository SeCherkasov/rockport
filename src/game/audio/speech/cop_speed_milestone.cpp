#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/nis/eaxcop.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio { bool IsVehicleTypeOK_7050d0(); }
namespace nfs::math { long double RandomScaled(float); }

namespace nfs::nis {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
float ReadFloat(unsigned address) {
    return *reinterpret_cast<const volatile float*>(address);
}

// The native false exit carries the whole current provider EAX, not only AL.
__attribute__((naked, noipa)) unsigned GameAllowsMilestoneReply() {
    asm volatile("jmp %P0" : : "i"(&audio::IsVehicleTypeOK_7050d0));
}

struct SpeedMilestoneRecord {
    unsigned speaker;
    unsigned subject;
    unsigned location;
    unsigned milestone;
    unsigned units;
};
static_assert(sizeof(SpeedMilestoneRecord) == 0x14);

unsigned CountPassedThresholds(const volatile float& speed) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto& thresholds = *reinterpret_cast<const volatile float (*)[11]>(0x008B2660u);
#else
    static constexpr float thresholds[] = {
        100.0f, 120.0f, 140.0f, 160.0f, 180.0f, 200.0f,
        220.0f, 240.0f, 260.0f, 280.0f, 300.0f
    };
#endif
    unsigned passed = 0;
    for (const volatile float& threshold : thresholds) {
        unsigned short status;
        // Native7181F6/7182A4: ordered FCOMP also preserves QNaN invalid
        // and publishes C0/C2/C3 before the AH05 parity decision.
        asm volatile("flds %[speed]\n\tfcomps %[threshold]\n\tfnstsw %%ax"
            : "=a"(status)
            : [speed] "m"(speed), [threshold] "m"(threshold)
            : "st", "memory");
        if (__builtin_parity((status >> 8) & 0x05u) != 0) break;
        ++passed;
    }
    return passed;
}

void GradeSpeed(SpeedMilestoneRecord& record, unsigned speedBits, bool metric) {
    union EncodedSpeed {
        unsigned bits;
        float value;
    };
    volatile EncodedSpeed speed;
    speed.bits = speedBits;
    if (metric) {
        record.units = 4;
        // Native7181E4 publishes the converted value to a DWORD before grading.
        speed.value = static_cast<long double>(speed.value) *
                      ReadFloat(NFS_AT(rdata_008A0298));
    } else {
        record.units = 2;
    }
    const unsigned passed = CountPassedThresholds(speed.value);
    if (passed == 0) {
        record.milestone = 1;
        record.units = 1;
        return;
    }
    // Keep the random result wide through the comparison, as at7182F1.
    const long double draw = math::RandomScaled(1.0f);
    const auto& half = *reinterpret_cast<const volatile float*>(
        NFS_AT(sharedFloatHalf));
    unsigned short status;
    // Consume the wide ST0 reply exactly as native7182F1; FCOMP sets the
    // x87 condition status and raises invalid for either kind of NaN.
    asm volatile("fcomps %[half]\n\tfnstsw %%ax"
        : "=a"(status) : "t"(draw), [half] "m"(half) : "st", "memory");
    if ((status & 0x4100u) == 0) record.units = 1;
    record.milestone = 2u << ((passed - 1u) & 31u);
}
}  // namespace

unsigned EAXCop::ReportSpeedMilestone() {
    const unsigned registry = Read(NFS_AT_INT(bss_0091CF90));
    if (registry == 0) return registry;
    const unsigned context = Read(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (context == 0) return registry;
    const unsigned holder = Read(context + 0x230u);
    if (holder == 0) return holder;
    const unsigned subject = Read(holder);
    if (subject == 0) return holder;
    const unsigned permitted = GameAllowsMilestoneReply();
    if (static_cast<unsigned char>(permitted) == 0) return permitted;

    // Context/subject are held across the gate; registry is deliberately fresh.
    const unsigned location = Read(context + 0x170u);
    const unsigned speaker = Read(reinterpret_cast<unsigned>(this) + 0xcu);
    const unsigned locationCode = Read(location + 0x40u);
    const unsigned currentRegistry = Read(NFS_AT_INT(bss_0091CF90));
    const unsigned speedBits = Read(context + 0x108u);
    const unsigned settings = Read(currentRegistry + 0x10u);
    const bool metric = ReadByte(settings + 0x3bu) == 1;
    SpeedMilestoneRecord record;
    record.speaker = speaker;
    record.subject = subject;
    record.location = locationCode;
    GradeSpeed(record, speedBits, metric);
    return reinterpret_cast<unsigned>(audio::ScheduledSpeechEvent::Schedule(
        sizeof(record), &record, ::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_VehicleReport), ::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_VehicleReport>(), this));
}

unsigned NFS_THISCALL EAXCop::ReportSpeedMilestoneEntry(EAXCop* self) {
    return self->ReportSpeedMilestone();
}
}  // namespace nfs::nis

NFS_BIND_CODE(0x00718150, nfs::nis::EAXCop::ReportSpeedMilestoneEntry);
NFS_DIAGNOSTIC_CODE(0x00718150, nfs::nis::EAXCop::ReportSpeedMilestoneEntry);
