#include "game/ai/pursuit/pursuit_state_cost.h"
#include "game/ai/pursuit/aipursuit.h"
#include "game/car/vehicles/helicopter_vehicle_kind.h"
#include "game/ai/pursuit/pursuit_status.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::ai {
namespace {
using namespace pursuit_status;
using RawWord = unsigned __attribute__((may_alias));
template<class T> const volatile RawWord& Bits(const T& value) {
    return *reinterpret_cast<const volatile RawWord*>(&value);
}
template<class T> volatile RawWord& WritableBits(T& value) {
    return *reinterpret_cast<volatile RawWord*>(&value);
}
void* Interface(AIPursuit* pursuit) { return &pursuit->field_48; }
unsigned BooleanByte(unsigned residue, unsigned value) {
    return (residue & 0xffffff00u) | value;
}

// The original creates the real block argument before publishing activeRoadblock.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AttachRoadblockPacket(void* face, void* block) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tmov -0x1c(%%esi),%%edx\n\t"
                 "lea -0x1c(%%esi),%%ecx\n\tpush %%edi\n\t"
                 "mov %%edi,0x84(%%esi)\n\tcall *8(%%edx)"
        : "=&a"(reply) : "S"(face), "D"(block), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

// Physical 5CC240 is the existing stringhash32 boundary, not HashString4519D0.
// The null word remains pending through the subsequent role-key read.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CompareSupportRole(void* record) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tpush $0\n\t"
                 "call " NFS_ASM_CODE(6079040) "\n\tmov (%%esi),%%edx\n\t"
                 "add $4,%%esp\n\txor %%ecx,%%ecx\n\tcmp %%eax,%%edx\n\t"
                 "setne %%cl\n\tmov %%cl,%%al"
        : "=&a"(reply) : "S"(record), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned NotifyBail(void* manager, void* reported) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%esi),%%edx\n\t"
                 "push %%edi\n\tmov %%esi,%%ecx\n\tcall *0x10(%%edx)"
        : "=&a"(reply) : "S"(manager), "D"(reported), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace

unsigned AIPursuit::LockPursuitLimits() {
    void* const face = Interface(this);
    void* const record = TableOf<ControlTable>(face).levelRecord(face);
    return record == nullptr ? 0u : PublishPursuitLimits(record);
}

unsigned AIPursuit::PublishPursuitLimits(void* value) {
    auto* const record = static_cast<LevelRecord*>(value);
    WritableBits(engagementAllowance) = record->values->allowance;
    WritableBits(engagementBuffer) = record->values->buffer;
    LevelValues* const finalValues = record->values;
    WritableBits(cooldownTime) = finalValues->cooldownBits;
    withdrawnVehicleCount = 0;
    return reinterpret_cast<unsigned>(finalValues);
}

struct AIPursuit::StateCostCapture {
    unsigned destroyed, local, impact, observed, incidents, other;
    unsigned vehicleDamage, paired, special, property;
};
AIPursuit::StateCostCapture AIPursuit::CaptureStateCosts() const {
    StateCostCapture costs;
    costs.destroyed = Bits(destroyedVehicleCount);
    costs.local = Bits(localVehicleCount);
    costs.impact = Bits(field_1a0);
    costs.observed = Bits(field_1b0);
    costs.incidents = Bits(field_1c4);
    costs.other = Bits(otherVehicleCount);
    costs.vehicleDamage = Bits(field_1a4);
    costs.paired = Bits(field_1c8);
    costs.special = Bits(specialVehicleCount);
    costs.property = Bits(propertyDamageTotal);
    return costs;
}
unsigned AIPursuit::CombineStateCosts(const StateCostCapture& costs) {
    const unsigned first = costs.local * 4u;
    const unsigned incidents = first + costs.observed + costs.impact;
    const unsigned damage = costs.other + incidents * 2u
                          + costs.incidents + costs.vehicleDamage;
    const unsigned paired = costs.paired + costs.special * 2u;
    return ComputePursuitStateCost(costs.destroyed, damage, paired, costs.property);
}
unsigned AIPursuit::CalculateStateCost() const {
    return CombineStateCosts(CaptureStateCosts());
}

void AIPursuit::EndFormation() {
    WritableBits(formationDelay) = 0;
    WritableBits(formationElapsed) = 0xbf800000u;
}

void* AIPursuit::QueryTargetController() {
    void* const face = Interface(this);
    if (TableOf<ControlTable>(face).targetRecord(face) == nullptr) return nullptr;
    auto* const fresh = static_cast<TargetRecord*>(
        TableOf<ControlTable>(face).targetRecord(face));
    return fresh->controller;
}
unsigned AIPursuit::PlayerPursuitReply() {
    if (QueryTargetController() == nullptr) return 0;
    void* const face = Interface(this);
    auto* const fresh = static_cast<TargetRecord*>(
        TableOf<ControlTable>(face).targetRecord(face));
    void* const controller = fresh->controller;
    return TableOf<PlayerTable>(controller).isPlayer(controller) != 0 ? 1u : 0u;
}

