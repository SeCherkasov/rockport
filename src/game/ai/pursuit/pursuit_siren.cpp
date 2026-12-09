#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/interface_list_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/ai/pursuit/pursuit_siren_interfaces.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void*);
unsigned char Speech_Manager_IsCopSpeechPlaying(unsigned);
}
namespace nfs::math { long double RandomScaled(float); }

namespace nfs::ai {
namespace {
using namespace siren;
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
void* VehicleAI(AIVehiclePursuit* self) {
    return reinterpret_cast<unsigned char*>(self) + 0x4c;
}
int Clock() { return Global<int>(NFS_AT_INT(publishedWorldClockTicks)); }
volatile float& Scalar(unsigned address) { return Global<float>(address); }
volatile unsigned& Initialization() { return Global<unsigned>(NFS_AT_INT(data_0090D974)); }
volatile float& Delay() { return Scalar(NFS_AT_INT(data_0090D970)); }
unsigned Ticks(int now, int stamp) { return unsigned(now) - unsigned(stamp); }

// FILD consumes the signed interpretation of the wrapped 32-bit subtraction.
long double Elapsed(unsigned ticks) {
    long double value;
    asm volatile("fildl %[ticks]\n\tfmuls %[scale]"
                 : "=t"(value)
                 : [ticks] "m"(ticks), [scale] "m"(Scalar(NFS_AT_INT(sharedQuarterMillisecond)))
                 : "memory");
    return value;
}
void RoundedElapsed(unsigned ticks, volatile float& value) {
    asm volatile("fildl %[ticks]\n\tfmuls %[scale]\n\tfstps %[value]"
                 : [value] "=m"(value)
                 : [ticks] "m"(ticks), [scale] "m"(Scalar(NFS_AT_INT(sharedQuarterMillisecond)))
                 : "st", "memory");
}
long double Wide(const volatile float& value) {
    long double result;
    asm volatile("flds %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}
long double QuietLimit(const volatile Attributes* attributes) {
    long double result;
    asm volatile("flds %[delay]\n\tfadds %[extension]"
                 : "=t"(result)
                 : [delay] "m"(attributes->quietDelay),
                   [extension] "m"(attributes->quietExtension) : "memory");
    return result;
}
bool Below(long double value, const volatile float& limit) {
    unsigned char answer;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[answer]"
                 : [answer] "=qm"(answer)
                 : "t"(value), [limit] "m"(limit) : "eax", "st", "cc");
    return answer != 0;
}
bool Above(long double value, const volatile float& limit) {
    unsigned char answer;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsete %[answer]"
                 : [answer] "=qm"(answer)
                 : "t"(value), [limit] "m"(limit) : "eax", "st", "cc");
    return answer != 0;
}
bool Above(long double value, long double limit) {
    unsigned char answer;
    asm volatile("fcompp\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsete %[answer]"
                 : [answer] "=qm"(answer)
                 : "t"(value), "u"(limit) : "eax", "st", "st(1)", "cc");
    return answer != 0;
}

struct DelayDraw {
    Sound* sound;
    int now;
    volatile int credit;
};
static_assert(offsetof(DelayDraw, now) == 4);
static_assert(offsetof(DelayDraw, credit) == 8);

// Native416D47/416DD9 retains the raw range packet until after FADD and
// the clock capture. The sole EH credit starts after PUSH and ends after
// FSTP. An EBP-based CFA remains valid while this pending word changes ESP.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void DrawDelay(void* payload) {
    auto* const draw = static_cast<DelayDraw*>(payload);
    const volatile Attributes* const attributes = draw->sound->attributes;
    asm volatile("pushl 164(%[attributes])\n\t"
                 "movl $0,8(%[draw])\n\t"
                 "call %P[random]\n\t"
                 "fadds 172(%[attributes])\n\t"
                 "movl %[clock],%%eax\n\t"
                 "addl $4,%%esp\n\t"
                 "fstps %[delay]\n\t"
                 "movl %%eax,4(%[draw])\n\t"
                 "movl $-1,8(%[draw])"
                 : [delay] "=m"(Delay())
                 : [draw] "S"(draw), [attributes] "D"(attributes),
                   [random] "i"(&math::RandomScaled),
                   [clock] "m"(Global<int>(NFS_AT_INT(publishedWorldClockTicks)))
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

// Native867C30 is the only unwind-map action of 416B90. Other guard bits
// survive both the exceptional reset and this addressable cleanup entry.
unsigned ResetSirenInitialization() {
    const unsigned retained = Initialization() & ~1u;
    Initialization() = retained;
    return retained;
}
namespace {
void UndoDelayDraw(void* payload) {
    if (static_cast<DelayDraw*>(payload)->credit == 0) ResetSirenInitialization();
}
int Reroll(Sound* sound, bool first) {
    DelayDraw draw{sound, 0, -1};
    if (first) platform::RunWithRuntimeCleanup(&DrawDelay, &UndoDelayDraw, &draw);
    else DrawDelay(&draw);
    return draw.now;
}
const race::RaceParameters* Race() {
    void* const session = Global<void*>(static_cast<int>(::nfs::race::PublishedRaceStatus::Address()));
    return *reinterpret_cast<const race::RaceParameters* const volatile*>(
        static_cast<unsigned char*>(session) + 0x1968);
}
bool SpeechPlaying(void* target) {
    return TableOf<TargetTable>(target).speaking(target) != 0 ||
           TableOf<TargetTable>(target).answering(target) != 0 ||
           audio::Speech_Manager_IsCopSpeechPlaying(0xa0) != 0 ||
           audio::Speech_Manager_IsCopSpeechPlaying(0xd6) != 0 ||
           audio::Speech_Manager_IsCopSpeechPlaying(0xde) != 0 ||
           audio::Speech_Manager_IsCopSpeechPlaying(0x40) != 0;
}
}  // namespace

struct AIVehiclePursuit::SirenFrame {
    void* target;
    siren::Sound* sound;
    void* vehicle;
    bool dday;
    bool registeredOwner;
    bool keepSchedule;
};

void AIVehiclePursuit::CaptureSirenFrame(SirenFrame& frame) {
    void* const ai = VehicleAI(this);
    frame.target = siren::TableOf<siren::AITable>(ai).target(ai);
    frame.sound = Global<siren::Sound*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    frame.vehicle = siren::TableOf<siren::AITable>(ai).vehicle(ai);
    frame.dday = false;
    frame.keepSchedule = true;
    if (const auto* const race = Race()) {
        // The first answer is dropped. Reload the session and race after it.
        race->ReadFlag(0x2b1f54f6u, 7u);
        frame.dday = static_cast<unsigned char>(Race()->ReadFlag(0x8cb01abfu, 4u)) != 0;
    }
    frame.registeredOwner = IsRegisteredSirenOwner();
}

bool AIVehiclePursuit::IsRegisteredSirenOwner() {
    using namespace siren;
    const unsigned registry = NFS_AT_INT(roadBlockRegistry);
    unsigned endBase = Global<unsigned>(registry + 4);
    unsigned cursor = endBase;
    unsigned count = Global<unsigned>(registry + 12);
    void* const ai = VehicleAI(this);
    while (cursor != endBase + count * 4u) {
        void* const other = Global<void*>(cursor);
        if (other != nullptr) {
            void* const identity = TableOf<AITable>(ai).identity(ai);
            const auto& identityTable = TableOf<IdentityTable>(identity);
            // Native416C37 captures the OTHER table before the key callback.
            const auto& otherTable = TableOf<RegistryTable>(other);
            asm volatile("" : : "r"(&otherTable) : "memory");
            const unsigned key = identityTable.key(identity);
            void* const owner = otherTable.owner(other, key);
            if (TableOf<AITable>(ai).vehicle(ai) == owner) return true;
            endBase = Global<unsigned>(registry + 4);
        }
        // A null entry retains the last base but still reloads the count.
        count = Global<unsigned>(registry + 12);
        cursor += 4u;
    }
    return false;
}

void AIVehiclePursuit::AdvanceSirenDistraction(SirenFrame& frame) {
    using namespace siren;
    if (TableOf<TargetTable>(frame.target).distracted(frame.target) == 0 ||
        frame.dday || frame.sound->level > 1) return;
    const int mode = frame.sound->mode;
    if (mode == 1 && Below(Wide(frame.sound->distraction), Scalar(NFS_AT_INT(earlySharedFloatFive)))) {
        int now = Clock();
        const unsigned ticks = Ticks(now, sirenCooldownStamp);
        const bool first = (Initialization() & 1u) == 0;
        volatile float elapsed;
        frame.keepSchedule = false;
        RoundedElapsed(ticks, elapsed);
        if (first) {
            Initialization() = Initialization() | 1u;
            now = Reroll(frame.sound, true);
        }
        if (Above(Wide(elapsed), Delay()) && sirenState == -1) {
            sirenPhaseStamp = now;
            sirenState = 1;
            now = Clock();
        }
        if (sirenState == 1 &&
            Above(Elapsed(Ticks(now, sirenPhaseStamp)), Scalar(NFS_AT_INT(earlySharedFloatHalf)))) {
            sirenState = -1;
            sirenCooldownStamp = Reroll(frame.sound, false);
        }
    } else if (mode == 0x29a) {
        sirenState = -1;
        frame.keepSchedule = false;
        sirenCooldownStamp = Clock();
    }
}

void AIVehiclePursuit::ApplySirenVehicleGate(SirenFrame& frame) {
    using namespace siren;
    if (TableOf<VehicleTable>(frame.vehicle).flags(frame.vehicle, 0x7000) == 0) {
        int state = -1;
        if (TableOf<VehicleTable>(frame.vehicle).fallback(frame.vehicle) != 0) {
            state = 3;
            sirenState = state;
        }
        sirenState = state;
    }
}

void AIVehiclePursuit::AdvanceSirenSpeech(SirenFrame& frame, bool intense) {
    if (!intense) {
        sirenState = 1;
        sirenPhaseStamp = Clock();
        return;
    }
    const int now = Clock();
    const int stamp = sirenSpeechStamp;
    const int state = sirenState;
    const long double heard = Elapsed(Ticks(now, stamp));
    if (state != 2 && Above(heard, frame.sound->attributes->speechAttack)) {
        sirenState = 2;
        sirenSpeechStamp = Clock();
        sirenPhaseStamp = Clock();
    } else if (Above(heard, frame.sound->attributes->speechRelease)) {
        sirenState = 1;
        sirenSpeechStamp = Clock();
        sirenPhaseStamp = Clock();
    } else {
        sirenPhaseStamp = Clock();
    }
}

void AIVehiclePursuit::AdvanceSirenQuiet(SirenFrame& frame) {
    const int stamp = sirenPhaseStamp;
    const int now = Clock();
    const long double quiet = Elapsed(Ticks(now, stamp));
    const volatile siren::Attributes* const attributes = frame.sound->attributes;
    const long double limit = QuietLimit(attributes);
    if (Above(quiet, limit)) {
        sirenState = 0;
        sirenPhaseStamp = Clock();
    } else if (Above(quiet, frame.sound->attributes->quietDelay)) {
        sirenState = 1;
    }
}

void AIVehiclePursuit::AdvanceSirenSchedule(SirenFrame& frame) {
    int now = Clock();
    volatile float since;
    RoundedElapsed(Ticks(now, sirenCooldownStamp), since);
    const bool intense = audio::SoundAI_IsHighIntensity(frame.sound) != 0;
    const bool fresh = Below(Wide(since), Scalar(NFS_AT_INT(sharedFloat6)));
    if (!fresh && sirenFresh != 0) {
        sirenPhaseStamp = Clock();
        sirenState = intense ? 1 : 0;
    }
    sirenFresh = fresh;
    if (fresh) {
        sirenState = !intense ? 1 :
            Below(Wide(since), Scalar(NFS_AT_INT(rdata_00890604))) ? 2 : 1;
    } else if (SpeechPlaying(frame.target) && sirenSpeechEnabled != 0) {
        AdvanceSirenSpeech(frame, intense);
    } else {
        AdvanceSirenQuiet(frame);
    }
}

void AIVehiclePursuit::UpdateSiren() {
    SirenFrame frame;
    CaptureSirenFrame(frame);
    if (frame.sound == nullptr || frame.target == nullptr ||
        sirenEligible == 0 || frame.sound->enabled == 0) {
        sirenState = -1;
    } else {
        AdvanceSirenDistraction(frame);
        ApplySirenVehicleGate(frame);
        if (frame.keepSchedule) AdvanceSirenSchedule(frame);
    }
    if (frame.registeredOwner) sirenState = 0;
}

// Native416B90 never reads its one incoming stack word; RET4 is retained.
void NFS_THISCALL UpdateSiren_416b90(void* self, unsigned) {
    static_cast<AIVehiclePursuit*>(self)->UpdateSiren();
}
struct PursuitSirenFace;

int NFS_THISCALL PursuitSirenStateEntry(const PursuitSirenFace* face) {
    constexpr auto faceOffset = offsetof(AIVehiclePursuit, field_758);
    static_assert(offsetof(AIVehiclePursuit, sirenState) - faceOffset == 0x0c);
    const auto* const owner = reinterpret_cast<const AIVehiclePursuit*>(
        reinterpret_cast<const unsigned char*>(face) - faceOffset);
    return owner->sirenState;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00416b90, nfs::ai::UpdateSiren_416b90);
NFS_DIAGNOSTIC_CODE(0x00416b90, nfs::ai::UpdateSiren_416b90);
NFS_BIND_CODE(0x00867c30, nfs::ai::ResetSirenInitialization);
NFS_DIAGNOSTIC_CODE(0x00867c30, nfs::ai::ResetSirenInitialization);
NFS_BIND_CODE(0x00432400, nfs::ai::PursuitSirenStateEntry);
NFS_DIAGNOSTIC_CODE(0x00432400, nfs::ai::PursuitSirenStateEntry);
