#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "game/audio/original_data/low_rdata.h"
#include "core/original.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x00410E70: make room in the live cop list by taking the furthest cop of one
// kind off it. This in ecx, one stack word, `ret 0x4`, and the answer in eax is
// the cop that went -- or nought, which both callers read. They are
// AICopManager::SpawnPursuitCar (0x0042EA90) and AICopManager::CreateRoadBlock
// (0x0043DD30), and the object is the same AICopManager as in
// ai/coplistsweep.cpp: the list at +0xC8, its count at +0xD0, the gate
// object embedded at +0x54, and 0x00406450 to detach.
//
// The one argument is a kind. Each entry is asked slot +0x44 for a record and
// the first word of that record is what the argument is compared against; the
// original reads it without asking whether it is there, and so does this.
//
// An entry survives four questions: the kind matches, slot +0x88 says yes,
// slot +0x60 answers above five, and its renderable handle is found. The
// handle is the one 0x00404FF0 names -- IRenderable::_IHandle, the same key
// ai/coplistsweep.cpp looks a component up by -- and it is looked for in
// the entry's own list at +0x4 through 0x005D59F0 (ours, SortedFindValue8).
//
// What slot +0x18 of that handle answers is the number the pass maximises, and
// it must also stand above a hundred. "Furthest" is that shape -- largest
// wins, and nothing nearer than a hundred counts -- and not a claim about what
// the number measures.
//
// Three masks, each read where it stands, and all three are `test ah,0x41`
// with `jne`: at 0x00410EE1, 0x00410F04 and 0x00410F11 only "greater" falls
// through, so each is a plain `>` and an unordered pair goes the other way,
// which is what C++ says as well.
//
// The number is compared at the width the callee left it -- `fcom` with no
// store in between -- and narrowed only where the original narrows it, the
// `fstp DWORD PTR [esp+0x10]` at 0x00410F16 that keeps the best so far.
//
// The tail is the same message ai/coplistsweep.cpp sends, one word apart:
// MUnspawnCop built in place by 0x00405680 (ours, message/makers.cpp) with the
// handle and a five, the hash of "SoundAI" at 0x00890FC0 written over its
// second word, and 0x0065FAF0 to deliver it. The original calls the maker by
// address, so this calls whatever stands at that address.

