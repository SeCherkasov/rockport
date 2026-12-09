#include "game/sim/interface_list_storage.h"
#include "game/race/status/race_publication.h"
#include "game/ai/pursuit/perp_vehicle_state_internal.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Query = void* NFS_THISCALL(void*);
using RawWord = unsigned __attribute__((may_alias));
struct RacerTable { unsigned char unk_00[0x50]; Query* race; };
struct VehicleTable { unsigned char unk_00[4]; Query* identity; unsigned char unk_08[0x5c]; Query* record; };
struct PursuitTable { unsigned char unk_00[8]; Query* record; };
struct RaceState { unsigned char unk_00[0x1960]; volatile int mode; };
struct RaceRecord { unsigned char unk_00[0x2c]; volatile unsigned char racing; };
struct PursuitRecord { unsigned char unk_00[0x1c]; void* volatile identity; };
static_assert(offsetof(RacerTable, race) == 0x50);
static_assert(offsetof(VehicleTable, record) == 0x64);
static_assert(offsetof(RaceState, mode) == 0x1960);
static_assert(offsetof(RaceRecord, racing) == 0x2c);
static_assert(offsetof(PursuitRecord, identity) == 0x1c);
template<class Table> const Table* TableOf(void* receiver) {
    return reinterpret_cast<const Table*>(*static_cast<const volatile RawWord*>(receiver));
}
void* VehiclePart(AIPerpVehicle* self) { return self->base.base.pad_4c; }
unsigned WithoutFlag(unsigned raw) { return raw & ~255u; }
unsigned PursuitBase() {
    return Global<volatile unsigned>(NFS_AT(pursuitParticipantRegistry, 4));
}
unsigned PursuitEnd(unsigned base) {
    return base + Global<volatile unsigned>(NFS_AT(pursuitParticipantRegistry, 12)) * 4u;
}
}  // namespace

void AIPerpVehicle::SetRacerInfo(PerpRacerInfo* info) {
    racerInfo = info;
    ComputeSkill();
}
long double AIPerpVehicle::RaceCompletion() {
    PerpRacerInfo* const info = racerInfo;
    return info == nullptr ? Global<const volatile float>(NFS_AT(sharedFloatZero)) : info->completion;
}
unsigned AIPerpVehicle::RacingState() {
    void* const receiver = &racerInterface;
    unsigned raw = reinterpret_cast<unsigned>(TableOf<RacerTable>(receiver)->race(receiver));
    if (raw == 0) return WithoutFlag(raw);
    auto* const game = Global<RaceState* volatile>(::nfs::race::PublishedRaceStatus::Address());
    raw = reinterpret_cast<unsigned>(game);
    if (game == nullptr || game->mode != 1) return WithoutFlag(raw);
    void* const vehicle = VehiclePart(this);
    auto* const record = static_cast<RaceRecord*>(TableOf<VehicleTable>(vehicle)->record(vehicle));
    return record != nullptr && record->racing != 0 ? 1u : 0u;
}
unsigned AIPerpVehicle::PursuitState() {
    void* const vehicle = VehiclePart(this);
    void* const identity = TableOf<VehicleTable>(vehicle)->identity(vehicle);
    unsigned current = PursuitBase();
    unsigned raw = reinterpret_cast<unsigned>(identity);
    if (current == PursuitEnd(current)) return WithoutFlag(raw);
    for (;;) {
        void* const pursuit = *reinterpret_cast<void* volatile*>(current);
        auto* const record = static_cast<PursuitRecord*>(TableOf<PursuitTable>(pursuit)->record(pursuit));
        if (record != nullptr && record->identity == identity)
            return WithoutFlag(reinterpret_cast<unsigned>(record)) | 1u;
        // Reload both vector fields after the callback, then wrap the cursor ADD4.
        const unsigned freshBase = PursuitBase();
        const unsigned end = PursuitEnd(freshBase);
        current += 4u;
        raw = end;
        if (current == end) return WithoutFlag(raw);
    }
}
unsigned AIPerpVehicle::HiddenState(const volatile unsigned& output, unsigned residue) {
    // One ordered x87 selection: retain the quotient wide until the output FSTP32.
    // The success reply reuses the late output pointer; failure retains FNSTSW AH.
    asm volatile("flds %[amount]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 2f\n\tflds %[amount]\n\tfdivs %[duration]\n\t"
        "flds %[one]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "fstp %%st(0)\n\tflds %[one]\n\t1: movl %[output],%%eax\n\t"
        "fstps (%%eax)\n\tmovb $1,%%al\n\tjmp 3f\n\t"
        "2: movl %[output],%%ecx\n\tmovl $0,(%%ecx)\n\txorb %%al,%%al\n\t3:"
        : "+a"(residue)
        : [amount] "m"(hiddenAmount), [duration] "m"(hiddenDuration), [output] "m"(output),
          [zero] "m"(Global<const float>(NFS_AT(rdata_00890DC8))),
          [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "ecx", "cc", "memory", "st", "st(1)");
    return residue;
}
unsigned PerpVehicleStateEntry::Hidden(AIPerpVehicle* self, const volatile unsigned* output, unsigned residue) {
    return self->HiddenState(*output, residue);
}
}  // namespace nfs::ai
