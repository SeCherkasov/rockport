#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/world/original_data/objects.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/spawn/spawn_candidates.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/road_network_header_state.h"
#include "game/ai/spawn/spawn_manager.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai::spawn {
alignas(16) constinit CandidateCacheStorage candidateCacheStorage{};
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
int WrappedAdd(int value, unsigned increment) {
    return static_cast<int>(static_cast<unsigned>(value) + increment);
}
const RoadSegment* SegmentAt(int index) {
    const auto* records = reinterpret_cast<const RoadSegment*>(::nfs::world::VolatileRoadNetwork().segments);
    return reinterpret_cast<const RoadSegment*>(reinterpret_cast<unsigned>(records) +
        static_cast<unsigned>(index) * sizeof(RoadSegment));
}
struct ShiftSource;
struct ShiftTarget;
struct ShiftOwner;
struct ShiftSourceTable {
    unsigned char unk_00[0x24];
    const float* (NFS_THISCALL* ReadShift)(ShiftSource*);
};
struct ShiftSource { const ShiftSourceTable* volatile table; };
struct ShiftTargetTable {
    unsigned char unk_00[0x54];
    ShiftSource* (NFS_THISCALL* ReadSource)(ShiftTarget*);
};
struct ShiftTarget { const ShiftTargetTable* volatile table; };
struct ShiftOwnerTable {
    void* unk_00;
    ShiftTarget* (NFS_THISCALL* ReadTarget)(ShiftOwner*);
};
struct ShiftOwner { const ShiftOwnerTable* volatile table; };
static_assert(offsetof(ShiftSourceTable, ReadShift) == 0x24);
static_assert(offsetof(ShiftTargetTable, ReadSource) == 0x54);

