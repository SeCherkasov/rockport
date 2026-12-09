#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
unsigned SquaredDistanceStatus(const float* from, const float* to,
                               const float& threshold, unsigned residue) {
    // Z/Y/X differences stay wide; combine X²+Y² before adding Z². FNSTSW
    // replaces AX only, including on unordered paths.
    asm volatile(
        "flds 8(%%ecx)\n\tfsubs 8(%%edx)\n\t"
        "flds 4(%%ecx)\n\tfsubs 4(%%edx)\n\tflds (%%ecx)\n\tfsubs (%%edx)\n\t"
        "fld %%st(0)\n\tfmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3), %%st\n\tfaddp %%st, %%st(1)\n\t"
        "fld %%st(3)\n\tfmul %%st(4), %%st\n\tfaddp %%st, %%st(1)\n\t"
        "fcomps %[threshold]\n\tfstp %%st(0)\n\tfnstsw %%ax\n\t"
        "fstp %%st(0)\n\tfstp %%st(0)"
        : "+a"(residue)
        : "c"(from), "d"(to), [threshold] "m"(threshold)
        : "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
    return residue;
}
unsigned GatherRaisedStart(unsigned* storage, const float* from, const float& lift) {
    unsigned z;
    // Raw copies straddle the lifted Y's FLD/FSTP32; Z remains held until
    // the second endpoint has begun its own Y calculation.
    asm volatile(
        "movl (%%edi), %%eax\n\tmovl %%eax, (%%esi)\n\t"
        "movl 4(%%edi), %%eax\n\tmovl 8(%%edi), %%ecx\n\t"
        "movl %%eax, 4(%%esi)\n\tmovl (%%esi), %%eax\n\tmovl %%ecx, 8(%%esi)\n\t"
        "movl 4(%%esi), %%ecx\n\tmovl %%ecx, 0x14(%%esi)\n\t"
        "flds 0x14(%%esi)\n\tfadds %[lift]\n\t"
        "movl $0x3f800000, 0xc(%%esi)\n\tmovl 0xc(%%esi), %%ecx\n\t"
        "movl %%eax, 0x10(%%esi)\n\tmovl 8(%%esi), %%eax\n\t"
        "fstps 0x14(%%esi)\n\tmovl %%ecx, 0x1c(%%esi)"
        : "=a"(z) : "S"(storage), "D"(from), [lift] "m"(lift)
        : "ecx", "cc", "memory", "st");
    return z;
}
void GatherRaisedEnd(unsigned* storage, const float* to, unsigned startZ, const float& lift) {
    asm volatile(
        "movl 4(%%edi), %%ecx\n\tmovl %%ecx, 0x24(%%esi)\n\t"
        "flds 0x24(%%esi)\n\tfadds %[lift]\n\tmovl %%eax, 0x18(%%esi)\n\t"
        "movl (%%edi), %%eax\n\tmovl 8(%%edi), %%edx\n\tmovl %%eax, (%%esi)\n\t"
        "fstps 0x24(%%esi)\n\tmovl %%eax, 0x20(%%esi)\n\t"
        "movl %%ecx, 4(%%esi)\n\tmovl $0x3f800000, 0xc(%%esi)\n\t"
        "movl 0xc(%%esi), %%eax\n\tmovl %%edx, 8(%%esi)\n\t"
        "movl %%edx, 0x28(%%esi)\n\tmovl %%eax, 0x2c(%%esi)"
        : "+a"(startZ) : "S"(storage), "D"(to), [lift] "m"(lift)
        : "ecx", "edx", "cc", "memory", "st");
}
}

struct AIVehicle::WorldProbe {
    unsigned manager[4];
    unsigned segment[8];
    unsigned collision[22];
};
void AIVehicle::GatherWorldSegment(WorldProbe& probe, const float* from, const float* to) {
    static_assert(sizeof(WorldProbe) == 0x88);
    static_assert(offsetof(WorldProbe, segment) == 0x10);
    static_assert(offsetof(WorldProbe, collision) == 0x30);
    const auto& lift = NFS_OBJ(earlySharedFloatHalf, .half);
    const unsigned startZ = GatherRaisedStart(probe.manager, from, lift);
    GatherRaisedEnd(probe.manager, to, startZ, lift);
}
unsigned AIVehicle::TraceWorldSegment(WorldProbe& probe) {
    world::Construct_4048c0(probe.collision);
    unsigned reply;
    // Flags, result and segment pointers are physically pending before the
    // manager words are published. The query consumes exactly three words.
    asm volatile(
        "pushl $2\n\tleal 0x30(%%esi), %%eax\n\tpushl %%eax\n\t"
        "leal 0x10(%%esi), %%edx\n\tpushl %%edx\n\tmovl %%esi, %%ecx\n\t"
        "movl $0, (%%esi)\n\tmovl $3, 4(%%esi)\n\tcall %P[worldQuery]"
        : "=a"(reply) : "S"(&probe), [worldQuery] "i"(&world::WCollisionMgr::CheckSegment)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
unsigned AIVehicle::ProbeWorldSegmentResult(const float* from, const float* to, unsigned residue) {
    unsigned reply = SquaredDistanceStatus(from, to, NFS_OBJ(rdata_00890DB4), residue);
    if ((reply & 0x4100u) == 0) return driver::ReplaceLowByte(reply, 1);
    WorldProbe probe;
    GatherWorldSegment(probe, from, to);
    reply = TraceWorldSegment(probe);
    if (reply == 0) return reply;
    reply = SquaredDistanceStatus(reinterpret_cast<const float*>(probe.segment + 4),
        reinterpret_cast<const float*>(probe.collision), NFS_OBJ(earlySharedFloatHalf, .half), reply);
    return driver::ReplaceLowByte(reply, (reply & 0x4100u) == 0 ? 1 : 0);
}
bool NFS_STDCALL AIVehicle::ProbeWorldSegment(const float* from, const float* to) {
    return (ProbeWorldSegmentResult(from, to, 0) & 0xffu) != 0;
}
struct WorldProbeEntry {
    __attribute__((noipa)) static unsigned Probe(const float* from, const float* to, unsigned residue) {
        return AIVehicle::ProbeWorldSegmentResult(from, to, residue);
    }
};
__attribute__((naked)) bool NFS_STDCALL AIVehicle_WorldCollision(const float*, const float*) {
    asm volatile("pushl %%eax\n\tmovl 12(%%esp), %%edx\n\tpushl %%edx\n\t"
                 "movl 12(%%esp), %%edx\n\tpushl %%edx\n\tcall %P0\n\t"
                 "leal 12(%%esp), %%esp\n\tret $8" : : "i"(&WorldProbeEntry::Probe));
}
}
NFS_BIND_CODE(0x408810, nfs::ai::AIVehicle_WorldCollision);
NFS_DIAGNOSTIC_CODE(0x408810, nfs::ai::AIVehicle_WorldCollision);
