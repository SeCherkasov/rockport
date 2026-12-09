#include "game/ai/ai_asset_names.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/array/element_lifetime.h"
#include "game/attrib/vehicle/pursuit_car_kind.h"
#include "game/ai/pursuit/pursuit_vehicle_selection.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/sim/random.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
void NFS_THISCALL SplitAcrossRecords_424110(void*, void*, int*);
void* NFS_THISCALL Get_3f11fbfc(void*);
void* NFS_THISCALL Get_e4e4bc48(void*);
}
namespace nfs::sim { void* Sim_GetRandom(); }
namespace nfs::ai {
long double NFS_THISCALL FloatRange_402870(void*, float);
namespace selection {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class Table> const volatile Table& TableOf(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
using Construct = void NFS_THISCALL(void*);

bool NegativeOrUnordered(const volatile float& value) {
    bool allows;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax\n\ttestb $1,%%ah"
        : "=@ccnz"(allows)
        : [value] "m"(value), [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero)))
        : "eax", "st", "memory");
    return allows;
}
bool OrderedBelow(const volatile float& first, const volatile float& second) {
    bool below;
    asm volatile("flds %[first]\n\tfcomps %[second]\n\tfnstsw %%ax\n\ttestb $5,%%ah"
        : "=@ccnp"(below) : [first] "m"(first), [second] "m"(second)
        : "eax", "st", "memory");
    return below;
}
}

bool VehicleSelection::Eligible() const {
    if (pursuit->primaryRoadblockGate != 0) return false;
    if (!NegativeOrUnordered(pursuit->supportCountdowns[0])) return false;
    return pursuit->secondaryRoadblockGate == 0;
}

