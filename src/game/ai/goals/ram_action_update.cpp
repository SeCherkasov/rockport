#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/ai/control/performance_limiter.h"
#include "game/ai/goals/aiactionram.h"
#include "game/ai/goals/ram_action_interfaces.h"
#include "game/ai/steering/flock_steering.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs { unsigned HashString(const char*); }
namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*,unsigned); }
namespace nfs::ai {
float* NFS_THISCALL SeekRam_4135f0(void*,float*,unsigned);
float* NFS_THISCALL UpdateSeekRam_413ab0(void*,float*,const float*,unsigned);
namespace ram {
struct UpdateFrame {
    Point point,steer,seek,separation;
    volatile unsigned weight;
    float speed,goalSpeed,gain,rate,ceiling,step;
    float pullWork[8];
    unsigned pullWord;
    const unsigned* actualStep;
    void* targetSpeedControl;
};
static_assert(offsetof(UpdateFrame,point)==0);
static_assert(offsetof(UpdateFrame,steer)==12);
static_assert(offsetof(UpdateFrame,seek)==24);
static_assert(offsetof(UpdateFrame,separation)==36);
static_assert(offsetof(UpdateFrame,weight)==48);
static_assert(offsetof(UpdateFrame,speed)==52);
static_assert(offsetof(UpdateFrame,goalSpeed)==56);
static_assert(offsetof(UpdateFrame,gain)==60);
static_assert(offsetof(UpdateFrame,rate)==64);
static_assert(offsetof(UpdateFrame,ceiling)==68);
static_assert(offsetof(UpdateFrame,step)==72);
static_assert(offsetof(UpdateFrame,pullWork)==76);
static_assert(offsetof(UpdateFrame,pullWord)==108);
static_assert(offsetof(UpdateFrame,actualStep)==112);
static_assert(offsetof(UpdateFrame,targetSpeedControl)==116);
}
namespace {
using namespace ram;
template<class T>T& Global(unsigned address){return *reinterpret_cast<T*>(address);}
const void* AttributeOrDefault(void* instance,unsigned key) {
    const void* cell=::nfs::attrib::GetValuePtr(instance,key,0);
    if(cell==nullptr)cell=attrib::DefaultValuePtr(4);
    return cell;
}
void CopyRaw3(void* out,const void* in) {
    asm volatile("movl (%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx\n\t"
        "movl %%eax,(%%edi)\n\tmovl %%edx,4(%%edi)\n\tmovl %%ecx,8(%%edi)"
        ::"S"(in),"D"(out):"eax","ecx","edx","memory");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool DetectPullGoal(AIActionRam* action,UpdateFrame& frame) {
    unsigned char pull;
    asm volatile("pushl %[name]\n\tcall %P[hash]\n\tmovl 72(%%esi),%%ecx\n\tmovl %%eax,%%ebx\n\t"
        "movl (%%ecx),%%eax\n\taddl $4,%%esp\n\tcall *192(%%eax)\n\tcmpl %%ebx,(%%eax)\n\tsete %[pull]\n\tsete 108(%%edi)"
        :[pull]"=qm"(pull),"+m"(frame):"S"(action),"D"(&frame),[hash]"i"(&HashString),[name]"i"(NFS_AT(rdata_00891624,4))
        :"eax","ebx","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return pull!=0;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ReadSeekAndSteering(AIActionRam* action,UpdateFrame& frame) {
    asm volatile("movl 108(%%edi),%%ebx\n\tpushl %%ebx\n\tleal (%%edi),%%eax\n\tpushl %%eax\n\tmovl %%esi,%%ecx\n\t"
        "call %P[seek]\n\tpushl %%ebx\n\tleal (%%edi),%%edx\n\tpushl %%edx\n\tleal 12(%%edi),%%eax\n\tpushl %%eax\n\t"
        "movl %%esi,%%ecx\n\tcall %P[steer]"
        :"+m"(frame):"S"(action),"D"(&frame),[seek]"i"(&SeekRam_4135f0),[steer]"i"(&UpdateSeekRam_413ab0)
        :"eax","ebx","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void SumAndConstrainPull(AIActionRam* action,ram::UpdateFrame& frame) {
    const float* const separation=&frame.separation.x;
    float* const seek=&frame.seek.x;
    float* const work=frame.pullWork;
    // Keep action and base in fixed EBX-relative scratch while native call
    // arguments are pending. GCC memory operands may otherwise use ESP.
    // The last work cell is not used by the arithmetic until after the call.
    static_assert(offsetof(UpdateFrame,weight)+28==offsetof(UpdateFrame,pullWork));
    asm volatile(
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "movl %[action],%%eax\n\tmovl %%eax,28(%%ebx)\n\tmovl 72(%%eax),%%ecx\n\tfsubs -28(%%ebx)\n\t"
        "movl (%%ecx),%%edx\n\tpushl %%ecx\n\tfmuls " NFS_ASM_AT(earlySharedFloatFour, +0x0, 0x00890e98) "\n\t"
        "fstps (%%ebx)\n\tflds (%%ebx)\n\tmovl (%%ebx),%%eax\n\tfadds " NFS_ASM_AT(earlySharedFloat1p5, +0x0, 0x00890d44) "\n\t"
        "fstps (%%esp)\n\tpushl %%eax\n\tcall *108(%%edx)\n\tpushl %%eax\n\t"
        "movl 28(%%ebx),%%edx\n\tpushl 80(%%edx)\n\tpushl %%esi\n\tcall %P[separation]\n\t"
        "flds 8(%%esi)\n\tfmuls 8(%%edi)\n\t"
        "flds 4(%%edi)\n\tfmuls 4(%%esi)\n\tfaddp\n\t"
        "flds (%%esi)\n\tfmuls (%%edi)\n\tfaddp\n\tfstps (%%ebx)\n\t"
        "flds 8(%%edi)\n\tfmuls 8(%%edi)\n\t"
        "flds 4(%%edi)\n\tfmuls 4(%%edi)\n\tfaddp\n\t"
        "flds (%%edi)\n\tfmuls (%%edi)\n\tfaddp\n\tfstps 4(%%ebx)\n\t"
        "movl 4(%%ebx),%%edx\n\tpushl %%edx\n\t"
        "call %P[root]\n\t" // 0x005C5E80
        "fdivrs (%%ebx)\n\taddl $24,%%esp\n\tfchs\n\t"

        "fcoms " NFS_ASM_AT(sharedGeometryEpsilon, +0x0, 0x00891218) "\n\t"  // 0x00891218
        "fnstsw %%ax\n\t"
        "testb $65,%%ah\n\t"
        "jne 3f\n\t"
        "flds " NFS_ASM_AT(rdata_00891624, +0x0, 0x00891624) "\n\t"  // 0x00891624
        "fsub %%st(1),%%st\n\t"
        "fmuls " NFS_ASM_AT(rdata_00891620, +0x0, 0x00891620) "\n\t"  // 0x00891620
        "fstps 8(%%ebx)\n\t"
        "fstp %%st(0)\n\t"
        "flds 8(%%ebx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "fnstsw %%ax\n\t"
        "testb $65,%%ah\n\t"
        "jne 2f\n\t"
        "flds 8(%%ebx)\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096C
        "fcomps 8(%%ebx)\n\t"
        "fnstsw %%ax\n\t"
        "testb $5,%%ah\n\t"
        "jp 1f\n\t"
        "fstp %%st(0)\n\t"
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"  // 0x0089096C
        "1: flds 8(%%esi)\n\t"
        "fmuls 8(%%esi)\n\t"
        "flds 4(%%esi)\n\t"
        "fmuls 4(%%esi)\n\t"
        "faddp\n\t"
        "flds (%%esi)\n\t"
        "fmuls (%%esi)\n\t"
        "faddp\n\t"
        "fdivrs (%%ebx)\n\t"
        "flds (%%esi)\n\t"
        "fmul %%st(1),%%st\n\t"
        "flds 4(%%esi)\n\t"
        "fmul %%st(2),%%st\n\t"
        "fstps 12(%%ebx)\n\t"
        "flds 8(%%esi)\n\t"
        "fmul %%st(2),%%st\n\t"
        "fstps 16(%%ebx)\n\t"
        "flds (%%edi)\n\t"
        "fsub %%st(1),%%st\n\t"
        "fstps 20(%%ebx)\n\t"
        "flds 4(%%edi)\n\t"
        "fsubs 12(%%ebx)\n\t"
        "fstps 24(%%ebx)\n\t"
        "flds 8(%%edi)\n\t"
        "fsubs 16(%%ebx)\n\t"
        "fstps 28(%%ebx)\n\t"
        "fmul %%st(2),%%st\n\t"
        "fstp %%st(1)\n\t"
        "flds 12(%%ebx)\n\t"
        "fmul %%st(2),%%st\n\t"
        "fstps 4(%%edi)\n\t"
        "flds 16(%%ebx)\n\t"
        "fmul %%st(2),%%st\n\t"
        "fstps 8(%%edi)\n\t"
        "flds 20(%%ebx)\n\t"
        "fadd %%st(1),%%st\n\t"
        "fstps (%%edi)\n\t"
        "fstp %%st(0)\n\t"
        "fstp %%st(0)\n\t"
        "flds 24(%%ebx)\n\t"
        "fadds 4(%%edi)\n\t"
        "fstps 4(%%edi)\n\t"
        "flds 28(%%ebx)\n\t"
        "fadds 8(%%edi)\n\t"
        "jmp 4f\n\t"
        "2: flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"  // 0x00890968
        "jmp 1b\n\t"
        "3: fstp %%st(0)\n\t"
        "flds 8(%%edi)\n\t"
        "4: flds (%%esi)\n\t"
        "fadds (%%edi)\n\t"
        "fstps (%%edi)\n\t"
        "flds 4(%%edi)\n\t"
        "fadds 4(%%esi)\n\t"
        "fstps 4(%%edi)\n\t"
        "flds 8(%%esi)\n\t"
        "fadd %%st(1),%%st\n\t"
        "fstps 8(%%edi)\n\t"
        "fstp %%st(0)\n\t"
        :
        : "S"(separation), "D"(seek), "b"(work),[action] "m"(action),[separation] "i"(&FlockSteering::AccumulateSeparation),[root] "i"(&math::SquareRootRaw)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
void ClampTargetCeiling(
    void* provider, const float& gain, float& ceiling) {
    asm volatile(
        "movl (%%edi),%%eax\n\tmovl %%edi,%%ecx\n\tcall *116(%%eax)\n\t"
        "fmuls (%%esi)\n\tflds (%%ebx)\n\tfcomp %%st(1)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 1f\n\t"
        "fstps (%%ebx)\n\tjmp 2f\n\t1: fstp %%st(0)\n\t2:"
        : "+m"(ceiling)
        : "D"(provider), "S"(&gain), "b"(&ceiling), "m"(gain)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa,optimize("no-omit-frame-pointer")))
bool IsWithinBrakeReach(
    const float* steer, const volatile unsigned& weightBits) {
    unsigned short status;
    // 4280B9..4280FB: round the Z/Y/X dot directly into the raw sqrt
    // argument, then keep its wide result below the threshold on x87.
    // EDI/ESI survive SquareRoot; restore ESP before reading weight.
    asm volatile(
        "flds 8(%%edi)\n\tpushl %%ecx\n\tfmuls 8(%%edi)\n\t"
        "flds 4(%%edi)\n\tfmuls 4(%%edi)\n\tfaddp\n\t"
        "flds (%%edi)\n\tfmuls (%%edi)\n\tfaddp\n\t"
        "fstps (%%esp)\n\t"
        "call %P[root]\n\t" // 0x005C5E80
        "flds " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t" // 0x0089096C
        "addl $4,%%esp\n\t"
        "fsubs (%%esi)\n\t"
        "fmuls " NFS_ASM_AT(rdata_0089161C, +0x0, 0x0089161c) "\n\t" // 0x0089161C
        "fadds " NFS_ASM_AT(rdata_008910C0, +0x0, 0x008910c0) "\n\t" // 0x008910C0
        "fcompp\n\tfnstsw %%ax"
        : "=a"(status)
        : "D"(steer), "S"(&weightBits),[root] "i"(&math::SquareRootRaw)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return (status & 0x4100u) == 0u;
}


// The sqrt argument remains pending while the next vehicle/table is captured.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* SeekSpeedAndDriver(AIActionRam* action,UpdateFrame& frame) {
    void* driver;
    asm volatile("flds 32(%%edi)\n\tfmuls 32(%%edi)\n\tflds 28(%%edi)\n\tfmuls 28(%%edi)\n\tfaddp %%st,%%st(1)\n\t"
        "flds 24(%%edi)\n\tfmuls 24(%%edi)\n\tfaddp %%st,%%st(1)\n\tfstps 52(%%edi)\n\tmovl 52(%%edi),%%eax\n\t"
        "pushl %%eax\n\tcall %P[root]\n\tfstps 52(%%edi)\n\tmovl 72(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\t"
        "addl $4,%%esp\n\tcall *160(%%edx)"
        :"=a"(driver),"+m"(frame):"S"(action),"D"(&frame),[root]"i"(&math::SquareRootRaw)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return driver;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void StepLimiterAndClamp(AIActionRam* action,UpdateFrame& frame,void* found) {
    void* held=found;
    asm volatile("movl %%ebx,%%ecx\n\tmovl (%%ecx),%%edx\n\tmovl 56(%%esi),%%ebx\n\tpushl %%ebx\n\tcall *120(%%edx)\n\t"
        "fmuls 64(%%esi)\n\tmovl 112(%%esi),%%eax\n\tmovl (%%eax),%%eax\n\tpushl %%eax\n\tmovl 68(%%esi),%%eax\n\t"
        "fstps 72(%%esi)\n\tmovl 72(%%esi),%%edx\n\tpushl %%edx\n\tpushl %%eax\n\tleal 100(%%edi),%%ecx\n\tpushl %%ebx\n\t"
        "call %c[limiter]\n\tflds (%%ecx)\n\tflds 52(%%esi)\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjnp 1f\n\tfstps 52(%%esi)\n\tjmp 2f\n\t1: fstp %%st(0)\n\t2:"
        :"+b"(held),"+m"(frame):"S"(&frame),"D"(action),[limiter]"i"(&PerformanceLimiter::Update)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void TranslateAndSubmit(AIActionRam* action,UpdateFrame& frame) {
    asm volatile("movl 72(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tpushl 52(%%edi)\n\tcall *56(%%edx)\n\t"
        "movl 76(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tcall *32(%%edx)\n\tflds 24(%%edi)\n\tfadds (%%eax)\n\t"
        "movl 72(%%esi),%%ecx\n\tleal 24(%%edi),%%edx\n\tpushl %%edx\n\tfstps 24(%%edi)\n\t"
        "flds 28(%%edi)\n\tfadds 4(%%eax)\n\tfstps 28(%%edi)\n\tflds 32(%%edi)\n\tfadds 8(%%eax)\n\tfstps 32(%%edi)\n\t"
        "movl (%%ecx),%%eax\n\tcall *60(%%eax)"
        :"+m"(frame):"S"(action),"D"(&frame)
        :"eax","ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
}
}
namespace {
// Each tuning word is published after capturing the next vehicle/table,
// exactly where the native sequence makes the following attributes callback.
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* PublishTuningAndReadAttributes(AIActionRam* action,const void* cell,float& tuning) {
    void* attributes;
    asm volatile("movl 72(%%esi),%%ecx\n\tmovl (%%edi),%%eax\n\tmovl (%%ecx),%%edx\n\t"
        "movl %%eax,(%%ebx)\n\tcall *148(%%edx)"
        :"=a"(attributes),"=m"(tuning):"S"(action),"D"(cell),"b"(&tuning)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return attributes;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
void* ReadGoalSpeedAndAttributes(AIActionRam* action,UpdateFrame& frame) {
    void* attributes;
    asm volatile("movl 80(%%esi),%%ecx\n\tmovl (%%ecx),%%eax\n\tcall *144(%%eax)\n\tfstps 56(%%edi)\n\t"
        "movl 72(%%esi),%%ecx\n\tmovl (%%ecx),%%edx\n\tcall *148(%%edx)"
        :"=a"(attributes),"+m"(frame):"S"(action),"D"(&frame)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return attributes;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned PublishCeilingAndAskDriver(AIActionRam* action,UpdateFrame& frame,void* attributes) {
    unsigned reply;
    asm volatile("movl 8(%%edi),%%eax\n\tflds 8(%%eax)\n\tmovl 72(%%esi),%%ecx\n\t"
        "fmuls " NFS_ASM_AT(rdata_0089098C, +0x0, 0x0089098c) "\n\tmovl (%%ecx),%%edx\n\tfstps 68(%%ebx)\n\t"
        "call *160(%%edx)\n\tmovl (%%eax),%%edx\n\tmovl %%eax,%%ecx\n\tcall *292(%%edx)"
        :"=a"(reply),"+m"(frame):"S"(action),"D"(attributes),"b"(&frame)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
void BoostTunings(UpdateFrame& frame) {
    asm volatile("flds 60(%0)\n\tfmuls " NFS_ASM_AT(earlySharedFloat1p2, +0x0, 0x00890e04) "\n\tfstps 60(%0)\n\t"
        "flds 64(%0)\n\tfmuls " NFS_ASM_AT(earlySharedFloat1p5, +0x0, 0x00890d44) "\n\tfstps 64(%0)\n\t"
        "flds 68(%0)\n\tfmuls " NFS_ASM_AT(sharedFloat1p1, +0x0, 0x008910c4) "\n\tfstps 68(%0)"
        ::"r"(&frame):"memory","st");
}
unsigned ReadWord(const void* cell) {
    unsigned word;
    asm volatile("movl (%1),%0":"=r"(word):"r"(cell):"memory");
    return word;
}
void ClearSeparation(UpdateFrame& frame) {
    asm volatile("movl $0,36(%0)\n\tmovl $0,40(%0)\n\tmovl $0,44(%0)\n\tmovl $0,48(%0)"
        ::"r"(&frame):"memory");
}
}
void AIActionRam::ReadPullWeight(ram::UpdateFrame& frame) {
    using namespace ram;
    void* current=vehicle;
    auto* target=static_cast<TargetRecord*>(TableOf<VehicleTable>(current).target(current));
    auto* mover=static_cast<RegistryOwner*>(target->mover);
    if(mover!=nullptr) {
        void* found=stl::SortedFindValue8(mover->registry,CodeAddress(0x004037e0));
        if(found!=nullptr) {
            void* instance=TableOf<PullAttributeTable>(found).instance(found);
            frame.weight=ReadWord(AttributeOrDefault(instance,0x594e1492));
        }
    }
    current=vehicle;
    if(TableOf<VehicleTable>(current).driver(current)!=nullptr) {
        current=vehicle;
        void* driver=TableOf<VehicleTable>(current).driver(current);
        if(static_cast<unsigned char>(TableOf<DriverTable>(driver).boosted(driver))!=0)
            frame.weight=0x3f800000;
    }
}
void AIActionRam::ReadSpeedTarget(ram::UpdateFrame& frame) {
    using namespace ram;
    void* driver=SeekSpeedAndDriver(this,frame);
    auto* target=static_cast<TargetRecord*>(TableOf<DriverTable>(driver).vehicle(driver));
    auto* mover=static_cast<RegistryOwner*>(target->mover);
    frame.targetSpeedControl=mover==nullptr?nullptr:
        stl::SortedFindValue8(mover->registry,CodeAddress(0x00403700));
}
void AIActionRam::TuneSpeedLimit(ram::UpdateFrame& frame) {
    void* held=frame.targetSpeedControl;
    asm volatile("":"+r"(held)::"memory");
    void* attributes=ReadGoalSpeedAndAttributes(this,frame);
    const void* cell=AttributeOrDefault(attributes,0xec57e16b);
    attributes=PublishTuningAndReadAttributes(this,cell,frame.gain);
    cell=AttributeOrDefault(attributes,0xcc320329);
    attributes=PublishTuningAndReadAttributes(this,cell,frame.rate);
    if(static_cast<unsigned char>(PublishCeilingAndAskDriver(this,frame,attributes))!=0)
        BoostTunings(frame);
    ClampTargetCeiling(held,frame.gain,frame.ceiling);
    StepLimiterAndClamp(this,frame,held);
}
unsigned AIActionRam::BrakeAtTarget() {
    using namespace ram;
    void* sink=controls; TableOf<ControlsTable>(sink).throttle(sink,0);
    sink=controls; TableOf<ControlsTable>(sink).brake(sink,0x3f800000);
    sink=controls; TableOf<ControlsTable>(sink).release(sink,0);
    sink=controls; TableOf<ControlsTable>(sink).gear(sink,0);
    sink=controls; TableOf<ControlsTable>(sink).handbrake(sink,0x3f800000);
    sink=controls; return TableOf<ControlsTable>(sink).steer(sink,0);
}
unsigned AIActionRam::DriveAtSeek(ram::UpdateFrame& frame) {
    using namespace ram;
    TranslateAndSubmit(this,frame);
    void* current=vehicle;TableOf<VehicleTable>(current).command(current,7);
    current=controls;return TableOf<ControlsTable>(current).steer(current,0);
}
unsigned AIActionRam::Update(const unsigned& elapsedWord) {
    ram::UpdateFrame frame;
    frame.actualStep=&elapsedWord;
    const bool pull=DetectPullGoal(this,frame);
    ReadSeekAndSteering(this,frame);
    CopyRaw3(&frame.seek,&frame.steer);
    ClearSeparation(frame);
    if(pull) {
        ReadPullWeight(frame);
        SumAndConstrainPull(this,frame);
    }
    ReadSpeedTarget(frame);
    if(frame.targetSpeedControl!=nullptr)TuneSpeedLimit(frame);
    if(pull&&IsWithinBrakeReach(&frame.steer.x,frame.weight))return BrakeAtTarget();
    return DriveAtSeek(frame);
}
namespace {
__attribute__((noipa)) unsigned UpdateArgument(AIActionRam* action,const unsigned* actual) {
    return action->Update(*actual);
}
}
__attribute__((naked)) unsigned NFS_THISCALL UpdateRam_427c40(void*,unsigned) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"::"i"(&UpdateArgument));
}
}
NFS_BIND_CODE(0x00427c40,nfs::ai::UpdateRam_427c40);
NFS_DIAGNOSTIC_CODE(0x00427c40,nfs::ai::UpdateRam_427c40);

#endif
