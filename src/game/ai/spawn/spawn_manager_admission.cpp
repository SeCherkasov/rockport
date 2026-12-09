#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/ai/spawn/spawn_manager.h"
#include "core/original_data/shared/objects.h"
#include "game/math/legacy/rawmath.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned WithAnswer(unsigned raw, unsigned char answer) { return (raw & ~0xffu) | answer; }
}

struct AISpawnManager::RespawnStep {
    spawn::RespawnArguments* arguments;
    const float* point;
    unsigned reply;
    RespawnDecision decision;
    float base[3];
    float direction[3];
    float forward[3];
};
struct AISpawnManager::AdmissionStep {
    spawn::AdmissionArguments* arguments;
    const float* point;
    unsigned reply;
    unsigned rejected;
    float base[3];
    float squaredDistance;
    float probe[2];
};

// These kernels keep EBP as CFA while their outgoing words remain physical.
// The frame pointers are fixed registers; memory clobbers cover the borrowed
// incoming cells and publications instead of adding redundant frame operands.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AISpawnManager::MeasureRespawnDistance(RespawnStep& step) {
    static_assert(offsetof(RespawnStep, base) == 16);
    unsigned anchor{};
    auto* frame = &step;
    auto* self = this;
    unsigned reply = step.reply;
    asm volatile(
        "lea %[anchor],%%edx\n\tflds 24(%%ebx)\n\tmovl (%%ebx),%%ecx\n\t"
        "movl (%%ecx),%%edi\n\tmovl %%edi,4(%%ebx)\n\tfsubs 8(%%edi)\n\t"
        "flds 16(%%ebx)\n\tfsubs (%%edi)\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fstps (%%ecx)\n\tmovl (%%ecx),%%ecx\n\tfstp %%st(0)\n\tpush %%ecx\n\t"
        "fstp %%st(0)\n\tcall %P[root]\n\tfcoms 4(%%esi)\n\tadd $4,%%esp\n\t"
        "fnstsw %%ax\n\ttestb $65,%%ah\n\tjnp 1f\n\tflds 8(%%esi)\n\t"
        "fadds 4(%%esi)\n\tfmuls " NFS_ASM_AT(earlySharedFloatHalf, +0x0, 0x00890634) "\n\tfld %%st(1)\n\t"
        "fcompp\n\tfnstsw %%ax\n\ttestb $65,%%ah\n\tjnz 2f\n\tfstp %%st(0)\n\t"
        "movb $1,%%al\n\tmovl $1,12(%%ebx)\n\tjmp 4f\n\t"
        "2: fcomps 4(%%esi)\n\tfnstsw %%ax\n\ttestb $65,%%ah\n\tjnz 3f\n\t"
        "movl $2,12(%%ebx)\n\tjmp 4f\n\t1: fstp %%st(0)\n\t"
        "3: xorb %%al,%%al\n\tmovl $0,12(%%ebx)\n\t4:"
        : "+a"(reply), "+b"(frame), "+S"(self)
        : [anchor] "m"(anchor), [root] "i"(&::nfs::math::SquareRootRaw)
        : "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    step.reply = reply;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AISpawnManager::CheckRespawnFacing(RespawnStep& step) {
    static_assert(offsetof(RespawnStep, direction) == 28);
    static_assert(offsetof(RespawnStep, forward) == 40);
    unsigned anchor{};
    auto* frame = &step;
    unsigned reply;
    asm volatile(
        "lea %[anchor],%%edx\n\tmovl 4(%%ebx),%%edi\n\tflds (%%edi)\n\t"
        "fsubs 16(%%ebx)\n\tlea 28(%%ebx),%%eax\n\tpush %%eax\n\tmov %%eax,%%ecx\n\t"
        "fstps 28(%%ebx)\n\tpush %%ecx\n\tflds 4(%%edi)\n\tfsubs 20(%%ebx)\n\t"
        "fstps 32(%%ebx)\n\tflds 8(%%edi)\n\tfsubs 24(%%ebx)\n\tfstps 36(%%ebx)\n\t"
        "call %P[normalize]\n\tflds 48(%%ebx)\n\tadd $8,%%esp\n\tfmuls 36(%%ebx)\n\t"
        "flds 28(%%ebx)\n\tfmuls 40(%%ebx)\n\tfaddp %%st,%%st(1)\n\t"
        "flds 44(%%ebx)\n\tfmuls 32(%%ebx)\n\tfaddp %%st,%%st(1)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloat0p8, +0x0, 0x0089119c) "\n\tfnstsw %%ax\n\ttestb $65,%%ah\n\tjp 1f\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatNegative0p707, +0x0, 0x008910e8) "\n\tfnstsw %%ax\n\ttestb $1,%%ah\n\tjnz 2f\n\t"
        "movb $1,%%al\n\tjmp 3f\n\t1: fstp %%st(0)\n\t2: xorb %%al,%%al\n\t3:"
        : "=a"(reply), "+b"(frame)
        : [anchor] "m"(anchor), [normalize] "i"(&::nfs::math::NormaliseIntoGated)
        : "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

unsigned AISpawnManager::RespawnAvailable(spawn::RespawnArguments& arguments) {
    RespawnStep step{&arguments, nullptr, 0, RespawnDecision::Reject, {}, {}, {}};
    spawn::OutputArgument output{step.base};
    step.reply = ReadBasePosition(output);
    MeasureRespawnDistance(step);
    if (step.decision != RespawnDecision::CheckFacing) return step.reply;
    const unsigned char active = Global<volatile unsigned char>(NFS_AT(bss_00919650, 0x8));
    step.reply = WithAnswer(step.reply, active);
    if (active == 0) return step.reply;
    output.point = step.forward;
    ReadBaseForward(output);
    return CheckRespawnFacing(step);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AISpawnManager::CheckDistanceBounds(AdmissionStep& step) {
    static_assert(offsetof(AdmissionStep, squaredDistance) == 28);
    unsigned anchor{};
    auto* frame = &step;
    auto* self = this;
    unsigned reply = step.reply;
    asm volatile(
        "lea %[anchor],%%edx\n\tflds 24(%%ebx)\n\tmovl (%%ebx),%%ecx\n\tmovl (%%ecx),%%edi\n\t"
        "movl %%edi,4(%%ebx)\n\tfsubs 8(%%edi)\n\tflds 16(%%ebx)\n\tfsubs (%%edi)\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfstps 28(%%ebx)\n\tmovl 28(%%ebx),%%ecx\n\tpush %%ecx\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)\n\tcall %P[root]\n\tmovl (%%ebx),%%edx\n\t"
        "movb 16(%%edx),%%al\n\tadd $4,%%esp\n\ttestb %%al,%%al\n\tjz 2f\n\t"
        "fcoms 4(%%esi)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 1f\n\t"
        "fcomps 8(%%esi)\n\tfnstsw %%ax\n\ttestb $65,%%ah\n\tjnz 3f\n\tjmp 4f\n\t"
        "1: fstp %%st(0)\n\tjmp 4f\n\t2: fstp %%st(0)\n\t"
        "3: movl $0,12(%%ebx)\n\tjmp 5f\n\t"
        "4: xorb %%al,%%al\n\tmovl $1,12(%%ebx)\n\t5:"
        : "+a"(reply), "+b"(frame), "+S"(self)
        : [anchor] "m"(anchor), [root] "i"(&::nfs::math::SquareRootRaw)
        : "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    step.reply = reply;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AISpawnManager::ProbeRoad(AdmissionStep& step) {
    static_assert(offsetof(AdmissionStep, probe) == 32);
    unsigned anchor{};
    auto* frame = &step;
    unsigned reply;
    asm volatile(
        "lea %[anchor],%%edx\n\tmovl 4(%%ebx),%%edi\n\tflds (%%edi)\n\tmovl 8(%%edi),%%edx\n\t"
        "push $0\n\tfchs\n\tpush $13\n\tfstps 36(%%ebx)\n\tlea 32(%%ebx),%%eax\n\t"
        "push %%eax\n\tmovl $" NFS_ASM_AT(nfs_track_path_manager, +0x0, 0x009aa540) ",%%ecx\n\tmovl %%edx,32(%%ebx)\n\t"
        "call " NFS_ASM_CODE(7500928)
        : "=a"(reply), "+b"(frame)
        : [anchor] "m"(anchor)
        : "edi", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

spawn::TagRecord* AISpawnManager::ReadVehicleRecord(spawn::Vehicle* item,
                                                   spawn::Driver*& driver) {
    driver = item->table->ReadDriver(item);
    spawn::Body* const body = item->table->ReadBody(item);
    if (driver == nullptr || body == nullptr) return nullptr;
    return body->table->ReadRecord(body);
}
const float* AISpawnManager::ReadVehiclePosition(spawn::Driver* driver) {
    auto* owner = driver->table->ReadTarget(driver);
    return owner->table->ReadPosition(owner);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AISpawnManager::MeasureVehicleGap(spawn::AdmissionArguments& arguments,
                                          const float* where) {
    unsigned anchor{};
    auto* cells = &arguments;
    unsigned reply;
    asm volatile(
        "lea %[anchor],%%edx\n\tpush %%edi\n\tmovl (%%esi),%%eax\n\tpush %%eax\n\t"
        "call " NFS_ASM_CODE(4200752) "\n\tfstps 16(%%esi)\n\tmovb 4(%%esi),%%al\n\tadd $8,%%esp"
        : "=a"(reply), "+S"(cells), "+D"(where)
        : [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}

const volatile float* AISpawnManager::SelectGapThreshold(
    spawn::AdmissionArguments& arguments, spawn::Vehicle* item,
    spawn::TagRecord* record, unsigned& rawReply) {
    if ((rawReply & 0xffu) == 0 || record->kind != 1)
        return &Global<const volatile float>(NFS_AT(sharedFloat1600));
    rawReply = item->table->MatchesSpawn(item);
    if ((rawReply & 0xffu) != 0)
        return &Global<const volatile float>(NFS_AT(rdata_008911A0));
    const int firstTag = record->first;
    const int first = arguments.first;
    rawReply = static_cast<unsigned>(first);
    if (firstTag == first || record->alternateFirst == first) {
        const int secondTag = record->second;
        rawReply = static_cast<unsigned>(secondTag);
        if (secondTag == arguments.second)
            return &Global<const volatile float>(NFS_AT(rdata_008911A0));
    }
    return &Global<const volatile float>(NFS_AT(earlySharedFloatTwentyFive));
}

unsigned AISpawnManager::CheckPosition(spawn::AdmissionArguments& arguments) {
    AdmissionStep step{&arguments, nullptr, 0, 0, {}, 0, {}};
    spawn::OutputArgument output{step.base};
    step.reply = ReadBasePosition(output);
    CheckDistanceBounds(step);
    if (step.rejected != 0) return step.reply;
    const unsigned roadReply = ProbeRoad(step);
    if (roadReply != 0) return WithAnswer(roadReply, 0);

    // Integer addresses preserve the original unsigned end calculation and
    // its refresh after every callback sequence, without pointer overflow UB.
    unsigned cursor = Global<volatile unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)));
    const unsigned initialCount = Global<volatile unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
    if (cursor == cursor + initialCount * 4u) return WithAnswer(cursor, 1);
    for (;;) {
        auto* item = *reinterpret_cast<spawn::Vehicle* const volatile*>(cursor);
        if ((item->table->IsActive(item) & 0xffu) != 0) {
            spawn::Driver* driver;
            auto* record = ReadVehicleRecord(item, driver);
            if (record != nullptr) {
                const float* const where = ReadVehiclePosition(driver);
                unsigned rawReply = MeasureVehicleGap(arguments, where);
                const volatile float* const threshold =
                    SelectGapThreshold(arguments, item, record, rawReply);
                bool below;
                asm volatile("flds 16(%[cells])\n\tfcomps (%[threshold])\n\t"
                             "fnstsw %%ax\n\ttestb $5,%%ah"
                    : "+a"(rawReply), "=@ccnp"(below)
                    : [cells] "r"(&arguments), [threshold] "r"(threshold)
                    : "cc", "memory", "st");
                if (below) return WithAnswer(rawReply, 0);
            }
        }
        const unsigned base = Global<volatile unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(0u)));
        const unsigned count = Global<volatile unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(0u)));
        cursor += 4u;
        const unsigned end = base + count * 4u;
        if (cursor == end) return WithAnswer(end, 1);
    }
}
}
