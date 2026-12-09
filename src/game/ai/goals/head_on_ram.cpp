#if !defined(__x86_64__)
#include "core/original_data/shared/shared_float_operands.h"
#include "game/memory/pools/fast_memory.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/ai/goals/aiactionheadonram.h"
#include "game/ai/goals/head_on_ram_interfaces.h"
#include "game/ai/goals/aiaction.h"
#include "game/sim/behavior_interface_change.h"
#include "game/stl/algorithms/sortedmap.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double UMath_Normalize(float*);
void AISteer_Ram(float*, const float*, float, const float*, const float*);
}
namespace nfs::sim { void* NFS_THISCALL Sim_Object_Destruct(void*); }
namespace nfs::ai {
__attribute__((naked)) float* NFS_THISCALL HeadRamSeek_4131c0(void*,float*);
__attribute__((naked)) long double NFS_THISCALL HeadRamMeasure_413320(void*,const float*);
namespace headram {
struct SeekFrame {
    TargetRecord* target;
    Point position;
    unsigned velocity[3];
    Point direction, right;
    const float* offset;
};
struct ClosingFrame { Point position, axes; unsigned scale; Point away; };
struct RamFrame { Point steer, seek, unusedSeek; TargetRecord* target; const float* velocity; };
static_assert(offsetof(SeekFrame,direction)==28);
static_assert(offsetof(SeekFrame,right)==40);
static_assert(offsetof(SeekFrame,offset)==52);
static_assert(offsetof(ClosingFrame,scale)==24);
static_assert(offsetof(ClosingFrame,away)==28);
static_assert(offsetof(RamFrame,seek)==12);
static_assert(offsetof(RamFrame,unusedSeek)==24);
static_assert(offsetof(RamFrame,target)==36);
static_assert(offsetof(RamFrame,velocity)==40);
}
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using namespace headram;
inline bool Below(long double value,const volatile float& limit) {
    unsigned char result;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %[result]"
        :[result]"=qm"(result):"t"(value),[limit]"m"(limit):"eax","st","cc");
    return result!=0;
}
inline bool AtMost(long double value,const volatile float& limit) {
    unsigned char result;
    asm volatile("fcomps %[limit]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetnp %[result]"
        :[result]"=qm"(result):"t"(value),[limit]"m"(limit):"eax","st","cc");
    return result!=0;
}
// Read all three raw words before publishing any destination component.
void SnapshotWords3(void* destination,const void* source) {
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%edx,4(%%edi)\n\tmovl %%ecx,8(%%edi)"
        ::"S"(source),"D"(destination):"eax","ecx","edx","memory");
}
void* BodyOf(void* mover) { return TableOf<MoverTable>(mover).body(mover); }
// Preserve the two cdecl words through construction and both callbacks.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void NormalizeBasisAndReadOffset(AIActionHeadOnRam* action,SeekFrame& frame) {
    unsigned negativeX;
    asm volatile("leal 28(%%edi),%%eax\n\tpushl %%eax\n\tcall %P[normalize]\n\tfstp %%st(0)\n\t"
        "movl 36(%%edi),%%ecx\n\tflds 28(%%edi)\n\tfchs\n\tmovl %%ecx,40(%%edi)\n\tfstps %[negative]\n\t"
        "movl %[negative],%%ecx\n\tleal 40(%%edi),%%eax\n\tpushl %%eax\n\t"
        "movl $0,44(%%edi)\n\tmovl %%ecx,48(%%edi)\n\tcall %P[normalize]\n\tfstp %%st(0)\n\t"
        "movl 84(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\taddl $8,%%esp\n\tcall *84(%%edx)\n\tmovl %%eax,52(%%edi)"
        :[negative]"=m"(negativeX):"S"(action),"D"(&frame),[normalize]"i"(&math::UMath_Normalize)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
struct ProjectionWords { const Point* position; const Point* right; const Point* direction; unsigned offset[3]; };
static_assert(sizeof(ProjectionWords)==24);
__attribute__((noipa,optimize("no-omit-frame-pointer")))
float* ProjectRoundedOffset(ProjectionWords& words,const float* offset,float* const* actualOutput) {
    float* result;
    asm volatile("movl 4(%%esi),%%ecx\n\tflds (%%ecx)\n\tmovl (%%edi),%%eax\n\tmovl 4(%%edi),%%edx\n\t"
        "movl 8(%%edi),%%ecx\n\tmovl %%eax,12(%%esi)\n\tfmuls 12(%%esi)\n\tmovl %%ecx,20(%%esi)\n\t"
        "flds 20(%%esi)\n\tmovl 8(%%esi),%%ecx\n\tfmuls (%%ecx)\n\tmovl (%%ebx),%%ebx\n\t"
        "faddp %%st,%%st(1)\n\tmovl %%edx,16(%%esi)\n\tmovl (%%esi),%%ecx\n\tfadds (%%ecx)\n\tfstps (%%ebx)\n\t"
        "movl 4(%%esi),%%ecx\n\tflds 4(%%ecx)\n\tfmuls 12(%%esi)\n\tmovl 8(%%esi),%%ecx\n\t"
        "flds 4(%%ecx)\n\tfmuls 20(%%esi)\n\tfaddp %%st,%%st(1)\n\tmovl (%%esi),%%ecx\n\tfadds 4(%%ecx)\n\tfstps 4(%%ebx)\n\t"
        "movl 4(%%esi),%%ecx\n\tflds 8(%%ecx)\n\tfmuls 12(%%esi)\n\tflds 20(%%esi)\n\tmovl 8(%%esi),%%ecx\n\t"
        "fmuls 8(%%ecx)\n\tfaddp %%st,%%st(1)\n\tmovl (%%esi),%%ecx\n\tfadds 8(%%ecx)\n\tfstps 8(%%ebx)"
        :"=b"(result),"+m"(words):"0"(actualOutput),"S"(&words),"D"(offset)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
}
float* AIActionHeadOnRam::GetSeekPosition(float* const& output) {
    SeekFrame frame;
    SnapshotTargetMotion(frame); ChooseDirection(frame); NormalizeBasis(frame); return ProjectSeek(frame,output);
}
void AIActionHeadOnRam::SnapshotTargetMotion(SeekFrame& frame) {
    void* const owner=vehicle;
    auto* target=static_cast<TargetRecord*>(TableOf<VehicleTable>(owner).target(owner));
    frame.target=target;
    void* mover;
    asm volatile("movl 16(%%esi),%%edx\n\tmovl 20(%%esi),%%eax\n\tmovl 24(%%esi),%%ecx\n\t"
        "movl %%eax,4(%%edi)\n\tmovl 28(%%esi),%%eax\n\ttestl %%eax,%%eax\n\tmovl %%edx,(%%edi)\n\tmovl %%ecx,8(%%edi)"
        :"=a"(mover),"+m"(frame.position):"S"(target),"D"(&frame.position):"ecx","edx","cc","memory");
    const float* values=::nfs::math::vectorConstants.zeroVector;
    if(mover!=nullptr){void* const body=BodyOf(mover);values=TableOf<BodyTable>(body).velocity(body);}
    SnapshotWords3(frame.velocity,values);
}
void AIActionHeadOnRam::ChooseDirection(SeekFrame& frame) {
    void* const mover=frame.target->mover;
    bool useVelocity=false;
    if(mover!=nullptr){void* const body=BodyOf(mover);useVelocity=!Below(TableOf<BodyTable>(body).directionSpeed(body),NFS_OBJ(rdata_00891080));}
    SnapshotWords3(&frame.direction,useVelocity?static_cast<const void*>(frame.velocity):static_cast<const void*>(frame.target->direction));
}
void AIActionHeadOnRam::NormalizeBasis(SeekFrame& frame) { NormalizeBasisAndReadOffset(this,frame); }
float* AIActionHeadOnRam::ProjectSeek(SeekFrame& frame,float* const& output) {
    ProjectionWords words{&frame.position,&frame.right,&frame.direction,{}};
    return ProjectRoundedOffset(words,frame.offset,&output);
}

long double SignedRampWithCaps_40a560(float,float);
namespace {
// The normalization word and both final ramp words exist at the native
// publication points, rather than being reconstructed after the arithmetic.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
long double NormalizeAndProjectClosing(ClosingFrame& frame,const float* const* actualPoint) {
    long double result;
    asm volatile("movl (%%edi),%%eax\n\tflds (%%eax)\n\tfsubs (%%esi)\n\tfstps 28(%%esi)\n\t"
        "flds 4(%%eax)\n\tfsubs 4(%%esi)\n\tfstps 32(%%esi)\n\tflds 8(%%eax)\n\tfsubs 8(%%esi)\n\t"
        "leal 28(%%esi),%%eax\n\tpushl %%eax\n\tfstps 36(%%esi)\n\tcall %P[normalize]\n\t"
        "flds 20(%%esi)\n\tmovl 24(%%esi),%%ecx\n\tfmuls 36(%%esi)\n\taddl $4,%%esp\n\t"
        "flds 16(%%esi)\n\tpushl %%ecx\n\tfmuls 32(%%esi)\n\tpushl %%ecx\n\tfaddp %%st,%%st(1)\n\t"
        "flds 28(%%esi)\n\tfmuls 12(%%esi)\n\tfaddp %%st,%%st(1)\n\tfmul %%st(1),%%st\n\t"
        "fstps (%%esp)\n\tfstp %%st(0)\n\tcall %P[ramp]\n\taddl $8,%%esp"
        :"=t"(result):"S"(&frame),"D"(actualPoint),[normalize]"i"(&math::UMath_Normalize),[ramp]"i"(&SignedRampWithCaps_40a560)
        :"eax","ecx","edx","cc","memory","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
unsigned CappedSpeedWord(long double distance) {
    unsigned word;
    asm volatile("flds %[cap]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "fstp %%st(0)\n\tmovl $0x41d6930c,%[word]\n\tjmp 2f\n\t1: fstps %[word]\n\t2:"
        :[word]"=m"(word):"t"(distance),[cap]"m"(NFS_OBJ(sharedSixtyMphInMetersPerSecond)):"eax","cc","memory","st","st(1)");
    return word;
}
}
long double AIActionHeadOnRam::MeasureClosingSpeed(const float* const& point) {
    ClosingFrame frame;
    SnapshotRelativeState(frame);
    return ProjectClosingSpeed(frame,point);
}
void AIActionHeadOnRam::SnapshotRelativeState(ClosingFrame& frame) {
    void* const source=rigidBody;
    const float* const position=TableOf<BodyTable>(source).position(source);
    void* sourceAgain;
    // 41332E..345 captures all raw words, then captures the fresh body
    // between the first position store and the remaining two stores.
    asm volatile("movl (%%ebx),%%ecx\n\tmovl 4(%%ebx),%%edx\n\tmovl 8(%%ebx),%%eax\n\t"
        "movl %%ecx,(%%edi)\n\tmovl 76(%%esi),%%ecx\n\tmovl %%eax,8(%%edi)\n\tmovl %%edx,4(%%edi)"
        :"=c"(sourceAgain),"+m"(frame.position):"b"(position),"S"(this),"D"(&frame.position):"eax","edx","memory");
    float unused[3];TableOf<BodyTable>(sourceAgain).facing(sourceAgain,unused);
    void* const owner=vehicle;
    auto* const found=static_cast<TargetRecord*>(TableOf<VehicleTable>(owner).target(owner));
    void* carrier;
    // The target carrier is captured between the last raw direction read
    // and the final direction store (41335A..36F).
    asm volatile("movl 32(%%esi),%%edx\n\tmovl %%edx,12(%%edi)\n\tmovl 36(%%esi),%%edx\n\t"
        "movl 40(%%esi),%%ecx\n\tmovl %%ecx,20(%%edi)\n\tmovl 28(%%esi),%%eax\n\t"
        "testl %%eax,%%eax\n\tmovl %%edx,16(%%edi)"
        :"=a"(carrier),"+m"(frame.axes):"S"(found),"D"(&frame):"ecx","edx","cc","memory");
    if(carrier!=nullptr){
        void* const body=BodyOf(carrier);
        const long double scale=TableOf<BodyTable>(body).directionSpeed(body);
        asm volatile("fstps %0":"=m"(frame.scale):"t"(scale):"st","memory");
    } else { frame.scale=0; }
}
long double AIActionHeadOnRam::ProjectClosingSpeed(ClosingFrame& frame,const float* const& point) {
    return NormalizeAndProjectClosing(frame,&point);
}
void AIActionHeadOnRam::UpdateClosingSpeed() {
    void* const probe=vehicle;
    if(!AtMost(TableOf<VehicleTable>(probe).stopGate(probe),NFS_OBJ(sharedFloatZero)))return;
    float point[3];HeadRamSeek_4131c0(this,point);
    const unsigned word=CappedSpeedWord(HeadRamMeasure_413320(this,point));
    void* const sink=speedController;
    TableOf<SpeedTable>(sink).limit(sink,__builtin_bit_cast(float,word));
}

unsigned AIActionHeadOnRam::IsReady() {
    if(vehicle==nullptr||seekOffsets==nullptr||part==nullptr||rigidBody==nullptr)return 0;
    void* owner=vehicle;
    unsigned reply=TableOf<VehicleTable>(owner).active(owner);
    if(static_cast<unsigned char>(reply)==0)return reply;
    owner=vehicle;reply=TableOf<VehicleTable>(owner).enabled(owner);
    if(static_cast<unsigned char>(reply)==0)return reply;
    void* const offsets=seekOffsets;
    reply=TableOf<OffsetTable>(offsets).blocked(offsets);
    return (reply&0xffffff00u)|(static_cast<unsigned char>(reply)==0?1u:0u);
}
unsigned AIActionHeadOnRam::IsClear() {
    void* const owner=vehicle;
    auto* const record=static_cast<TargetRecord*>(TableOf<VehicleTable>(owner).target(owner));
    return (reinterpret_cast<unsigned>(record)&0xffffff00u)|(record->obstructed==0?1u:0u);
}

namespace {
// Native42158D publishes the unused Seek argument before the final Z stores.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void InitializeScratchAndSeek(AIActionHeadOnRam* action,RamFrame& frame) {
    asm volatile("movl %[zeroX],%%eax\n\tmovl %[zeroZ],%%edx\n\tmovl %[zeroY],%%ecx\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%eax,12(%%edi)\n\tmovl %%ecx,4(%%edi)\n\tmovl %%ecx,16(%%edi)\n\t"
        "leal 24(%%edi),%%eax\n\tpushl %%eax\n\tmovl %%esi,%%ecx\n\t"
        "movl %%edx,8(%%edi)\n\tmovl %%edx,20(%%edi)\n\tcall %P[seek]"
        :"+m"(frame):"S"(action),"D"(&frame),[seek]"i"(&HeadRamSeek_4131c0),
         [zeroX]"m"(::nfs::math::ZeroVectorOperand<0>()),[zeroY]"m"(::nfs::math::ZeroVectorOperand<1>()),[zeroZ]"m"(::nfs::math::ZeroVectorOperand<2>())
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
// Three publication intervals share the native Ram5/speed1/destination1 packets.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void RamAndPublish(AIActionHeadOnRam* action,RamFrame& frame) {
    asm volatile("movl 76(%%esi),%%ecx\n\tpushl 40(%%edi)\n\tmovl (%%ecx),%%eax\n\t"
        "movl 36(%%edi),%%edx\n\taddl $16,%%edx\n\tpushl %%edx\n\tmovl %%ecx,%%ebx\n\tcall *44(%%eax)\n\t"
        "movl (%%ebx),%%edx\n\tpushl %%ecx\n\tmovl %%ebx,%%ecx\n\tfstps (%%esp)\n\tcall *32(%%edx)\n\t"
        "pushl %%eax\n\tleal 12(%%edi),%%eax\n\tpushl %%eax\n\tcall %P[ram]\n\t"
        "flds (%%edi)\n\tfadds 12(%%edi)\n\tmovl 72(%%esi),%%ecx\n\taddl $20,%%esp\n\t"
        "pushl $0x41de38e4\n\tfstps (%%edi)\n\tflds 16(%%edi)\n\tfadds 4(%%edi)\n\tfstps 4(%%edi)\n\t"
        "flds 20(%%edi)\n\tfadds 8(%%edi)\n\tfstps 8(%%edi)\n\tmovl (%%ecx),%%edx\n\tcall *56(%%edx)\n\t"
        "movl 76(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *32(%%eax)\n\t"
        "flds (%%edi)\n\tfadds (%%eax)\n\tmovl 72(%%esi),%%ecx\n\tfstps (%%edi)\n\t"
        "flds 4(%%edi)\n\tfadds 4(%%eax)\n\tfstps 4(%%edi)\n\tflds 8(%%edi)\n\tfadds 8(%%eax)\n\t"
        "pushl %%edi\n\tfstps 8(%%edi)\n\tmovl (%%ecx),%%edx\n\tcall *60(%%edx)"
        :"+m"(frame):"S"(action),"D"(&frame),[ram]"i"(&math::AISteer_Ram)
        :"eax","ebx","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
unsigned AIActionHeadOnRam::UpdateRam() {
    RamFrame frame;
    InitializeRamScratch(frame);ReadRamTarget(frame);RunRamAndPublishSteer(frame);
    return Drive();
}
void AIActionHeadOnRam::InitializeRamScratch(RamFrame& frame) { InitializeScratchAndSeek(this,frame); }
void AIActionHeadOnRam::ReadRamTarget(RamFrame& frame) {
    void* const owner=vehicle;
    frame.target=static_cast<TargetRecord*>(TableOf<VehicleTable>(owner).target(owner));
    void* const mover=frame.target->mover;
    if(mover!=nullptr) {
        void* const body=BodyOf(mover);
        frame.velocity=TableOf<BodyTable>(body).velocity(body);
    } else { frame.velocity=::nfs::math::vectorConstants.zeroVector; }
}
void AIActionHeadOnRam::RunRamAndPublishSteer(RamFrame& frame) { RamAndPublish(this,frame); }
unsigned AIActionHeadOnRam::Drive() {
    void* const owner=vehicle;
    return TableOf<VehicleTable>(owner).command(owner,7);
}

namespace {
struct Construction { AIActionHeadOnRam* action; void* const* owner; unsigned priority; volatile int credit; };
// The first lookup word is pending when the base unwind credit becomes active.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* FindDriverWithCredit(void* const* owner,volatile int* credit) {
    void* result;
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%eax),%%ecx\n\tpushl $" NFS_ASM_CODE(4208384) "\n\tmovl $0,(%%edi)\n\tcall %P[find]"
        :"=a"(result):"S"(owner),"D"(credit),[find]"i"(&stl::SortedFindValue8)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return result;
}
void UnwindConstruction(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    if(state.credit==0){state.credit=-1;reinterpret_cast<AIAction*>(state.action)->Destroy();}
}
void ConstructHeadRam(void* payload) {
    auto& state=*static_cast<Construction*>(payload);
    AIAction::Initialize(state.action,reinterpret_cast<const unsigned*>(state.owner),state.priority);
    state.action->table=NFS_AT(rdata_0089134C,0x6c);
    state.action->secondaryTable=NFS_AT(rdata_0089134C,0x64);
    state.action->BindOwner(state.owner,state.credit);
    state.action->AssignAlternatingSide();
    state.credit=-1;
}
struct Factory { const unsigned* ownerCell; void* allocation; void* result; volatile int credit; };
void UnwindFactory(void* payload) {
    auto& state=*static_cast<Factory*>(payload);
    if(state.credit==0){state.credit=-1;::nfs::memory::FastMem::ReleaseBlock(state.allocation,0x60);}
}
void ConstructAllocation(void* payload) {
    auto& state=*static_cast<Factory*>(payload);
    state.allocation=memory::PoolAlloc(0x60,nullptr);
    state.credit=0;
    if(state.allocation!=nullptr){
        const unsigned owner=*static_cast<const volatile unsigned*>(state.ownerCell);
        state.result=AIActionHeadOnRam::Construct(state.allocation,reinterpret_cast<void* const*>(owner),0x3dcccccdu);
    }
    state.credit=-1;
}
}
AIActionHeadOnRam* AIActionHeadOnRam::Construct(void* storage,void* const* owner,unsigned priority) {
    Construction state{static_cast<AIActionHeadOnRam*>(storage),owner,priority,-1};
    platform::RunWithRuntimeCleanup(ConstructHeadRam,UnwindConstruction,&state);
    return state.action;
}
void AIActionHeadOnRam::BindOwner(void* const* owner,volatile int& credit) {
    vehicle=FindDriverWithCredit(owner,&credit);
    auto find=[owner](unsigned key){
        auto* const holder=static_cast<ActionOwner*>(*reinterpret_cast<void* const volatile*>(owner));
        return stl::SortedFindValue8(holder->registry,key);
    };
    seekOffsets=find(CodeAddress(0x004038e0));
    speedController=find(CodeAddress(0x004040e0));
    part=find(CodeAddress(0x00404010));
    void* const holder=*reinterpret_cast<void* const volatile*>(owner);
    rigidBody=TableOf<MoverTable>(holder).body(holder);
}
void NFS_THISCALL AIActionHeadOnRam::BehaviorChangedEntry(
        AIActionHeadOnRam* self, const void* message) {
    using Kind = sim::RegisteredInterface::Kind;
    const sim::BehaviorInterfaceChange change(message);
    auto* const base = reinterpret_cast<const AIAction*>(self);
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C5E0))) {
        self->rigidBody = change.Find<Kind::RigidBody>(base->owner);
    }
    if (change.MatchesTypeSlot(NFS_AT(bss_0092C5A0))) {
        self->part = change.Find<Kind::Transmission>(base->owner);
    }
}
void AIActionHeadOnRam::AssignAlternatingSide() {
    const unsigned next=NFS_OBJ(data_0090D980)+1u;
    NFS_OBJ(data_0090D980)=next;
    alternatingSide=static_cast<unsigned char>(next&1u);
}
void* AIActionHeadOnRam::Destroy() {
    table=NFS_AT(rdata_00890F94,8);secondaryTable=NFS_AT(rdata_00890F94);
    return sim::Sim_Object_Destruct(this);
}
void* AIActionHeadOnRam::Create(const unsigned& owner) {
    Factory state{&owner,nullptr,nullptr,-1};
    platform::RunWithRuntimeCleanup(ConstructAllocation,UnwindFactory,&state);
    return state.result;
}
void* AIActionHeadOnRam::Delete(const unsigned& flags) {
    Destroy();
    const unsigned char actual=*reinterpret_cast<const volatile unsigned char*>(&flags);
    void* const storage=Opaque(static_cast<void*>(this));
    if((actual&1u)!=0&&storage!=nullptr)memory::FastMemFree(memory::kFastMem,storage,0x60,nullptr);
    return this;
}

namespace {
__attribute__((noipa)) float* SeekArgument(AIActionHeadOnRam* action,float* const* point) { return action->GetSeekPosition(*point); }
__attribute__((noipa)) long double MeasureArgument(AIActionHeadOnRam* action,const float* const* point) { return action->MeasureClosingSpeed(*point); }
__attribute__((noipa)) void* CreateArgument(const unsigned* owner) { return AIActionHeadOnRam::Create(*owner); }
__attribute__((noipa)) void* DeleteArgument(AIActionHeadOnRam* action,const unsigned* flags) { return action->Delete(*flags); }
}
// Naked fronts lend the real original argument cells to the typed owner.
__attribute__((naked)) float* NFS_THISCALL HeadRamSeek_4131c0(void*,float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&SeekArgument));
}
__attribute__((naked)) long double NFS_THISCALL HeadRamMeasure_413320(void*,const float*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&MeasureArgument));
}
void* NFS_THISCALL Construct_421360(void* self,void* const* owner,unsigned priority) { return AIActionHeadOnRam::Construct(self,owner,priority); }
void* NFS_THISCALL DestroyHeadRam_421460(void* self) { return static_cast<AIActionHeadOnRam*>(self)->Destroy(); }
__attribute__((naked)) void* CreateHeadRam_421480(unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"::"i"(&CreateArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteHeadRam_421430(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&DeleteArgument));
}
__attribute__((naked)) void* NFS_THISCALL DeleteHeadRamFace_421420(void*,unsigned) {
    asm volatile("subl $8,%%ecx\n\tjmp %P0"::"i"(&DeleteHeadRam_421430));
}
unsigned NFS_THISCALL ReadyHeadRam_406e80(void* self,unsigned) { return static_cast<AIActionHeadOnRam*>(self)->IsReady(); }
unsigned NFS_THISCALL ClearHeadRam_406ed0(void* self) { return static_cast<AIActionHeadOnRam*>(self)->IsClear(); }
void NFS_THISCALL PrePhysicsHeadRam_4214f0(void* self,unsigned) { static_cast<AIActionHeadOnRam*>(self)->UpdateClosingSpeed(); }
unsigned NFS_THISCALL UpdateHeadRam_421560(void* self,unsigned) { return static_cast<AIActionHeadOnRam*>(self)->UpdateRam(); }
} // namespace nfs::ai