// The two native snapshots have different first-vertex publication order.
// Keep their common wide root and one physical argument cell through BOTH
// calls, the first FSTPS, and the reach FLD before the common ADD4.
template <bool Second>
__attribute__((noipa, optimize("no-omit-frame-pointer"))) bool BothEndsFurther(
    const float* here, const RoadSegment* record, const volatile float* reach, unsigned& rawReply) {
    struct Words {
        unsigned head[3];
        unsigned tail[3];
        float headDistance;
        const volatile float* reach;
        unsigned rawReply;
    } words;
    static_assert(sizeof(Words) == 0x24);
    static_assert(__builtin_offsetof(Words, reach) == 0x1c);
    words.reach = reach;
    unsigned anchor{};
    unsigned further;
    if constexpr (Second) {
        asm volatile(
        "lea %[anchor],%%eax\n\t"
        ".intel_syntax noprefix\n\t"
        "mov eax,ebx\n\t"
        "fld DWORD PTR [esi]\n\t"
        "mov ecx,DWORD PTR " NFS_ASM_AT(nfs_world_road_network_publication, +0x08, 0x009b38bc) "\n\t"
        "movzx edx,WORD PTR [eax]\n\t"
        "movzx eax,WORD PTR [eax+0x2]\n\t"
        "shl edx,0x5\n\t"
        "add edx,ecx\n\t"
        "mov ebx,DWORD PTR [edx]\n\t"
        "mov DWORD PTR [edi],ebx\n\t"
        "mov ebx,DWORD PTR [edx+0x4]\n\t"
        "fsub DWORD PTR [edi]\n\t"
        "mov edx,DWORD PTR [edx+0x8]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "mov DWORD PTR [edi+0x4],ebx\n\t"
        "mov DWORD PTR [edi+0x8],edx\n\t"
        "fsub DWORD PTR [edi+0x4]\n\t"
        "shl eax,0x5\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "add eax,ecx\n\t"
        "fsub DWORD PTR [edi+0x8]\n\t"
        "mov ecx,DWORD PTR [eax]\n\t"
        "mov edx,DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [eax+0x8]\n\t"
        "fld st(0)\n\t"
        "push ecx\n\t"
        "fmul st,st(1)\n\t"
        "mov DWORD PTR [edi+0xc],ecx\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "mov DWORD PTR [edi+0x10],edx\n\t"
        "mov DWORD PTR [edi+0x14],eax\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "call %P[root]\n\t"
        "fstp DWORD PTR [edi+0x18]\n\t"
        "fld DWORD PTR [esi]\n\t"
        "fsub DWORD PTR [edi+0xc]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fsub DWORD PTR [edi+0x10]\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "fsub DWORD PTR [edi+0x14]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "call %P[root]\n\t"
        "mov ecx,DWORD PTR [edi+0x1c]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "add esp,0x4\n\t"
        "fadd DWORD PTR " NFS_ASM_AT(earlySharedFloatFifty, +0x0, 0x00890dd0) "\n\t"
        "fld DWORD PTR [edi+0x18]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne .Lring_head_taken%=\n\t"
        "fxch st(1)\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x41\n\t"
        "jne .Lring_done_false%=\n\t"
        "jmp .Lring_further%=\n\t"
        ".Lring_head_taken%=:\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        ".Lring_done_false%=:\n\t"
        "mov DWORD PTR [edi+0x20],eax\n\t"
        "mov eax,0\n\t"
        "jmp .Lring_end%=\n\t"
        ".Lring_further%=:\n\t"
        "mov DWORD PTR [edi+0x20],eax\n\t"
        "mov eax,1\n\t"
        ".Lring_end%=:\n\t"
        ".att_syntax prefix\n\t"
        : "=a"(further), "+b"(record)
        : "S"(here), "D"(&words), [anchor] "m"(anchor), [root] "i"(&math::SquareRootRaw)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        asm volatile(
        "lea %[anchor],%%eax\n\t"
        ".intel_syntax noprefix\n\t"
        "movzx edx,WORD PTR [ebx]\n\t"
        "fld DWORD PTR [esi]\n\t"
        "mov eax,DWORD PTR " NFS_ASM_AT(nfs_world_road_network_publication, +0x08, 0x009b38bc) "\n\t"
        "movzx ecx,WORD PTR [ebx+0x2]\n\t"
        "shl edx,0x5\n\t"
        "add edx,eax\n\t"
        "mov ebx,DWORD PTR [edx]\n\t"
        "mov DWORD PTR [edi],ebx\n\t"
        "mov ebx,DWORD PTR [edx+0x4]\n\t"
        "fsub DWORD PTR [edi]\n\t"
        "mov edx,DWORD PTR [edx+0x8]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "mov DWORD PTR [edi+0x4],ebx\n\t"
        "mov DWORD PTR [edi+0x8],edx\n\t"
        "fsub DWORD PTR [edi+0x4]\n\t"
        "shl ecx,0x5\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "add ecx,eax\n\t"
        "fsub DWORD PTR [edi+0x8]\n\t"
        "mov edx,DWORD PTR [ecx]\n\t"
        "mov eax,DWORD PTR [ecx+0x4]\n\t"
        "mov ecx,DWORD PTR [ecx+0x8]\n\t"
        "fld st(0)\n\t"
        "push ecx\n\t"
        "fmul st,st(1)\n\t"
        "mov DWORD PTR [edi+0xc],edx\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "mov DWORD PTR [edi+0x10],eax\n\t"
        "mov DWORD PTR [edi+0x14],ecx\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "call %P[root]\n\t"
        "fstp DWORD PTR [edi+0x18]\n\t"
        "fld DWORD PTR [esi]\n\t"
        "fsub DWORD PTR [edi+0xc]\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fsub DWORD PTR [edi+0x10]\n\t"
        "fld DWORD PTR [esi+0x8]\n\t"
        "fsub DWORD PTR [edi+0x14]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "call %P[root]\n\t"
        "mov ecx,DWORD PTR [edi+0x1c]\n\t"
        "fld DWORD PTR [ecx]\n\t"
        "add esp,0x4\n\t"
        "fadd DWORD PTR " NFS_ASM_AT(earlySharedFloatFifty, +0x0, 0x00890dd0) "\n\t"
        "fld DWORD PTR [edi+0x18]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne .Lring_head_taken%=\n\t"
        "fxch st(1)\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x41\n\t"
        "je .Lring_further%=\n\t"
        "jmp .Lring_done_false%=\n\t"
        ".Lring_head_taken%=:\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        ".Lring_done_false%=:\n\t"
        "mov DWORD PTR [edi+0x20],eax\n\t"
        "mov eax,0\n\t"
        "jmp .Lring_end%=\n\t"
        ".Lring_further%=:\n\t"
        "mov DWORD PTR [edi+0x20],eax\n\t"
        "mov eax,1\n\t"
        ".Lring_end%=:\n\t"
        ".att_syntax prefix\n\t"
        : "=a"(further), "+b"(record)
        : "S"(here), "D"(&words), [anchor] "m"(anchor), [root] "i"(&math::SquareRootRaw)
        : "ecx", "edx", "memory", "cc",
          "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    }
    rawReply = words.rawReply;
    return further != 0;
}

} // namespace
struct CandidateCache::Scan {
    int first;
    int stop;
    volatile float reach;
    float here[3];
    unsigned reply;
};

bool CandidateCache::HasConnection(short segment) {
    return reinterpret_cast<const volatile RoadSegment*>(SegmentAt(segment))->connection != -1;
}

// 42C014..42C01D: the base output is pending before the raw reach snapshot.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CandidateCache::CaptureOrigin(Scan& scan) {
    static_assert(offsetof(Scan, reach) == 8 && offsetof(Scan, here) == 12);
    unsigned anchor{};
    auto* frame = &scan;
    asm volatile(
        "lea %[anchor],%%edx\n\tmovl %[reach],%%eax\n\t"
        "lea 12(%%esi),%%edx\n\tpush %%edx\n\tmovl %%eax,8(%%esi)\n\tcall %P[base]"
        : "+S"(frame)
        : [anchor] "m"(anchor), [reach] "m"(ReachCeiling()),
          [base] "i"(&SpawnBasePosition_40b0d0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
const float* CandidateCache::ReadShift(Scan& scan) {
    const auto* shift = ::nfs::math::vectorConstants.zeroVector;
    if (Global<void* volatile>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != nullptr) {
        auto* holder = Global<ShiftOwner** volatile>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
        ShiftOwner* const owner = *reinterpret_cast<ShiftOwner* volatile*>(holder);
        if (owner != nullptr) {
            if (owner->table->ReadTarget(owner) != nullptr) {
                ShiftTarget* const target = owner->table->ReadTarget(owner);
                ShiftSource* const source = target->table->ReadSource(target);
                shift = source->table->ReadShift(source);
            }
            scan.first = ScanCursor();
        }
    }
    return shift;
}
void CandidateCache::TranslateOrigin(Scan& scan, const float* shift) {
    unsigned scratch[3];
    asm volatile(
        "movl (%%esi),%%eax\n\tmovl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx\n\t"
        "movl %%eax,(%%ebx)\n\tflds (%%ebx)\n\tfadds (%%edi)\n\tmovl 4(%%edi),%%eax\n\t"
        "movl %%ecx,8(%%ebx)\n\tmovl %%edx,4(%%ebx)\n\tfstps (%%edi)\n\t"
        "movl %%eax,4(%%edi)\n\tflds 8(%%edi)\n\tfadds 8(%%ebx)\n\tfstps 8(%%edi)"
        : : "S"(shift), "D"(scan.here), "b"(scratch)
        : "eax", "ecx", "edx", "memory", "st", "st(1)");
}
bool CandidateCache::RejectWeight(const RoadSegment* record) {
    int count;
    bool reject;
    asm volatile(
        "movzwl 4(%2),%%edx\n\tmovl %%edx,%1\n\tfildl %1\n\t"
        "fmuls " NFS_ASM_AT(packedRoadSegmentLengthScale, +0x0, 0x008eb34c) "\n\tfcomps " NFS_ASM_AT(earlySharedFloatTen, +0x0, 0x00890bf8) "\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah"
        : "=@ccnp"(reject), "=m"(count) : "r"(record)
        : "eax", "edx", "memory", "st");
    return reject;
}
void CandidateCache::Publish(int segment) {
    int cursor = WriteCursor();
    const int highWater = HighWater();
    static_cast<volatile int*>(Slots())[cursor] = segment;
    cursor = WrappedAdd(cursor, 1);
    WriteCursor() = cursor;
    if (highWater <= cursor) HighWater() = cursor;
    if (cursor >= capacity) WriteCursor() = 0;
}
void CandidateCache::AddNearby(Scan& scan) {
    for (int index = scan.first; index < scan.stop; index = WrappedAdd(index, 1)) {
        const RoadSegment* const record = SegmentAt(index);
        if ((reinterpret_cast<const volatile RoadSegment*>(record)->flags & 3u) != 0 || RejectWeight(record)) continue;
        unsigned ignored;
        if (!BothEndsFurther<false>(scan.here, record, &scan.reach, ignored)) Publish(index);
    }
}
void CandidateCache::ExpireDistant(Scan& scan) {
    const int wanted = static_cast<int>(::nfs::world::ReadPublishedRoadNetworkCounts().segments);
    int slot = ExpireCursor();
    ScanCursor() = scan.stop >= wanted ? 0 : scan.stop;
    const int limit = WrappedAdd(slot, 5);
    const int stop = limit > capacity ? capacity : limit;
    scan.reply = static_cast<unsigned>(limit);
    for (; slot < stop; slot = WrappedAdd(slot, 1)) {
        auto& entry = static_cast<volatile int*>(Slots())[slot];
        const int segment = entry;
        scan.reply = static_cast<unsigned>(segment);
        if (segment < 0) continue;
        if (BothEndsFurther<true>(scan.here, SegmentAt(segment), &scan.reach, scan.reply))
            entry = -1;
    }
    ExpireCursor() = stop >= capacity ? 0 : stop;
}
unsigned CandidateCache::Refresh(unsigned incomingReply) {
    if (::nfs::world::ReadPublishedRoadNetworkCounts().spawnCandidateScanEnabled == 0)
        return incomingReply & 0xffffff00u;
    Scan scan;
    scan.stop = static_cast<int>(::nfs::world::ReadPublishedRoadNetworkCounts().segments);
    auto& refreshCount = Global<volatile unsigned>(NFS_AT(bss_009B38CC));
    refreshCount = refreshCount + 1u;
    scan.first = ScanCursor();
    const int limit = WrappedAdd(scan.first, 20);
    if (scan.stop >= limit) scan.stop = limit;
    CaptureOrigin(scan);
    const float* const shift = ReadShift(scan);
    TranslateOrigin(scan, shift);
    AddNearby(scan);
    ExpireDistant(scan);
    return scan.reply;
}
}
