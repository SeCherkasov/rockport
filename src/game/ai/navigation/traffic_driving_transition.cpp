#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/navigation/traffic_driving_transition.h"
#include "game/ai/navigation/aivehicletraffic.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib { void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }

namespace nfs::ai {
namespace {
using Query = void* NFS_THISCALL(void*);
using Take = void NFS_THISCALL(void*, void*);
using Plain = void NFS_THISCALL(void*);
using Integer = void NFS_THISCALL(void*, unsigned);
using Pair = void NFS_THISCALL(void*, unsigned, unsigned);

// Only fields observed by 423190 are described; the accepted vehicle layout
// is reused without assigning a type to its overlapping attachment field.
struct __attribute__((may_alias)) TransitionFields {
    unsigned char unk_00[0x34];
    void* volatile owner;
    unsigned char unk_38[0x14];
    unsigned driverPort;
    unsigned char unk_50[0x68];
    void* volatile attachment;
    unsigned char unk_bc[8];
    unsigned volatile stamp;
};
static_assert(offsetof(TransitionFields, owner) == 0x34);
static_assert(offsetof(TransitionFields, driverPort) == 0x4c);
static_assert(offsetof(TransitionFields, attachment) == 0xb8);
static_assert(offsetof(TransitionFields, stamp) == 0xc4);
TransitionFields& Fields(AIVehicleTraffic& vehicle) {
    return *reinterpret_cast<TransitionFields*>(&vehicle);
}
template<class T> volatile T& Read(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
void* Part(void* object, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object) + offset);
}
struct DriverTable {
    unsigned unk_00[2];
    Query* volatile Body;
    unsigned unk_0c[8];
    Integer* volatile SetMode;
    unsigned unk_30[2];
    Take* volatile TakeArgument;
    Take* volatile SetDirection;
    unsigned unk_40[2];
    Query* volatile Navigator;
    unsigned unk_4c[6];
    Query* volatile PreferredDirection;
};
static_assert(offsetof(DriverTable, Body) == 8);
static_assert(offsetof(DriverTable, SetMode) == 0x2c);
static_assert(offsetof(DriverTable, TakeArgument) == 0x38);
static_assert(offsetof(DriverTable, SetDirection) == 0x3c);
static_assert(offsetof(DriverTable, Navigator) == 0x48);
static_assert(offsetof(DriverTable, PreferredDirection) == 0x64);
struct BodyTable {
    unsigned unk_00[0x94 / 4];
    Take* volatile TakeArgument;
    unsigned unk_98[8];
    Take* volatile GetDirection;
};
static_assert(offsetof(BodyTable, TakeArgument) == 0x94);
static_assert(offsetof(BodyTable, GetDirection) == 0xb8);
struct ComponentTable {
    unsigned unk_00;
    Plain* volatile ResetSecond;
    unsigned unk_08;
    Integer* volatile Enable;
    Pair* volatile ResetPair;
};
static_assert(offsetof(ComponentTable, ResetSecond) == 4);
static_assert(offsetof(ComponentTable, Enable) == 0xc);
static_assert(offsetof(ComponentTable, ResetPair) == 0x10);
template<class T> T* Table(void* object) { return Read<T*>(object); }

#define TRAFFIC_FP "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define TRAFFIC_FRAME volatile unsigned anchor = 0; asm volatile("lea %0,%%eax" : : "m"(anchor) : "eax", "memory")

// The stamp is published while Hash's name is physically pending. SetGoal
// subsequently borrows the local hash cell, published after its PUSH.
// Hash5CC240 is the accepted TU-local provider's registered physical entry.
__attribute__((noipa, optimize("no-omit-frame-pointer"))) void BeginGoal(
    AIVehicleTraffic* vehicle, unsigned* hash) {
    TRAFFIC_FRAME;
    asm volatile(
        "mov %[stamp],%%eax\n\tpush %[name]\n\tmov %%eax,0xc4(%%esi)\n\t"
        "call " NFS_ASM_CODE(6079040) "\n\tadd $4,%%esp\n\t"
        "push %%edi\n\tmov %%esi,%%ecx\n\tmov %%eax,(%%edi)\n\tcall %P[goal]"
        : : "S"(vehicle), "D"(hash),
            [stamp] "m"(*reinterpret_cast<const volatile unsigned*>(NFS_AT(sharedNullGameKey))),
            [name] "i"(&::nfs::copy::raw::rdata_00891530[0]),
            [goal] "i"(&attrib::AIVehicle_SetGoal)
        : "eax", "ecx", "edx", "cc", "memory", TRAFFIC_FP);
}

// Native returns the last callback's EAX without interpreting its declared
// result. A physical call boundary retains it even for a void implementation.
__attribute__((noipa, optimize("no-omit-frame-pointer"))) unsigned Publish(
    void* port, const float* direction) {
    TRAFFIC_FRAME;
    unsigned result;
    asm volatile(
        "mov (%%esi),%%edx\n\tmov %%esi,%%ecx\n\tpush %%edi\n\tcall *0x3c(%%edx)\n\t"
        "mov (%%esi),%%edx\n\tpush $3\n\tmov %%esi,%%ecx\n\tcall *0x2c(%%edx)"
        : "=a"(result) : "S"(port), "D"(direction)
        : "ecx", "edx", "cc", "memory", TRAFFIC_FP);
    return result;
}
} // namespace

