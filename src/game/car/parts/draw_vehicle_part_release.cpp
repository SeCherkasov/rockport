#include "game/car/damage/smackabletrigger.h"
#include "game/car/parts/drawvehicle_part.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::car {
}
namespace nfs::shape8 {
template<unsigned Field, unsigned Slot>
void NFS_THISCALL ReleaseFieldVirtual(void*);
}

namespace nfs::car {
void DrawVehicle_Part::ReleasePooledRecord() {
    // 6a3b14..6a3b34: retain this allocation across both accepted providers.
    void* held = *reinterpret_cast<void* volatile*>(&pooledRecord);
    asm volatile("" : "+r"(held) :: "memory");
    if (held != nullptr) {
        static_cast<SmackableTrigger*>(held)->Destroy();
        memory::PoolFree(held, 8u, nullptr);
        *reinterpret_cast<void* volatile*>(&pooledRecord) = nullptr;
    }
}

void DrawVehicle_Part::ClearResourceFlag() {
    volatile auto& flag = resourceFlag;
    if (flag != 0) flag = 0;
}

void DrawVehicle_Part::ReleaseBoundResource() {
    shape8::ReleaseFieldVirtual<0x6cu, 0x4u>(this);
}

struct DrawVehiclePartEntries {
    __attribute__((used, noipa, force_align_arg_pointer))
    static void PrepareRelease(DrawVehicle_Part* part) {
        part->ReleasePooledRecord();
        part->ClearResourceFlag();
        part->ReleaseBoundResource();
    }
};

void DrawVehicle_Part::ReleaseResources() {
    ReleaseEntry(this);
}

// The last callback's return type is unproven. Keep the native physical tail
// so its complete result and its original return address pass through unchanged.
__attribute__((naked)) void NFS_THISCALL
DrawVehicle_Part::ReleaseEntry(DrawVehicle_Part*) {
    asm volatile(
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[prepare]\n\t"
        "popl %%ecx\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "addl $0x34, %%ecx\n\t"
        "movl (%%ecx), %%eax\n\t"
        "jmp *0x7c(%%eax)\n\t"
        :
        : [prepare] "i"(&DrawVehiclePartEntries::PrepareRelease)
        : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a3b10, nfs::car::DrawVehicle_Part::ReleaseEntry);
NFS_DIAGNOSTIC_CODE(0x006a3b10, nfs::car::DrawVehicle_Part::ReleaseEntry);
