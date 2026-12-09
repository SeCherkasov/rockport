#include "game/time/published_clock_ticks.h"
#include "core/hook.h"
#include "game/frontend/widgets/milestone_board.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
// Existing list selection boundary; its implementation remains unchanged.
void SelectEntryByKey(void* self, const void* key, char alsoClear);
namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> T volatile& At(void* self, unsigned offset) {
    return *reinterpret_cast<T volatile*>(static_cast<unsigned char*>(self) + offset);
}
template<class T> const T volatile& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T volatile*>(static_cast<const unsigned char*>(self) + offset);
}
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
unsigned RowOffset(int index) { return static_cast<unsigned>(index) * 0x18u; }
}

unsigned char MilestoneBoard::Completion(int index) const {
    return MilestoneAt(static_cast<unsigned>(index)).complete;
}
int MilestoneBoard::CountMatching(int count, bool completed) const {
    int result = 0;
    if (count > 0) {
        const unsigned char volatile* record =
            static_cast<const unsigned char*>(static_cast<const void*>(this)) + 0x60;
        do {
            if ((*record != 0) == completed) ++result;
            record += 0x18;
        } while (--count != 0);
    }
    return result;
}
int MilestoneBoard::CountIncomplete() const {
    return CountMatching(At<int>(this, 0x40), false);
}
int MilestoneBoard::CountComplete() const {
    return CountMatching(At<int>(this, 0x40), true);
}
int MilestoneBoard::NextIncomplete() const {
    int index = At<int>(this, 0x44);
    const int count = At<int>(this, 0x40);
    if (count <= 0 || CountMatching(count, false) <= 1) return index;
    do {
        index = static_cast<int>(static_cast<unsigned>(index) + 1u);
        if (index >= count) index = 0;
    } while (Completion(index) != 0);
    return index;
}
int MilestoneBoard::FirstIncomplete() const {
    const int count = At<int>(this, 0x40);
    if (count <= 0) return 0;
    int index = 0;
    do {
        if (Completion(index) == 0) return index;
    } while (++index < count);
    return 0;
}
void MilestoneBoard::SetComplete(int index, unsigned char value) {
    // The native secondary-table entry has no index bound or value normalization.
    At<unsigned char>(this, 0x60u + RowOffset(index)) = value;
}

void MilestoneBoard::NormalizeValue(float volatile& value) {
    unsigned short status;
    asm volatile("flds %[value]\n\tfcomps %[zero]\n\tfnstsw %%ax"
                 : "=a"(status)
                 : [value] "m"(value),
                   [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero)))
                 : "st", "memory");
    // Native TEST AH,05 / JP: clamp less; equal and unordered keep their bits.
    if ((status & 0x0500u) == 0x0100u)
        *reinterpret_cast<Word volatile*>(&value) = 0;
}
void MilestoneBoard::SetCurrentValue(const int volatile& incomingIndex,
                                    float volatile& value) {
    NormalizeValue(value);
    const int index = incomingIndex;  // The original reads S4 after the clamp.
    const unsigned row = RowOffset(index);
    const float volatile& previous = MilestoneAt(static_cast<unsigned>(index)).currentValue;
    unsigned short status;
    asm volatile("flds %[previous]\n\tflds %[value]\n\tfucompp\n\tfnstsw %%ax"
                 : "=a"(status)
                 : [previous] "m"(previous), [value] "m"(value)
                 : "st", "st(1)", "memory");
    // TEST AH,44 / JNP leaves on equal; unordered proceeds to the raw word store.
    if ((status & 0x4400u) == 0x4000u) return;
    At<Word>(this, row + 0x58u) = *reinterpret_cast<Word volatile*>(&value);
    if (Completion(index) != 0) return;
    const unsigned key = MilestoneAt(static_cast<unsigned>(index)).type;
    if (key == 0x033fa23au || key == 0x5392e4fdu) return;
    NotifyProgress(index);
}
void MilestoneBoard::NotifyProgress(int index) {
    At<int>(this, 0x44) = index;
    SelectEntryByKey(At<Pointer>(this, 0xc8u + static_cast<unsigned>(index) * 4u),
                     reinterpret_cast<const void*>(0x03826a28u), 1);
    SelectEntryByKey(At<Pointer>(this, 0xd8),
                     reinterpret_cast<const void*>(0x03826a28u), 1);
    SelectEntryByKey(At<Pointer>(this, 0xdc),
                     reinterpret_cast<const void*>(0xd6c950a0u), 1);
    At<Word>(this, 0x48) = NFS_OBJ(publishedWorldClockTicks);
}
}