unsigned AIPursuit::EndDecisionReply() {
    auto* const current = static_cast<TargetState*>(target);
    unsigned residue = reinterpret_cast<unsigned>(current);
    if (current->active == 0) return BooleanByte(residue, 1);
    unsigned short status;
    asm volatile("flds %[progress]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "=a"(status) : [progress] "m"(cooldownProgress),
          [limit] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface)))
        : "st", "memory");
    residue = (residue & 0xffff0000u) | status;
    if ((status & 0x0100u) == 0) return BooleanByte(residue, 1);
    if (pursuitEndReason == 4) return BooleanByte(residue, 1);
    const unsigned first = primaryRoadblockGate;
    residue = BooleanByte(residue, first);
    if (first == 0) {
        const unsigned second = secondaryRoadblockGate;
        residue = BooleanByte(residue, second);
        if (second == 0) return BooleanByte(residue, 0);
    }
    void* const face = Interface(this);
    residue = TableOf<ControlTable>(face).active(face);
    return BooleanByte(residue, residue == 0 ? 1u : 0u);
}

unsigned AIPursuit::AttachRoadblock(void* block) {
    void* const face = Interface(this);
    unsigned reply = AttachRoadblockPacket(face, block);
    const int kind = formationKind;
    WritableBits(field_284) = 0;
    if (kind == 4) return reply;
    reply = TableOf<ControlTable>(face).formationGate(face);
    if ((reply & 0xffu) != 0) return reply;
    return TableOf<ControlTable>(face).requestFormation(face);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
long double AIPursuit::FinisherTimeRemaining() {
    const volatile unsigned anchor = 0;
    long double remaining;
    asm volatile("lea %[anchor],%%eax\n\tmov 0xc8(%%esi),%%ecx\n\t"
                 "mov (%%ecx),%%eax\n\tcall *0x10(%%eax)\n\tfsubs 0xf4(%%esi)"
        : "=t"(remaining) : "S"(this), [anchor] "m"(anchor)
        : "eax", "ecx", "edx", "cc", "memory", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return remaining;
}

void* AIPursuit::FindLevelAttributes() {
    auto* const controller = static_cast<RegistryObject*>(QueryTargetController());
    if (controller == nullptr) return nullptr;
    void* const level = stl::SortedFindValue8(controller->registry, CodeAddress(0x004037e0u));
    if (level == nullptr) return nullptr;
    return TableOf<LevelTable>(level).attributes(level);
}

unsigned AIPursuit::HelicopterMembershipReply() {
    unsigned cursor = reinterpret_cast<unsigned>(vehicles);
    unsigned residue = vehicleCount;
    unsigned end = cursor + residue * 4u;
    if (cursor == end) return BooleanByte(residue, 0);
    do {
        void* const member = *reinterpret_cast<void* const volatile*>(cursor);
        void* const record = TableOf<MemberTable>(member).type(member);
        residue = reinterpret_cast<unsigned>(record);
        unsigned key = *static_cast<const volatile RawWord*>(record);
        asm volatile("" : "+r"(key) : : "memory");
        const unsigned helicopter = static_cast<const volatile unsigned&>(::nfs::car::HelicopterVehicleKind());
        if (key == helicopter) return BooleanByte(residue, 1);
        const unsigned count = vehicleCount;
        residue = reinterpret_cast<unsigned>(vehicles);
        cursor += 4u;
        end = residue + count * 4u;
    } while (cursor != end);
    return BooleanByte(residue, 0);
}

unsigned AIPursuit::SupportVehicleReply(void* vehicle) {
    auto* const source = static_cast<RegistryObject*>(vehicle);
    void* const found = stl::SortedFindValue8(source->registry, CodeAddress(0x004038e0u));
    if (found == nullptr) return 0;
    void* const record = TableOf<RoleTable>(found).role(found);
    return CompareSupportRole(record);
}

unsigned AIPursuit::Bail() {
    unsigned face = reinterpret_cast<unsigned>(this) + 0x48u;
    asm volatile("" : "+r"(face)); // Keep the native low-address case observable.
    secondaryRoadblockGate = 1;
    void* const manager = *reinterpret_cast<void* const volatile*>(NFS_AT(bss_0092C67C));
    void* const reported = face == 0x48u ? nullptr : reinterpret_cast<void*>(face);
    return NotifyBail(manager, reported);
}

void* AIPursuit::NearestRoadblockCop(unsigned* distance) {
    if (distance != nullptr) *reinterpret_cast<volatile RawWord*>(distance) = Bits(roadblockDistance);
    return nearestRoadblockVehicle;
}
int AIPursuit::RemainingWaveAllowance() const {
    const unsigned allowance = Bits(engagementAllowance);
    const unsigned withdrawn = Bits(withdrawnVehicleCount);
    const unsigned delta = allowance - withdrawn;
    int remaining;
    __builtin_memcpy(&remaining, &delta, sizeof remaining);
    return remaining >= 1 ? remaining : 1;
}
}  // namespace nfs::ai
