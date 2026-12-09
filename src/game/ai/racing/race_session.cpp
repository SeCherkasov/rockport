#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/racing/race_session.h"
#include "game/ai/racing/aivehicleracecar.h"
#include "game/world/roads/wroadnav.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::attrib { void NFS_THISCALL AIVehicle_SetGoal(void*,const unsigned*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*,unsigned); }
namespace nfs::world { void NFS_THISCALL UpdateOccluded_776600(void*,unsigned char); }

namespace nfs::ai {
namespace {
template<class T> volatile T& Field(void* object,unsigned offset=0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object)+offset);
}
void* Part(void* object,unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(object)+offset);
}
template<class Fn> Fn* Slot(void* object,unsigned offset) {
    return Field<Fn*>(Field<void*>(object),offset);
}
// Only the setup-owned observations of the existing vehicle are overlaid.
// The accepted full AIVehicleRacecar layout remains unchanged.
struct __attribute__((may_alias)) VehicleSessionFields {
    unsigned char unk_00[0x34];
    void* volatile owner;
    unsigned char unk_38[0x14];
    unsigned driverPorts;
    unsigned char unk_50[0x44];
    unsigned volatile pursuitState;
    unsigned char unk_98[0x0f];
    unsigned char volatile pursuitFlagA7;
    unsigned char volatile pursuitFlagA8;
    unsigned char unk_a9[0x0f];
    void* volatile attachment;
    unsigned char unk_bc[8];
    unsigned volatile racePhase;
    unsigned char unk_c8[8];
    void* volatile body;
};
static_assert(offsetof(VehicleSessionFields,owner)==0x34);
static_assert(offsetof(VehicleSessionFields,driverPorts)==0x4c);
static_assert(offsetof(VehicleSessionFields,pursuitState)==0x94);
static_assert(offsetof(VehicleSessionFields,pursuitFlagA7)==0xa7);
static_assert(offsetof(VehicleSessionFields,pursuitFlagA8)==0xa8);
static_assert(offsetof(VehicleSessionFields,attachment)==0xb8);
static_assert(offsetof(VehicleSessionFields,racePhase)==0xc4);
static_assert(offsetof(VehicleSessionFields,body)==0xd0);
VehicleSessionFields& Fields(AIVehicleRacecar& vehicle) {
    return *reinterpret_cast<VehicleSessionFields*>(&vehicle);
}
void* DriverPorts(AIVehicleRacecar& vehicle) { return &Fields(vehicle).driverPorts; }
using Query=void* NFS_THISCALL(void*);
using Word=unsigned NFS_THISCALL(void*,unsigned);
using Plain=void NFS_THISCALL(void*);
using Pair=void NFS_THISCALL(void*,void*,void*);
using Ask=unsigned NFS_THISCALL(void*);
struct DriverDispatch {
    unsigned unk_00[11];
    Word* volatile SetMode;
    unsigned unk_30[14];
    Pair* volatile Configure;
    unsigned unk_6c;
    Word* volatile SetSeed;
    Ask* volatile GetSeed;
    unsigned unk_78[2];
    Plain* volatile Reset;
    unsigned unk_84[4];
    Word* volatile SetSetting;
};
static_assert(offsetof(DriverDispatch,SetMode)==0x2c);
static_assert(offsetof(DriverDispatch,Configure)==0x68);
static_assert(offsetof(DriverDispatch,SetSeed)==0x70);
static_assert(offsetof(DriverDispatch,GetSeed)==0x74);
static_assert(offsetof(DriverDispatch,Reset)==0x80);
static_assert(offsetof(DriverDispatch,SetSetting)==0x94);
DriverDispatch* DriverTable(void* driver) { return Field<DriverDispatch*>(driver); }

#define SESSION_FP "st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)"
#define SESSION_FRAME volatile unsigned anchor=0; asm volatile("lea %0,%%eax" : : "m"(anchor) : "eax","memory")