namespace nfs::ai {
namespace {

template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

template <class Table>
const Table& TableOf(void* object) {
    return **reinterpret_cast<Table**>(object);
}

inline const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// Slot +0x4 of the gate at +0x54: this in ecx, one stack word, a byte in al.
using TellFn = unsigned char NFS_THISCALL(void* gate, unsigned what);

// The shapes the entry's own table answers in.
using AskFn = unsigned char NFS_THISCALL(void* entry);
using ReachFn = void* NFS_THISCALL(void* entry);
using ReadFn = long double NFS_THISCALL(void* entry);

// 0x005D59F0, ours (nfs::stl::SortedFindValue8): this in ecx, one stack word,
// `ret 0x4`.
using FindFn = void* NFS_THISCALL(void* list, unsigned key);

// 0x005CC240 -- stringhash32, ours (core/hash.cpp), cdecl.
using HashFn = unsigned(const char* text);

// 0x00405680 -- MUnspawnCop built in place, ours (message/makers.cpp): this in
// ecx, two stack words, `ret 0x8`, and the storage comes back in eax.
using MakeFn = void* NFS_THISCALL(void* storage, unsigned first,
                                  unsigned second);

// 0x0065FAF0 -- Hermes::Message::Deliver, ours: this in ecx, nothing on the
// stack.
using DeliverFn = void NFS_THISCALL(void* message);

struct RetirementGateTable { void* unk_00; TellFn* mayRelease; };
struct CandidateVehicleTable {
    void* unk_00;
    ReachFn* body;
    void* unk_08[15];
    ReachFn* kindRecord;
    void* unk_48[6];
    ReadFn* standing;
    void* unk_64[9];
    AskFn* active;
};
struct CandidateHandleTable { void* unk_00[6]; ReadFn* measure; };
struct CandidateBodyTable { void* unk_00[13]; ReachFn* handle; };
struct VehicleKindRecord { unsigned kind; };
static_assert(offsetof(RetirementGateTable, mayRelease) == 4);
static_assert(offsetof(CandidateVehicleTable, body) == 4);
static_assert(offsetof(CandidateVehicleTable, kindRecord) == 0x44);
static_assert(offsetof(CandidateVehicleTable, standing) == 0x60);
static_assert(offsetof(CandidateVehicleTable, active) == 0x88);
static_assert(offsetof(CandidateHandleTable, measure) == 0x18);
static_assert(offsetof(CandidateBodyTable, handle) == 0x34);

constexpr unsigned kGateAt = 0x54u;
constexpr unsigned kHandleKey = 0x00404ff0u;
constexpr auto kSoundAi = NFS_DATA_LOCATION(soundAIFactoryName);

}  // namespace

void* AICopManager::SelectFurthestCop(const volatile unsigned& kind) {
    void* chosen = nullptr;
    unsigned best;
    asm volatile("movl $0, %0" : "=m"(best) : : "memory");
    auto* const cm = this;
    void** cursor = cm->cachedVehicles;
    while (cursor != cm->cachedVehicles + cm->cachedVehicleCount) {
        void* const entry = *cursor;
        const auto* const record = static_cast<const volatile VehicleKindRecord*>(
            TableOf<CandidateVehicleTable>(entry).kindRecord(entry));
        // 410EBC reloads the incoming word after each kind getter, before
        // reading the kind record returned by that callback.
        const unsigned requested = kind;
        if (record->kind == requested &&
            TableOf<CandidateVehicleTable>(entry).active(entry) != 0u) {
            const long double standing = TableOf<CandidateVehicleTable>(entry).standing(entry);
            unsigned char above;
            asm volatile("fcomps " NFS_ASM_AT(earlySharedFloatFive, +0x0, 0x00890da4) "\n\t"
                         "fnstsw %%ax\n\t"
                         "testb $65, %%ah"
                         : "=@cce"(above)
                         : "t"(standing)
                         : "eax", "st", "cc", "memory");
            if (above != 0u) {
                void* const handle = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
                    At<void*>(entry, 0x4u), CodeAddress(kHandleKey));
                if (handle != nullptr) {
                    const long double measured =
                        TableOf<CandidateHandleTable>(handle).measure(handle);
                    // Keep the wide answer through both comparisons; publish the
                    // rounded best before the winning entry, as in the original.
                    asm volatile(
                        "fcoms %[best]\n\t"
                        "fnstsw %%ax\n\t"
                        "testb $65, %%ah\n\t"
                        "jne 1f\n\t"
                        "fcoms " NFS_ASM_AT(earlySharedFloatHundred, +0x0, 0x00890fc8) "\n\t"
                        "fnstsw %%ax\n\t"
                        "testb $65, %%ah\n\t"
                        "jne 1f\n\t"
                        "fstps %[best]\n\t"
                        "movl %[entry], %[chosen]\n\t"
                        "jmp 2f\n\t"
                        "1: fstp %%st(0)\n\t"
                        "2:"
                        : [best] "+m"(best), [chosen] "+m"(chosen)
                        : "t"(measured), [entry] "r"(entry)
                        : "eax", "st", "cc", "memory");
                }
            }
        }
        ++cursor;
    }
    return chosen;
}

void AICopManager::NotifyUnspawnedCop(void* chosen) {
    void* const body = TableOf<CandidateVehicleTable>(chosen).body(chosen);
    const unsigned sound = ::nfs::Named<HashFn>(&::nfs::HashString)(Text(NFS_LOCATION_ADDRESS(kSoundAi)));
    void* const handle = TableOf<CandidateBodyTable>(body).handle(body);

    unsigned message[6];
    void* const built = ::nfs::CodeAt<MakeFn>(0x00405680u)(
        message, reinterpret_cast<unsigned>(handle), 5u);
    At<unsigned>(built, 0x4u) = sound;
    ::nfs::Named<DeliverFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
}

void* AICopManager::UnspawnFurthestCop(unsigned kind) {
    return UnspawnFurthestCopEntry(this, kind);
}

void* AICopManager::UnspawnFurthestCopIncoming(
    AICopManager* self, const volatile unsigned* kind) {
    void* const gate = Bytes(self, kGateAt);
    if (TableOf<RetirementGateTable>(gate).mayRelease(gate, 0u) == 0u) {
        return nullptr;
    }
    void* const chosen = self->SelectFurthestCop(*kind);
    if (chosen == nullptr) return nullptr;
    self->RemoveVehicle(chosen);
    self->NotifyUnspawnedCop(chosen);
    return chosen;
}

void* NFS_THISCALL AICopManager::UnspawnFurthestCopEntry(AICopManager*, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "lea 8(%%ebp),%%eax\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[run]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret $4"
        : : [run] "i"(&UnspawnFurthestCopIncoming) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00410e70, nfs::ai::AICopManager::UnspawnFurthestCopEntry);
NFS_DIAGNOSTIC_CODE(0x00410e70, nfs::ai::AICopManager::UnspawnFurthestCopEntry);