void VehicleSelection::OfferHelicopter() {
    void* const seat = &pursuit->field_48;
    attributes = TableOf<PursuitTable>(seat).attributes(seat);
    void* const holder = pursuit->GetSupportAttributes();
    ranked = false;
    if (!OrderedBelow(pursuit->supportCountdowns[1],
            Global<const volatile float>(NFS_AT(sharedFloatZero))) || holder == nullptr) return;
    const auto* bound = static_cast<const volatile float*>(attrib::Get_e4e4bc48(holder));
    if (!OrderedBelow(*bound, pursuit->roadblockElapsedTime)) return;
    ranked = true;
    if (pursuit->cooldownTaskActive == 0) return;
    unsigned char busy = pursuit->groundSupportEnabled;
    asm volatile("" : "+r"(busy) : : "memory");
    pursuit->cooldownTaskActive = 0;
    if (busy != 0 || AIVehicleHelicopter::HasActiveVehicle() != 0) return;
    const void* const probability = attrib::Get_3f11fbfc(attributes);
    if (DrawHelicopter(probability)) {
        pursuit->firstVehiclePending = 1;
        NotifyHelicopter();
    }
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool VehicleSelection::DrawHelicopter(const void* probability) {
    VehicleSelection* state = this;
    const volatile unsigned frameAnchor = 0;
    bool accepted;
    // The original range word is already pending when the raw probability is
    // published, and remains there through Shared() into FloatRange's RET4.
    asm volatile("lea %[frame],%%eax\n\tmov (%%edi),%%ecx\n\tpush $0x42c80000\n\t"
        "mov %%ecx,12(%%esi)\n\tcall %P[shared]\n\tmov %%eax,%%ecx\n\t"
        "call %P[range]\n\tfcomps 12(%%esi)\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        : "=@ccnp"(accepted), "+S"(state)
        : "D"(probability), [frame] "m"(frameAnchor), [shared] "i"(&sim::Sim_GetRandom),
          [range] "i"(&FloatRange_402870)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return accepted;
}

void VehicleSelection::NotifyHelicopter() {
    auto* const listener = Global<ListenerOwner* volatile>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (listener == nullptr) return;
    void* const sink = listener->sink;
    if (sink != nullptr) TableOf<ListenerTable>(sink).heliRequested(sink);
}

void VehicleSelection::BuildRecords() {
    ::nfs::array::ForEachStridedElement(records, sizeof(Record), 8,
        CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x0040ae10u));
    // No filled=0 store: the probability/count union is the physical out cell
    // read by the provider. Constructor completion earns no native EH credit.
    attrib::SplitAcrossRecords_424110(pursuit, records,
        &sharedWord.filled);
    filled = static_cast<const volatile ChanceOrCount&>(sharedWord).filled;
}

unsigned VehicleSelection::MeasureDemand() {
    unsigned total = 0;
    if (filled > 0) {
        // 42BBA9 holds this end for each initial empty check; a failed key
        // comparison reloads the current end after advancing the inner cursor.
        PursuitContingentPair* const heldEnd = pursuit->contingent.last;
        for (int index = 0; index < filled; ++index) {
            PursuitContingentPair* pair = pursuit->contingent.first;
            const unsigned kind = records[index].kind;
            const unsigned amount = static_cast<unsigned>(records[index].amount);
            choices[index].kind = kind;
            choices[index].available = amount;
            if (pair != heldEnd) {
                for (;;) {
                    if (pair->key == kind) {
                        const unsigned left = amount - pair->weight;
                        choices[index].available = (left & 0x80000000u) != 0 ? 0u : left;
                        break;
                    }
                    ++pair;
                    if (pair == pursuit->contingent.last) break;
                }
            }
            total += choices[index].available;
        }
    }
    pursuit->requestedVehicleDemand = total;
    return total;
}

unsigned VehicleSelection::AssignWeights() {
    unsigned total = 0;
    if (filled > 0) {
        const unsigned unrankedKind = Global<const volatile unsigned>(::nfs::attrib::UnrankedPursuitCarKindAddress());
        for (int index = 0; index < filled; ++index) {
            const unsigned weight = records[index].weight;
            choices[index].weight = weight == 0 ? 100u : weight;
            if (choices[index].kind == unrankedKind && !ranked) choices[index].weight = 0;
            if (choices[index].available == 0) choices[index].weight = 0;
            total += choices[index].weight;
        }
    }
    return total;
}

const char* VehicleSelection::DrawGroundVehicle(unsigned weightTotal) {
    const unsigned draw = sim::SimulationRandom::Shared().Next();
    // Native IMUL retains the low word before SAR16. The following SUB tests
    // wrapped SF, so neither stage may acquire C++ signed-overflow assumptions.
    const unsigned product = draw * weightTotal;
    unsigned remaining = static_cast<unsigned>(static_cast<int>(product) >> 16);
    for (int index = 0; index < filled; ++index) {
        remaining -= choices[index].weight;
        if ((remaining & 0x80000000u) != 0) {
            const char* const name = records[index].name;
            return name != nullptr ? name : reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
        }
    }
    return nullptr;
}

const char* VehicleSelection::Choose() {
    if (!Eligible()) return nullptr;
    OfferHelicopter();
    // Notification callbacks can change this byte again; the return gate is a
    // fresh read, including paths that skipped the helicopter offer entirely.
    if (pursuit->firstVehiclePending != 0) return reinterpret_cast<const char*>(NFS_AT(copHelicopterName));
    BuildRecords();
    if (MeasureDemand() == 0) return nullptr;
    return DrawGroundVehicle(AssignWeights());
}
}  // namespace selection

const char* AIPursuit::SelectRequestedVehicle() {
    selection::VehicleSelection selection(*this);
    return selection.Choose();
}
const char* NFS_THISCALL RequestCopVehicle_42ba50(void* pursuitInterface) {
    auto* const owner = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(pursuitInterface) - 0x48);
    return owner->SelectRequestedVehicle();
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042ba50, nfs::ai::RequestCopVehicle_42ba50);
NFS_DIAGNOSTIC_CODE(0x0042ba50, nfs::ai::RequestCopVehicle_42ba50);