void* TrafficDrivingTransition::DriverPort() { return &Fields(vehicle_).driverPort; }

void TrafficDrivingTransition::ResetGoalAttachment() {
    void* const owned = Fields(vehicle_).attachment;
    if (owned != nullptr) {
        Read<Integer*>(Read<void*>(owned))(owned, 1);
        Fields(vehicle_).attachment = nullptr;
    }
}
void TrafficDrivingTransition::BeginTrafficGoal() {
    unsigned hash;
    BeginGoal(&vehicle_, &hash);
}
void* TrafficDrivingTransition::FindComponent(unsigned key) {
    void* const owner = Fields(vehicle_).owner;
    void* const registry = Read<void*>(owner, 4);
    return stl::SortedFindValue8(registry, key);
}
void TrafficDrivingTransition::ResetComponents() {
    void* const first = FindComponent(CodeAddress(0x405000));
    if (first != nullptr) {
        // This component's +0x10 slot has no arguments.
        Read<Plain*>(Read<void*>(first), 0x10)(first);
    }
    void* const second = FindComponent(CodeAddress(0x403f90));
    if (second != nullptr) Table<ComponentTable>(second)->ResetSecond(second);
    void* const third = FindComponent(CodeAddress(0x4039e0));
    if (third != nullptr) {
        Table<ComponentTable>(third)->ResetPair(third, 0, 0);
        Table<ComponentTable>(third)->Enable(third, 1);
    }
}
void TrafficDrivingTransition::HandOffDrivingArgument() {
    void* const port = DriverPort();
    void* const body = Table<DriverTable>(port)->Body(port);
    // Read the original incoming cell only after Body; retain the captured
    // word across TakeArgument, even when that callback changes the cell.
    unsigned held = incoming_;
    asm volatile("" : "+r"(held) : : "memory");
    void* const argument = reinterpret_cast<void*>(held);
    Table<BodyTable>(body)->TakeArgument(body, argument);
    Table<DriverTable>(port)->TakeArgument(port, argument);
}
const float* TrafficDrivingTransition::ChooseDirection(float (&fallback)[3]) {
    void* const port = DriverPort();
    void* const navigator = Table<DriverTable>(port)->Navigator(port);
    void* const preferred = Table<DriverTable>(port)->PreferredDirection(port);
    if (preferred != nullptr && Read<unsigned char>(preferred, 0x2c) != 0)
        return static_cast<const float*>(Part(preferred, 0x10));
    if (navigator != nullptr && Read<unsigned char>(navigator, 0x50) != 0)
        return static_cast<const float*>(Part(navigator, 0x98));
    void* const body = Table<DriverTable>(port)->Body(port);
    Table<BodyTable>(body)->GetDirection(body, fallback);
    // Native X/Y/Z round separately, each loading the scale again with a
    // single x87 value. Keep caller CW and the exact publication order.
    asm volatile(
        "flds %[x]\n\tfmuls %[scale]\n\tfstps %[x]\n\t"
        "flds %[y]\n\tfmuls %[scale]\n\tfstps %[y]\n\t"
        "flds %[z]\n\tfmuls %[scale]\n\tfstps %[z]"
        : [x] "+m"(fallback[0]), [y] "+m"(fallback[1]), [z] "+m"(fallback[2])
        : [scale] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(earlySharedFloatTen)))
        : "st", "memory");
    return fallback;
}
unsigned TrafficDrivingTransition::PublishDirection(const float* direction) {
    return Publish(DriverPort(), direction);
}
unsigned TrafficDrivingTransition::Start() {
    ResetGoalAttachment();
    BeginTrafficGoal();
    ResetComponents();
    HandOffDrivingArgument();
    float fallback[3];
    const float* const direction = ChooseDirection(fallback);
    return PublishDirection(direction);
}
} // namespace nfs::ai