namespace nfs::frontend {
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) MilestoneBoard::CountIncompleteStorage(MilestoneBoard* self) {
    return self->CountIncomplete();
}
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) MilestoneBoard::CountCompleteStorage(MilestoneBoard* self) {
    return self->CountComplete();
}
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) MilestoneBoard::NextIncompleteStorage(MilestoneBoard* self) {
    return self->NextIncomplete();
}
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) MilestoneBoard::FirstIncompleteStorage(MilestoneBoard* self) {
    return self->FirstIncomplete();
}
namespace {
void __attribute__((noipa, force_align_arg_pointer)) SetCompleteBody(
    MilestoneBoard* self, int index, unsigned char value) {
    self->SetComplete(index, value);
}
void __attribute__((noipa, force_align_arg_pointer)) SetValueBody(
    MilestoneBoard* self, const int volatile* index, float volatile* value) {
    self->SetCurrentValue(*index, *value);
}
}
// The two setters enter with the secondary receiver at primary+0x30.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::SetCompleteStorage(ObserverPrefix*, int, unsigned char) {
    asm volatile("movzbl 8(%%esp), %%eax\n\tpushl %%eax\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tpushl 8(%%esp)\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 : : "i"(&SetCompleteBody) : "eax", "memory");
}
// S8 is a writable native value cell; S4 is read only after any clamp to S8.
// References retain that alias/publication contract across the ordinary C++ stages.
void NFS_THISCALL __attribute__((naked, noipa)) MilestoneBoard::SetCurrentValueStorage(ObserverPrefix*, int, float) {
    asm volatile("leal 8(%%esp), %%eax\n\tleal 4(%%esp), %%edx\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tpushl %%edx\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tleal -48(%%ecx), %%eax\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\tret $8"
                 : : "i"(&SetValueBody) : "eax", "edx", "memory");
}
}

NFS_BIND_CODE(0x00568b90, nfs::frontend::MilestoneBoard::CountIncompleteStorage);
NFS_DIAGNOSTIC_CODE(0x00568b90, nfs::frontend::MilestoneBoard::CountIncompleteStorage);
NFS_BIND_CODE(0x00568bb0, nfs::frontend::MilestoneBoard::CountCompleteStorage);
NFS_DIAGNOSTIC_CODE(0x00568bb0, nfs::frontend::MilestoneBoard::CountCompleteStorage);
NFS_BIND_CODE(0x00568bd0, nfs::frontend::MilestoneBoard::NextIncompleteStorage);
NFS_DIAGNOSTIC_CODE(0x00568bd0, nfs::frontend::MilestoneBoard::NextIncompleteStorage);
NFS_BIND_CODE(0x00568c20, nfs::frontend::MilestoneBoard::FirstIncompleteStorage);
NFS_DIAGNOSTIC_CODE(0x00568c20, nfs::frontend::MilestoneBoard::FirstIncompleteStorage);
NFS_BIND_CODE(0x00568c40, nfs::frontend::MilestoneBoard::SetCompleteStorage);
NFS_DIAGNOSTIC_CODE(0x00568c40, nfs::frontend::MilestoneBoard::SetCompleteStorage);
NFS_BIND_CODE(0x0057ae30, nfs::frontend::MilestoneBoard::SetCurrentValueStorage);
NFS_DIAGNOSTIC_CODE(0x0057ae30, nfs::frontend::MilestoneBoard::SetCurrentValueStorage);
