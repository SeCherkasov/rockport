#include "game/sim/object_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/database.h"
#include "game/memory/legacy/memory.h"
#include "game/stl/legacy/nodetraits.h"
#include "game/stl/trees/tree.h"
#include "game/stl/legacy/xlen.h"
#include "game/ai/pursuit/aipursuit.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



namespace nfs::sweep25 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned char* Bytes(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0041D2B0, 0x0041D2F0, 0x004255A0: pick a descriptor out of the table at
// 0x0092CD18 -- stride 0x60, which the original writes as index * 3 shifted
// left by five -- and hand its array to a worker as a first/last pair. The
// element is four bytes wide: last is base + count * 4.
template <unsigned Worker>
void* RunOverTable(void* subject, unsigned index, void* first, void* second) {
    using WorkerFn = void(void*, void*, void*, void*, void*);
    // The table offset and end address use the original 32-bit arithmetic.
    const unsigned entryAddress =
        static_cast<unsigned>(::nfs::sim::ObjectIndexStorage::Address()) + (index * 3u) * 32u;
    void* const entry = reinterpret_cast<void*>(entryAddress);
    void* const base = At<void*>(entry, 0x4);
    const unsigned endAddress = reinterpret_cast<unsigned>(base) +
                                At<unsigned>(entry, 0xc) * 4u;
    ::nfs::CodeAt<WorkerFn>(Worker)(subject, base,
        reinterpret_cast<void*>(endAddress), first, second);
    return subject;
}

// ---------------------------------------------------------------------------
// 0x00409480 and 0x004094C0: add to a counter, but only while the two globals
// hang together and the mode is eight. The first of the two being absent is
// enough on its own to let the addition through, which reads oddly and is what
// the branch says.
//
// 0x005FAA20 is a thiscall and takes nothing on the stack (`mov esi,ecx` at
// 0x005FAA21, then [esi+4], [esi+8], [esi+0xC], [esi+0x10]; plain `ret`). The
// object is the one the test just made: the original loads +0x1968 into ecx at
// 0x00409496, tests it there, and falls into the call with it still standing.
// Written as a nullary cdecl, we let it read its fields off whatever GCC had
// left in ecx.
template <unsigned Field>
void NFS_THISCALL AddWhenEnabled(void* self, int amount) {
    void* const state = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (state == nullptr) {
        return;
    }
    if (At<void*>(state, 0x1960) != nullptr) {
        void* const mode = At<void*>(state, 0x1968);
        if (mode == nullptr) {
            return;
        }
        if (static_cast<int>(reinterpret_cast<const ::nfs::race::RaceParameters*>(mode)->RaceType()) != 8) {
            return;
        }
    }
    At<unsigned>(self, Field) += static_cast<unsigned>(amount);
}

// ---------------------------------------------------------------------------
// 0x00409340 and 0x004333F0: a sum of two fields, clamped into the pair of
// constants at 0x00890968 and 0x0089096C and answered on the register stack.
//
// The store at 0x0040934D is `fst`, not `fstp`: four bytes go into the frame
// and the wide sum stays on the register stack. The two comparisons therefore
// ask about two different numbers. The first (`fcomp ds:0x890968` at
// 0x00409350) is the wide sum against zero; the second (`fld ds:0x89096C;
// fcomp [esp]` at 0x00409360) is one against the sum reloaded from the slot,
// and that reloaded, rounded value is what the function answers. Written with
// one variable the guard and the answer are the same number, and on a sum
// whose low bits round upward through zero the two disagree.
//
// The ordered asm keeps the original single FST and both status-word tests;
// a C++ clamp lets the compiler add FP loads and replace them with FCOMI.
template <unsigned Field>
float NFS_THISCALL ClampedSum(void* self) {
    float rounded;
    float answer;
    // FST keeps the wide sum for the first comparison. The second compares
    // one against the rounded slot and leaves the chosen value in ST0.
    asm volatile(
        "flds %[field]\n\t"
        "fadds %[other]\n\t"
        "fsts %[rounded]\n\t"
        "fcomps %[zero]\n\t"
        "fnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\t"
        "jne 1f\n\t"
        "flds %[rounded]\n\t"
        "flds %[one]\n\t"
        "fcomps %[rounded]\n\t"
        "fnstsw %%ax\n\t"
        "testb $5, %%ah\n\t"
        "jp 2f\n\t"
        "fstp %%st(0)\n\t"
        "flds %[one]\n\t"
        "jmp 2f\n\t"
        "1: flds %[zero]\n\t"
        "2:"
        : "=t"(answer), [rounded] "=m"(rounded)
        : [field] "m"(At<float>(self, Field)),
          [other] "m"(At<float>(self, 0x75c)),
          [zero] "m"(NFS_OBJ(sharedFloatZero)),
          [one] "m"(NFS_OBJ(sharedUnitAndBaseInterface, .unity))
        : "eax", "cc", "memory", "st(1)");
    return answer;
}

// 0x0040AE80: the comparison is the other way about -- not-less rather than
// greater -- so a NaN answers zero here as it does there.
__attribute__((naked)) int NFS_THISCALL AIPursuit_IsFinisherActive(void* self) {
    asm volatile(
        "flds 176(%ecx)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %ax\n\ttestb $1,%ah\n\tjne 1f\n\tmovl $1,%eax\n\tret\n\t"
        "1: xorl %eax,%eax\n\tret");
}

// 0x00431D00. Preserve the original single-register FCOMP and mask 0x41.
__attribute__((naked)) int NFS_THISCALL AIVehicle_GetReverseOverride(void* self) {
    asm volatile(
        "flds 72(%ecx)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fnstsw %ax\n\ttestb $65,%ah\n\tjne 1f\n\tmovl $1,%eax\n\tret\n\t"
        "1: xorl %eax,%eax\n\tret");
}

// ---------------------------------------------------------------------------
// 0x00405310 and 0x00432320: three dwords into a field of the subject.
template <unsigned Offset>
void NFS_THISCALL CopyTripleTo(void* self, const unsigned* source) {
    unsigned char* const dest = Bytes(self, Offset);
    At<unsigned>(dest, 0x0) = source[0];
    At<unsigned>(dest, 0x4) = source[1];
    At<unsigned>(dest, 0x8) = source[2];
}

}  // namespace nfs::sweep25