// The native clamp consumes the caller CW, retains the unordered branch,
// and publishes its F32 result through the original parameter cell before
// loading the scaler table. The parameter pointer itself remains held.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void ApplyScale(
    void* scaler,const volatile RaceSessionParameters* parameters,volatile unsigned* actual) {
    SESSION_FRAME;
    asm volatile("flds 0x1c(%%esi)\n\tfcoms %[one]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjnz 1f\n\tfstps (%%edi)\n\tjmp 2f\n\t"
        "1: fstp %%st(0)\n\tmovl $0x3f800000,(%%edi)\n\t"
        "2: mov (%%edi),%%eax\n\tmov (%%ebx),%%edx\n\tpush %%eax\n\t"
        "mov %%ebx,%%ecx\n\tcall *8(%%edx)"
        : : "S"(parameters),"D"(actual),"b"(scaler),
            [one] "m"(*reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax","ecx","edx","cc","memory",SESSION_FP);
}

// Hash5CC240 has TU-local C++ linkage; its registered physical entry is the
// existing boundary. Its outgoing name remains pending during publication
// to the actual mode cell. SetGoal borrows that same cell.
__attribute__((noipa,optimize("no-omit-frame-pointer"))) void PublishRacerGoal(
    AIVehicleRacecar* vehicle,volatile unsigned* actual) {
    SESSION_FRAME;
    asm volatile("push %[name]\n\tcall " NFS_ASM_CODE(6079040) "\n\t"
        "mov %%eax,(%%edi)\n\tadd $4,%%esp\n\tpush %%edi\n\t"
        "mov %%esi,%%ecx\n\tcall %P[goal]"
        : : "S"(vehicle),"D"(actual),
            [name] "i"(&::nfs::copy::raw::rdata_00891524[0]),
            [goal] "i"(&attrib::AIVehicle_SetGoal)
        : "eax","ecx","edx","cc","memory",SESSION_FP);
}
__attribute__((noipa,optimize("no-omit-frame-pointer"))) unsigned FinishNavigation(
    world::WRoadNav* nav) {
    SESSION_FRAME;
    unsigned reply;
    asm volatile("push $0\n\tmov %%esi,%%ecx\n\tcall %P[occluded]"
        : "=a"(reply) : "S"(nav),[occluded] "i"(&world::UpdateOccluded_776600)
        : "ecx","edx","cc","memory",SESSION_FP);
    return reply;
}
}

void RaceSession::ResetAttachment() {
    void* const owned=Fields(vehicle_).attachment;
    if(owned!=nullptr) {
        Slot<Word>(owned,0)(owned,1);
        Fields(vehicle_).attachment=nullptr;
    }
    Fields(vehicle_).racePhase=*reinterpret_cast<const volatile unsigned*>(NFS_AT(sharedNullGameKey));
}

void RaceSession::PrepareDriver(void* driver,const volatile RaceSessionParameters& parameters) {
    DriverTable(driver)->Configure(driver,const_cast<RaceSessionParameters*>(&parameters),
        Part(const_cast<RaceSessionParameters*>(&parameters),0x10));
    Fields(vehicle_).pursuitState=0;
    Fields(vehicle_).pursuitFlagA8=0;
    Fields(vehicle_).pursuitFlagA7=0;
    const unsigned setting=parameters.driverSetting;
    DriverTable(driver)->SetSetting(driver,setting);
    // Native EDI holds this table across GetSeed; SetSeed's slot is fresh.
    DriverDispatch* const heldTable=DriverTable(driver);
    const unsigned seed=heldTable->GetSeed(driver);
    heldTable->SetSeed(driver,seed);
    ApplyScale(Part(&vehicle_,0x758),&parameters,&incoming_);
}

void RaceSession::PrepareComponents(const volatile RaceSessionParameters& parameters) {
    if((parameters.flags&1u)!=0) {
        void* const owner=Fields(vehicle_).owner;
        void* const component=stl::SortedFindValue8(Field<void*>(owner,4),CodeAddress(0x00405000));
        if(component!=nullptr) Slot<Plain>(component,0x10)(component);
    }
    void* const owner=Fields(vehicle_).owner;
    void* const component=stl::SortedFindValue8(Field<void*>(owner,4),CodeAddress(0x00404020));
    if(component!=nullptr) Slot<Word>(component,0x30)(component,0x3f800000);
}

void* RaceSession::Prepare() {
    ResetAttachment();
    vehicle_.base.ComputeSkill();
    void* const ports=DriverPorts(vehicle_);
    void* const driver=Slot<Query>(ports,8)(ports);
    DriverTable(driver)->Reset(driver);
    // 416A04 samples the original pointer only after driver Reset's callback.
    auto* const parameters=reinterpret_cast<const volatile RaceSessionParameters*>(incoming_);
    PrepareDriver(driver,*parameters);
    PrepareComponents(*parameters);
    void* const owner=Fields(vehicle_).owner;
    return Slot<Query>(owner,0x20)(owner);
}

void RaceSession::BeginGoal() { PublishRacerGoal(&vehicle_,&incoming_); }

void RaceSession::ResetComponents() {
    void* const owner=Fields(vehicle_).owner;
    void* const component=stl::SortedFindValue8(Field<void*>(owner,4),CodeAddress(0x00403f80));
    if(component!=nullptr) Slot<Word>(component,4)(component,0);
    void* const freshOwner=Fields(vehicle_).owner;
    void* const face=stl::SortedFindValue8(Field<void*>(freshOwner,4),CodeAddress(0x004039e0));
    if(face!=nullptr) {
        Slot<Pair>(face,0x10)(face,nullptr,nullptr);
        Slot<Word>(face,0x0c)(face,1);
    }
}

unsigned RaceSession::StartNavigator(void* ports,unsigned heldMode) {
    auto* const nav=static_cast<world::WRoadNav*>(Slot<Query>(ports,0x48)(ports));
    if(nav==nullptr) return 0;
    auto* const fields=static_cast<volatile world::WRoadNav*>(nav);
    fields->laneType=heldMode==1 ? 2 : 0;
    fields->field_51=*reinterpret_cast<const volatile unsigned char*>(NFS_AT(bss_009B3829))!=0;
    nav->CancelPathFinding();
    fields->navigationMode=2;
    const unsigned reply=Slot<Word>(ports,0x50)(ports,2);
    const unsigned char valid=fields->field_50;
    if(valid==0) return (reply&0xffffff00u)|valid;
    void* const target=Slot<Query>(ports,0x64)(ports);
    if(Field<unsigned char>(target,0x2c)!=0)
        nav->FindPath(
            Part(target,0x10), static_cast<const float*>(Part(target,0x20)), nullptr);
    void* const body=Fields(vehicle_).body;
    void* const matrix=Slot<Query>(body,0xa4)(body);
    nav->Advance(heldMode==1 ? 0x41f00000 : 0x42700000,
        static_cast<const float*>(Part(matrix,0x20)),0);
    return FinishNavigation(nav);
}

unsigned RaceSession::Start() {
    ResetAttachment();
    void* const ports=DriverPorts(vehicle_);
    void* const driver=Slot<Query>(ports,8)(ports);
    const unsigned mode=incoming_;
    DriverTable(driver)->SetMode(driver,mode);
    BeginGoal();
    ResetComponents();
    return StartNavigator(ports,mode);
}
} // namespace nfs::ai
