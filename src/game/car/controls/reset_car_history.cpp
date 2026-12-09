#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/collections/shared_surface_storage.h"
#include "game/car/legacy/resetcar.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/sim/clock.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double UMath_Normalize(float*); }
namespace nfs::car {
namespace {
template<class T> struct __attribute__((may_alias)) Cell { volatile T value; };
template<class T> volatile T& At(void* p, unsigned offset) {
    return reinterpret_cast<Cell<T>*>(static_cast<unsigned char*>(p) + offset)->value;
}
template<class Fn> Fn* Slot(void* p, unsigned offset) {
    void* table = At<void*>(p, 0);
    return At<Fn*>(table, offset);
}
using Word = unsigned NFS_THISCALL(void*);
using IndexedWord = unsigned NFS_THISCALL(void*, unsigned);
using TwoWords = unsigned NFS_THISCALL(void*, unsigned, unsigned);
using Matrix = void NFS_THISCALL(void*, void*);
using FindZone = const unsigned* NFS_THISCALL(void*, const unsigned*, unsigned, void*);
using Road = void NFS_THISCALL(void*, void*);
unsigned LowByte(unsigned reply, unsigned byte) { return (reply & 0xffffff00u) | byte; }
bool Odd5(unsigned reply) { return __builtin_parity((reply >> 8) & 5u); }
unsigned ReadWord(const void* p, unsigned offset) { return At<unsigned>(const_cast<void*>(p), offset); }
unsigned NegativeXAndBody(ResetCar* car, const void* p, void*& body) {
    unsigned result;
    void* fresh;
    asm volatile("flds (%2)\n\tmovl 232(%3),%1\n\tfchs\n\tfstps %0"
                 : "=m"(result), "=r"(fresh) : "r"(p), "r"(car) : "st", "memory");
    body = fresh;
    return result;
}
void CaptureZone(const unsigned* zone, unsigned* where, unsigned* direction) {
    unsigned scratch;
    asm volatile(
        "flds 8(%[zone])\n\tmovl 4(%[zone]),%%ecx\n\tfchs\n\tfstps %[scratch]\n\t"
        "movl %[scratch],%%edx\n\tflds 16(%[zone])\n\tmovl 12(%[zone]),%%eax\n\tfchs\n\t"
        "fstps %[scratch]\n\tmovl %%edx,(%[where])\n\tmovl $0,4(%[where])\n\t"
        "movl %%ecx,8(%[where])\n\tmovl %[scratch],%%ecx\n\tmovl %%ecx,(%[direction])\n\t"
        "movl $0,4(%[direction])\n\tmovl %%eax,8(%[direction])"
        : [scratch] "=m"(scratch)
        : [zone] "r"(zone), [where] "r"(where), [direction] "r"(direction)
        : "eax", "ecx", "edx", "st", "memory");
}
unsigned DotStatus(const void* other, const void* up) {
    unsigned reply = reinterpret_cast<unsigned>(other);
    const void* limit = reinterpret_cast<void*>(NFS_AT(sharedGeneralHalf));
    asm volatile(
        "flds 8(%[o])\n\tfmuls 8(%[u])\n\tflds 4(%[o])\n\tfmuls 4(%[u])\n\tfaddp\n\t"
        "flds (%[o])\n\tfmuls (%[u])\n\tfaddp\n\tfcomps (%[l])\n\tfnstsw %%ax"
        : "+a"(reply) : [o] "r"(other), [u] "r"(up), [l] "r"(limit)
        : "st", "st(1)", "memory");
    return reply;
}
unsigned CompareF32(unsigned seed, const void* value, const void* limit) {
    asm volatile("flds (%1)\n\tfcomps (%2)\n\tfnstsw %%ax"
                 : "+a"(seed) : "r"(value), "r"(limit) : "st", "memory");
    return seed;
}
unsigned DistanceStatus(const void* record, const void* point) {
    unsigned reply = reinterpret_cast<unsigned>(point);
    const void* limit = reinterpret_cast<void*>(NFS_AT(earlySharedFloatFour));
    asm volatile(
        "flds 8(%[r])\n\tfsubs 8(%[p])\n\tflds 4(%[r])\n\tfsubs 4(%[p])\n\t"
        "flds (%[r])\n\tfsubs (%[p])\n\tfld %%st(0)\n\tfmul %%st(1), %%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3), %%st\n\tfaddp\n\t"
        "fld %%st(3)\n\tfmul %%st(4), %%st\n\tfaddp\n\tfcomps (%[l])\n\t"
        "fstp %%st(0)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\tfstp %%st(0)"
        : "+a"(reply) : [r] "r"(record), [p] "r"(point), [l] "r"(limit)
        : "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory");
    return reply;
}
// The increment wraps before signed IDIV, which must execute even at index -1.
unsigned NextIndex(unsigned index, int capacity) {
    unsigned remainder;
    asm volatile("incl %%eax\n\tcltd\n\tidivl %2"
                 : "+&a"(index), "=&d"(remainder) : "r"(capacity) : "cc");
    return remainder;
}
void CopyRecord(ResetCar::HistoryRecord& to, const ResetCar::HistoryRecord& from) {
    auto* destination = reinterpret_cast<volatile unsigned*>(&to);
    const auto* source = reinterpret_cast<const volatile unsigned*>(&from);
    for (unsigned i = 0; i != 8; ++i) destination[i] = source[i];
}
// Capture the provider's live ST0 and partial AX without a C++ spill.
__attribute__((naked, noipa)) unsigned NormalizeStatus(float*, const void*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $12,%%esp\n\tmovl 8(%%ebp),%%ecx\n\tmovl 16(%%ebp),%%eax\n\txorl %%edx,%%edx\n\tpushl %%ecx\n\tcall %P[normalize]\n\t"
        "movl 12(%%ebp),%%edx\n\tfcomps (%%edx)\n\tfnstsw %%ax\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [normalize] "i"(&::nfs::math::UMath_Normalize) : "memory");
}
// The accepted pose entry has a byte result; this bridge forwards its entire
// physical EAX and the caller's complete third packet word without conversion.
__attribute__((naked, noipa)) unsigned ResetPoseReply(ResetCar*, const unsigned*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $4,%%esp\n\tpushl 20(%%ebp)\n\tpushl 16(%%ebp)\n\tpushl 12(%%ebp)\n\t"
        "movl 8(%%ebp),%%ecx\n\tcall %P[entry]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [entry] "i"(&ResetCar::ResetToPoseEntry) : "memory");
}
} // namespace

struct ResetCar::TerrainOperation {
    ResetCar* car;
    const volatile unsigned* needed;
    attrib::CollectionHandle handle;
    volatile int credit = -1;
    unsigned reply;
    static void Run(void* payload) {
        auto& op = *static_cast<TerrainOperation*>(payload);
        void* owner = op.car->behaviorOwner;
        void* info = reinterpret_cast<void*>(Slot<Word>(owner, 0x4c)(owner));
        attrib::CollectionHandle::BindSurfaceOrFallback(
            &op.handle, reinterpret_cast<attrib::Collection*>(At<void*>(info, 0x38)));
        const bool defaultSurface = op.handle.collection ==
            At<attrib::Collection*>(reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress()), 4);
        asm volatile("" :: "r"(defaultSurface) : "memory");
        op.credit = 0;
        bool accepted = true;
        if (defaultSurface) {
            unsigned matched = 0, index = 0;
            void* wheels = op.car->binding404040;
            if (Slot<Word>(wheels, 8)(wheels) != 0) {
                do {
                    wheels = op.car->binding404040;
                    void* wheel = reinterpret_cast<void*>(Slot<IndexedWord>(wheels, 0x44)(wheels, index));
                    const unsigned surface = At<unsigned>(wheel, 4);
                    if (surface == At<unsigned>(reinterpret_cast<void*>(::nfs::attrib::SharedSurfaceHandleAddress()), 4)) ++matched;
                    wheels = op.car->binding404040;
                    ++index;
                    if (!(index < Slot<Word>(wheels, 8)(wheels))) break;
                } while (true);
            }
            accepted = matched < *op.needed;
        }
        op.credit = -1;
        op.reply = LowByte(attrib::HandleReleaseWithReply(&op.handle), accepted ? 1u : 0u);
    }
    static void Release(void* payload) {
        auto& op = *static_cast<TerrainOperation*>(payload);
        if (op.credit == 0) { op.credit = -1; attrib::HandleRelease(&op.handle); }
    }
};
unsigned ResetCar::TerrainIncoming(ResetCar* car, const volatile unsigned* needed) {
    if (car->binding404040 == nullptr) return 1;
    TerrainOperation op;
    op.car = car; op.needed = needed;
    platform::RunWithRuntimeCleanup(&TerrainOperation::Run, &TerrainOperation::Release, &op);
    return op.reply;
}
unsigned ResetCar::CheckTerrain(unsigned needed) { volatile unsigned home = needed; return TerrainIncoming(this, &home); }
unsigned ResetCar::TrackIncoming(ResetCar* car, const volatile unsigned* step) {
    void* wheels = car->binding404040;
    unsigned reply = reinterpret_cast<unsigned>(wheels);
    if (wheels != nullptr) {
        const unsigned first = Slot<Word>(wheels, 0x4c)(wheels);
        reply = Slot<Word>(wheels, 8)(wheels);
        if (first != reply) {
            void* body = car->binding4039c0;
            if (body != nullptr) {
                reply = Slot<Word>(body, 0x1c)(body);
                if (reply & 0xffu) {
                    body = car->binding4039c0;
                    void* up = reinterpret_cast<void*>(Slot<Word>(body, 0xa0)(body));
                    body = car->binding4039c0;
                    void* other = reinterpret_cast<void*>(Slot<Word>(body, 0x80)(body));
                    reply = DotStatus(other, up);
                    if (Odd5(reply)) {
                        reply = CompareF32(reply, static_cast<unsigned char*>(up) + 4,
                                           reinterpret_cast<void*>(NFS_AT(sharedGeneralHalf)));
                        if (Odd5(reply)) {
                            asm volatile("flds (%0)\n\tfadds (%1)\n\tfstps (%1)"
                                         :: "r"(step), "r"(&car->stalledTimeBits) : "st", "memory");
                            return reply;
                        }
                    }
                }
            }
        }
    }
    car->stalledTimeBits = 0;
    return reply;
}
void ResetCar::TrackState(unsigned stepBits) { volatile unsigned home = stepBits; TrackIncoming(this, &home); }
unsigned ResetCar::CanRecord() {
    if (historyCount != 0) {
        unsigned index = historyIndex;
        const auto* record = reinterpret_cast<const HistoryRecord*>(
            reinterpret_cast<unsigned>(this) + 0x68u + (index << 5));
        void* owner = behaviorOwner;
        const void* point = reinterpret_cast<void*>(Slot<Word>(owner, 0x60)(owner));
        unsigned reply = DistanceStatus(record, point);
        if (Odd5(reply)) return LowByte(reply, 0);
    }
    unsigned reply = CheckTerrain(0);
    if ((reply & 0xffu) == 0) return LowByte(reply, 0);
    void* wheels = binding404040;
    if (wheels == nullptr) return 1;
    unsigned first = Slot<Word>(wheels, 8)(wheels);
    reply = Slot<Word>(wheels, 0x4c)(wheels);
    return LowByte(reply, reply == first ? 1u : 0u);
}
unsigned ResetCar::ShouldReset() {
    unsigned reply = static_cast<unsigned>(historyCount);
    if (reply == 0) return 0;
    void* owner = field_48;
    reply = Slot<Word>(owner, 0x58)(owner);
    if (reply == 0) {
        reply = CheckTerrain(2);
        if ((reply & 0xffu) == 0) return LowByte(reply, 1);
    }
    reply = CompareF32(reply, const_cast<const unsigned*>(&stalledTimeBits),
                       reinterpret_cast<void*>(NFS_AT(earlySharedFloatFour)));
    return LowByte(reply, ((reply >> 8) & 0x41u) == 0 ? 1u : 0u);
}
unsigned ResetCar::ClearResetState(unsigned incomingReply) {
    void* tracker = binding4039e0;
    if (tracker != nullptr) incomingReply = Slot<TwoWords>(tracker, 0x10)(tracker, 0, 0);
    historyCount = 0; historyIndex = -1; stalledTimeBits = 0;
    return incomingReply;
}
unsigned ResetCar::ClearStateIncoming(ResetCar* car, unsigned seed) { return car->ClearResetState(seed); }
unsigned ResetCar::ZoneIncoming(ResetCar* car, const volatile unsigned* kind) {
    void* body = car->binding4039c0;
    void* first = reinterpret_cast<void*>(Slot<Word>(body, 4)(body));
    unsigned negativeX = NegativeXAndBody(car, first, body);
    void* second = reinterpret_cast<void*>(Slot<Word>(body, 4)(body));
    unsigned z = ReadWord(second, 8);
    unsigned zoneKind = *kind;
    unsigned point[2] = {z, negativeX};
    const unsigned* zone = CodeAt<FindZone>(0x00727480u)(
        &::nfs::world::TrackPathManager::Get(), point, zoneKind, nullptr);
    if (zone == nullptr) return 0;
    unsigned where[3], direction[3];
    CaptureZone(zone, where, direction);
    unsigned reply = NormalizeStatus(reinterpret_cast<float*>(direction),
                                    reinterpret_cast<void*>(NFS_AT(sharedVehicleAndMathEpsilon)), direction[2]);
    if (((reply >> 8) & 0x41u) != 0) return LowByte(reply, 0);
    return ResetPoseReply(car, where, reinterpret_cast<unsigned>(direction), 0);
}
unsigned ResetCar::CheckZone(unsigned kind) { volatile unsigned home = kind; return ZoneIncoming(this, &home); }
unsigned ResetCar::AppendHistory(HistoryRecord& record, unsigned flagMode, unsigned index) {
    const int capacity = historyCapacity;
    const unsigned next = NextIndex(index, capacity);
    int count = historyCount;
    if (flagMode != 0) record.words[3] = flagMode == 1 ? 0u : 1u;
    historyIndex = static_cast<int>(next);
    if (count < capacity) { count = static_cast<int>(static_cast<unsigned>(count) + 1u); historyCount = count; }
    auto* target = reinterpret_cast<HistoryRecord*>(reinterpret_cast<unsigned>(this) + 0x68u + (next << 5));
    CopyRecord(*target, record);
    return static_cast<unsigned>(count);
}
unsigned ResetCar::Check(unsigned stepBits) {
    TrackState(stepBits);
    unsigned reply = CheckZone(1);
    if (reply & 0xffu) return reply;
    reply = CanRecord();
    if (reply & 0xffu) {
        unsigned matrix[16];
        void* owner = behaviorOwner;
        Slot<Matrix>(owner, 0x64)(owner, matrix);
        volatile float now = sim::SimulationClock::ElapsedSeconds();
        HistoryRecord record;
        record.words[2] = ReadWord(matrix, 56);
        const unsigned y = ReadWord(matrix, 52);
        const unsigned x = ReadWord(matrix, 48);
        record.words[6] = ReadWord(matrix, 40);
        const unsigned index = static_cast<unsigned>(historyIndex);
        record.words[1] = y;
        record.words[0] = x;
        record.words[5] = ReadWord(matrix, 36);
        record.words[4] = ReadWord(matrix, 32);
        record.words[7] = ReadWord(const_cast<const float*>(&now), 0);
        return AppendHistory(record, 2, index);
    }
    reply = ShouldReset();
    if (reply & 0xffu) {
        void* face = reinterpret_cast<unsigned char*>(this) + 0x4c;
        reply = Slot<IndexedWord>(face, 8)(face, 0);
    }
    return reply;
}
unsigned ResetCar::TaskIncoming(ResetCar* car, const volatile unsigned* arguments) {
    unsigned task = arguments[0];
    if (task != reinterpret_cast<unsigned>(At<void*>(car, 0xf4))) return LowByte(task, 0);
    const unsigned disabled = car->taskDisabled;
    unsigned reply = LowByte(task, disabled);
    if (disabled == 0) reply = car->Check(arguments[1]);
    return LowByte(reply, 1);
}
unsigned ResetCar::OnTask(unsigned task, unsigned stepBits) {
    volatile unsigned homes[2] = {task, stepBits}; return TaskIncoming(this, homes);
}
unsigned ResetCar::Reset(unsigned heldFlags) {
    unsigned reply;
    if ((heldFlags & 0xffu) && ((reply = CheckZone(2)) & 0xffu)) return LowByte(reply, 1);
    void* face = reinterpret_cast<unsigned char*>(this) + 0x4c;
    reply = Slot<Word>(face, 4)(face);
    if ((reply & 0xffu) == 0) return LowByte(reply, 0);
    if (heldFlags & 0xffu) {
        void* held = binding4039e0;
        if (held != nullptr) {
            reply = Slot<Word>(held, 0x14)(held);
            if (reply != 0) return LowByte(reply, 0);
        }
    }
    int capacity = historyCapacity;
    const HistoryRecord* source = &history[0];
    if (historyCount >= capacity) {
        const unsigned next = NextIndex(static_cast<unsigned>(historyIndex), capacity);
        source = reinterpret_cast<const HistoryRecord*>(reinterpret_cast<unsigned>(this) + 0x68u + (next << 5));
    }
    HistoryRecord record;
    CopyRecord(record, *source);
    if ((record.words[3] & 1u) != 0) CodeAt<Road>(0x006a46f0u)(this, &record);
    reply = ResetPoseReply(this, record.words, reinterpret_cast<unsigned>(&record.words[4]), heldFlags);
    if ((reply & 0xffu) == 0) return LowByte(reply, 0);
    historyCount = 0; historyIndex = -1;
    return LowByte(AppendHistory(record, 0, static_cast<unsigned>(historyIndex)), 1);
}
unsigned ResetCar::HasHistory() { return historyCount != 0 ? 1u : 0u; }
void ResetCar::ClearHistory() { historyCount = 0; historyIndex = -1; }
unsigned ResetCar::SetPositionIncoming(ResetCar* car, const volatile unsigned* arguments) {
    const auto* first = reinterpret_cast<const unsigned*>(arguments[0]);
    car->historyIndex = -1; car->historyCount = 0;
    HistoryRecord record;
    record.words[0] = ReadWord(first, 0);
    record.words[1] = ReadWord(first, 4);
    record.words[2] = ReadWord(first, 8);
    const auto* second = reinterpret_cast<const unsigned*>(arguments[1]);
    record.words[4] = ReadWord(second, 0);
    record.words[5] = ReadWord(second, 4);
    record.words[6] = ReadWord(second, 8);
    volatile float now = sim::SimulationClock::ElapsedSeconds();
    record.words[7] = ReadWord(const_cast<const float*>(&now), 0);
    return car->AppendHistory(record, 1, static_cast<unsigned>(car->historyIndex));
}
unsigned ResetCar::SetResetPosition(const unsigned* position, const unsigned* direction) {
    volatile unsigned homes[2] = {reinterpret_cast<unsigned>(position), reinterpret_cast<unsigned>(direction)};
    return SetPositionIncoming(this, homes);
}
unsigned NFS_THISCALL ResetCar::CanRecordEntry(ResetCar* car) { return car->CanRecord(); }
unsigned NFS_THISCALL ResetCar::ShouldResetEntry(ResetCar* car) { return car->ShouldReset(); }
unsigned NFS_THISCALL ResetCar::CheckEntry(ResetCar* car, unsigned step) { return car->Check(step); }
unsigned NFS_THISCALL ResetCar::ResetEntry(void* face, unsigned flags) {
    return reinterpret_cast<ResetCar*>(static_cast<unsigned char*>(face) - 0x4c)->Reset(flags);
}
unsigned NFS_THISCALL ResetCar::HasHistoryEntry(void* face) {
    return reinterpret_cast<ResetCar*>(static_cast<unsigned char*>(face) - 0x4c)->HasHistory();
}
void NFS_THISCALL __attribute__((naked, noipa)) ResetCar::ClearHistoryEntry(void*) {
    asm volatile("movl $0,12(%ecx)\n\tmovl $-1,16(%ecx)\n\tret");
}
unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::ClearResetStateEntry(ResetCar*) {
    asm volatile("pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "subl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P[helper]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        :: [helper] "i"(&ResetCar::ClearStateIncoming) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::CheckTerrainEntry(ResetCar*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [helper] "i"(&ResetCar::TerrainIncoming) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::TrackStateEntry(ResetCar*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [helper] "i"(&ResetCar::TrackIncoming) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::CheckZoneEntry(ResetCar*, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $4"
        :: [helper] "i"(&ResetCar::ZoneIncoming) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::OnTaskEntry(void*, unsigned, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $8,%%ecx\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        :: [helper] "i"(&ResetCar::TaskIncoming) : "memory");
}

unsigned NFS_THISCALL __attribute__((naked, noipa)) ResetCar::SetResetPositionEntry(void*, const unsigned*, const unsigned*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tandl $-16,%%esp\n\t"
        "leal 8(%%ebp),%%eax\n\tsubl $76,%%ecx\n\tsubl $8,%%esp\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[helper]\n\tmovl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret $8"
        :: [helper] "i"(&ResetCar::SetPositionIncoming) : "memory");
}
} // namespace nfs::car
NFS_BIND_CODE(0x006947d0, nfs::car::ResetCar::CheckTerrainEntry);
NFS_DIAGNOSTIC_CODE(0x006947d0, nfs::car::ResetCar::CheckTerrainEntry);
NFS_BIND_CODE(0x006948b0, nfs::car::ResetCar::TrackStateEntry);
NFS_DIAGNOSTIC_CODE(0x006948b0, nfs::car::ResetCar::TrackStateEntry);
NFS_BIND_CODE(0x006a4330, nfs::car::ResetCar::HasHistoryEntry);
NFS_DIAGNOSTIC_CODE(0x006a4330, nfs::car::ResetCar::HasHistoryEntry);
NFS_BIND_CODE(0x006a4340, nfs::car::ResetCar::SetResetPositionEntry);
NFS_DIAGNOSTIC_CODE(0x006a4340, nfs::car::ResetCar::SetResetPositionEntry);
NFS_BIND_CODE(0x006a43d0, nfs::car::ResetCar::ClearHistoryEntry);
NFS_DIAGNOSTIC_CODE(0x006a43d0, nfs::car::ResetCar::ClearHistoryEntry);
NFS_BIND_CODE(0x006a44f0, nfs::car::ResetCar::CanRecordEntry);
NFS_DIAGNOSTIC_CODE(0x006a44f0, nfs::car::ResetCar::CanRecordEntry);
NFS_BIND_CODE(0x006a4580, nfs::car::ResetCar::ShouldResetEntry);
NFS_DIAGNOSTIC_CODE(0x006a4580, nfs::car::ResetCar::ShouldResetEntry);
NFS_BIND_CODE(0x006a45c0, nfs::car::ResetCar::ClearResetStateEntry);
NFS_DIAGNOSTIC_CODE(0x006a45c0, nfs::car::ResetCar::ClearResetStateEntry);
NFS_BIND_CODE(0x006b06d0, nfs::car::ResetCar::CheckZoneEntry);
NFS_DIAGNOSTIC_CODE(0x006b06d0, nfs::car::ResetCar::CheckZoneEntry);
NFS_BIND_CODE(0x006b07c0, nfs::car::ResetCar::CheckEntry);
NFS_DIAGNOSTIC_CODE(0x006b07c0, nfs::car::ResetCar::CheckEntry);
NFS_BIND_CODE(0x006b0890, nfs::car::ResetCar::OnTaskEntry);
NFS_DIAGNOSTIC_CODE(0x006b0890, nfs::car::ResetCar::OnTaskEntry);
NFS_BIND_CODE(0x006b08c0, nfs::car::ResetCar::ResetEntry);
NFS_DIAGNOSTIC_CODE(0x006b08c0, nfs::car::ResetCar::ResetEntry);