NFS_BIND_CODE(0x004255a0, nfs::sweep25::RunOverTable<0x0041dbe0u>);
NFS_DIAGNOSTIC_CODE(0x004255a0, nfs::sweep25::RunOverTable<0x0041dbe0u>);

NFS_BIND_CODE(0x00409480, nfs::sweep25::AddWhenEnabled<0x24u>);
NFS_DIAGNOSTIC_CODE(0x00409480, nfs::sweep25::AddWhenEnabled<0x24u>);
NFS_BIND_CODE(0x004094c0, nfs::sweep25::AddWhenEnabled<0x28u>);
NFS_DIAGNOSTIC_CODE(0x004094c0, nfs::sweep25::AddWhenEnabled<0x28u>);

NFS_BIND_CODE(0x00409340, nfs::sweep25::ClampedSum<0x760u>);
NFS_DIAGNOSTIC_CODE(0x00409340, nfs::sweep25::ClampedSum<0x760u>);
NFS_BIND_CODE(0x004333f0, nfs::sweep25::ClampedSum<0x76cu>);
NFS_DIAGNOSTIC_CODE(0x004333f0, nfs::sweep25::ClampedSum<0x76cu>);
NFS_BIND_CODE(0x0040ae80, nfs::sweep25::AIPursuit_IsFinisherActive);
NFS_DIAGNOSTIC_CODE(0x0040ae80, nfs::sweep25::AIPursuit_IsFinisherActive);
NFS_BIND_CODE(0x00431d00, nfs::sweep25::AIVehicle_GetReverseOverride);
NFS_DIAGNOSTIC_CODE(0x00431d00, nfs::sweep25::AIVehicle_GetReverseOverride);

NFS_BIND_CODE(0x00405310, nfs::sweep25::CopyTripleTo<0x3cu>);
NFS_DIAGNOSTIC_CODE(0x00405310, nfs::sweep25::CopyTripleTo<0x3cu>);
NFS_BIND_CODE(0x00432320, nfs::sweep25::CopyTripleTo<0x24u>);
NFS_DIAGNOSTIC_CODE(0x00432320, nfs::sweep25::CopyTripleTo<0x24u>);