NFS_BIND_CODE(0x00406e80,nfs::ai::ReadyHeadRam_406e80);
NFS_DIAGNOSTIC_CODE(0x00406e80,nfs::ai::ReadyHeadRam_406e80);
NFS_BIND_CODE(0x00406ed0,nfs::ai::ClearHeadRam_406ed0);
NFS_DIAGNOSTIC_CODE(0x00406ed0,nfs::ai::ClearHeadRam_406ed0);
NFS_BIND_CODE(0x00413170, nfs::ai::AIActionHeadOnRam::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x00413170, nfs::ai::AIActionHeadOnRam::BehaviorChangedEntry);
NFS_BIND_CODE(0x004131c0,nfs::ai::HeadRamSeek_4131c0);
NFS_DIAGNOSTIC_CODE(0x004131c0,nfs::ai::HeadRamSeek_4131c0);
NFS_BIND_CODE(0x00413320,nfs::ai::HeadRamMeasure_413320);
NFS_DIAGNOSTIC_CODE(0x00413320,nfs::ai::HeadRamMeasure_413320);
NFS_BIND_CODE(0x00421360,nfs::ai::Construct_421360);
NFS_DIAGNOSTIC_CODE(0x00421360,nfs::ai::Construct_421360);
NFS_BIND_CODE(0x00421420,nfs::ai::DeleteHeadRamFace_421420);
NFS_DIAGNOSTIC_CODE(0x00421420,nfs::ai::DeleteHeadRamFace_421420);
NFS_BIND_CODE(0x00421430,nfs::ai::DeleteHeadRam_421430);
NFS_DIAGNOSTIC_CODE(0x00421430,nfs::ai::DeleteHeadRam_421430);
NFS_BIND_CODE(0x00421460,nfs::ai::DestroyHeadRam_421460);
NFS_DIAGNOSTIC_CODE(0x00421460,nfs::ai::DestroyHeadRam_421460);
NFS_BIND_CODE(0x00421480,nfs::ai::CreateHeadRam_421480);
NFS_DIAGNOSTIC_CODE(0x00421480,nfs::ai::CreateHeadRam_421480);
NFS_BIND_CODE(0x004214f0,nfs::ai::PrePhysicsHeadRam_4214f0);
NFS_DIAGNOSTIC_CODE(0x004214f0,nfs::ai::PrePhysicsHeadRam_4214f0);
NFS_BIND_CODE(0x00421560,nfs::ai::UpdateHeadRam_421560);
NFS_DIAGNOSTIC_CODE(0x00421560,nfs::ai::UpdateHeadRam_421560);

#endif
