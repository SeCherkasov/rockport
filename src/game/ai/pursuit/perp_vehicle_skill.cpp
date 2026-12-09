#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/race/status/race_publication.h"
#include "game/ai/pursuit/aiperpvehicle.h"
#include "game/race/parameters/race_parameters.h"
#include "game/math/legacy/table.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void* NFS_THISCALL Attrib_Gen_gameplay_SkillLevel(void* owner);
}
namespace nfs::math { float Clamp_401d70(float value, float low, float high); }

namespace nfs::ai {
namespace {
template<class T> volatile T& Global(unsigned address) {
    typedef T Aliased __attribute__((may_alias));
    return *reinterpret_cast<volatile Aliased*>(address);
}
struct __attribute__((may_alias)) SkillRaceState {
    unsigned char unk_00[0x1964];
    volatile int mode;
    race::RaceParameters* volatile parameters;
};
struct __attribute__((may_alias)) SkillRecord {
    unsigned unk_00;
    void* volatile entry;
};
using PlayerQuery = unsigned char NFS_THISCALL(void*);
using RawWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) SkillOwnerTable {
    unsigned char unk_00[0x24];
    PlayerQuery* IsPlayer;
};
static_assert(offsetof(SkillRaceState, mode) == 0x1964);
static_assert(offsetof(SkillRaceState, parameters) == 0x1968);
static_assert(offsetof(SkillRecord, entry) == 4);
static_assert(offsetof(SkillOwnerTable, IsPlayer) == 0x24);
SkillRaceState* CurrentRace() {
    return Global<SkillRaceState*>(::nfs::race::PublishedRaceStatus::Address());
}
// The native caller forwards a null parameters pointer too. Use the accepted
// entry without a C++ member invocation on a null object.
int PursuitBand(race::RaceParameters* parameters) {
    int band;
    asm volatile("call " NFS_ASM_CODE(6269968)
        : "=a"(band), "+c"(parameters) : : "edx", "cc", "memory");
    return band;
}
// The caller consumes the physical extended ST(0), before its native FST32.
// Keep this boundary independent of the legacy provider's float declaration.
long double AdaptiveDifficulty(void* status) {
    long double difficulty;
    asm volatile("call " NFS_ASM_CODE(6144384)
        : "=t"(difficulty), "+c"(status) : : "eax", "edx", "cc", "memory");
    return difficulty;
}
unsigned Narrow(long double value) {
    unsigned word;
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
    return word;
}
}  // namespace

void AIPerpVehicle::ComputePursuitSkill(void* context) {
    auto* const status = static_cast<SkillRaceState*>(context);
    race::RaceParameters* const parameters = status->parameters;
    const bool plain = parameters != nullptr && parameters->CatchUpEnabled() == 0;
    // CatchUpEnabled may publish a replacement race or parameters object.
    const int band = PursuitBand(CurrentRace()->parameters);
    const unsigned table = plain ? NFS_AT(rdata_00890730) : NFS_AT(rdata_00890724);
    const unsigned word = Global<unsigned>(table + static_cast<unsigned>(band) * 4u);
    // These table entries are raw DWORD copies, not floating-point loads.
    *reinterpret_cast<volatile RawWord*>(&field_7a8) = word;
}

void AIPerpVehicle::ComputeAdaptiveSkill() {
    auto* const record = reinterpret_cast<SkillRecord*>(racerInfo);
    if (record == nullptr) return;
    void* const entry = record->entry;
    if (entry == nullptr) return;
    auto* const level = static_cast<const int*>(attrib::Attrib_Gen_gameplay_SkillLevel(
        static_cast<unsigned char*>(entry) + 4));
    unsigned scaled;
    asm volatile("fildl %[level]\n\tfmuls %[scale]\n\tfstps %[scaled]"
        : [scaled] "=m"(scaled)
        : [level] "m"(*level), [scale] "m"(Global<float>(NFS_AT(earlySharedFloat0p01)))
        : "st", "memory");
    const unsigned skill = Narrow(math::Clamp_401d70(__builtin_bit_cast(float, scaled), 0.0f, 1.0f));
    // Reload after the first clamp; the next callback sees the fresh singleton.
    void* const status = CurrentRace();
    unsigned difficultyWord;
    unsigned flags;
    asm volatile("fsts %[word]\n\tfcomps %[zero]\n\tfnstsw %%ax"
        : [word] "=m"(difficultyWord), "=a"(flags)
        : "t"(AdaptiveDifficulty(status)), [zero] "m"(Global<float>(NFS_AT(sharedFloatZero)))
        : "st", "cc", "memory");
    const void* const curve = reinterpret_cast<const void*>((flags & 0x4100u) == 0
        ? NFS_AT(data_008EB434, 0x78) : NFS_AT(data_008EB4C0));
    const long double adjustment = math::TableGetValue_6533b0(curve, __builtin_bit_cast(float, skill));
    unsigned adjusted;
    asm volatile("fmuls %[difficulty]\n\tfadds %[skill]\n\tfstps %[adjusted]"
        : [adjusted] "=m"(adjusted)
        : "t"(adjustment), [difficulty] "m"(difficultyWord), [skill] "m"(skill)
        : "st", "memory");
    const unsigned result = Narrow(math::Clamp_401d70(__builtin_bit_cast(float, adjusted), 0.0f, 1.0f));
    *reinterpret_cast<volatile RawWord*>(&field_7a8) = result;
}

void AIPerpVehicle::ComputeSkill() {
    *reinterpret_cast<volatile RawWord*>(&field_7a8) = 0;
    if (CurrentRace() == nullptr) return;
    void* const owner = base.base.field_34;
    const auto* const table = *reinterpret_cast<const SkillOwnerTable* const volatile*>(owner);
    if (table->IsPlayer(owner) != 0) return;
    SkillRaceState* const status = CurrentRace();
    const int mode = status->mode;
    if (mode == 0) ComputePursuitSkill(status);
    else if (mode == 2) ComputeAdaptiveSkill();
}

void __attribute__((force_align_arg_pointer)) NFS_THISCALL ComputePerpSkillEntry(AIPerpVehicle* self) {
    self->ComputeSkill();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00408e30, nfs::ai::ComputePerpSkillEntry);
NFS_DIAGNOSTIC_CODE(0x00408e30, nfs::ai::ComputePerpSkillEntry);
