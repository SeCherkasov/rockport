#include "game/memory/heap/general_heap.h"
#include "core/hook.h"

namespace nfs::memory {

void* HeapAllocNamed(unsigned size, const char* name, const char* name2, unsigned flags) {
    return GeneralHeap::AllocateNamed(size, name, name2, flags);
}
void* HeapAlloc(unsigned size, unsigned flags) {
    return GeneralHeap::Allocate(size, flags);
}
void HeapFree(void* block) {
    GeneralHeap::Free(block);
}
unsigned HeapTotalFree(unsigned pool_index) {
    return GeneralHeap::TotalFree(pool_index);
}
unsigned HeapLargestFreeBlock(unsigned flags) {
    return GeneralHeap::LargestFreeBlock(flags);
}
unsigned HeapAllocationCount() {
    return GeneralHeap::AllocationCount();
}
int HeapFindPoolByName(const char* name) {
    return GeneralHeap::FindPoolByName(name);
}
int HeapFindFreePool() {
    return GeneralHeap::FindFreePool();
}
void HeapReservePool(int pool_index) {
    GeneralHeap::ReservePool(pool_index);
}
void HeapDumpPool(int pool_index, int unknown_a, int unknown_b) {
    GeneralHeap::DumpPool(pool_index, unknown_a, unknown_b);
}
void CreatePool_465240(int index, unsigned base, unsigned size, const char* name) {
    GeneralHeap::CreatePool(index, base, size, name);
}
void bCloseMemoryPool(int index) {
    GeneralHeap::ClosePool(index);
}
void bMemoryInit() {
    GeneralHeap::Initialize();
}
void Shutdown_4652e0() {
    GeneralHeap::Shutdown();
}
void bVerifyPoolIntegrity(int pool_index) {
    GeneralHeap::VerifyPool(pool_index);
}
void TakeFreeBlock_4646d0(int pool_index, HeapFreeBlock* block, unsigned size) {
    GeneralHeap::TakeFreeBlock(pool_index, block, size);
}
int bMemoryGetAllocations(int pool_index, void** out, int capacity) {
    return GeneralHeap::GetAllocations(pool_index, out, capacity);
}
void Free_464a00(int pool_index, void* block, unsigned size) {
    GeneralHeap::AddPoolMemory(pool_index, block, size);
}
void DumpPool_464a30(int pool_index, int first, int last) {
    GeneralHeap::PrintPoolAllocations(pool_index, first, last);
}
void NFS_THISCALL HeapPoolFree(HeapPool* self, void* memory, unsigned taken, void* scratch) {
    if (taken != 0) self->AddFreeMemory(memory, taken, scratch);
}
void* NFS_THISCALL MemoryPool_AllocateMemory(
    HeapPool* self, unsigned size, unsigned alignment, unsigned offset, unsigned from_bottom,
    unsigned smallest_fit, unsigned* taken) {
    return self->Allocate(size, alignment, offset, from_bottom, smallest_fit, taken);
}
unsigned NFS_THISCALL HeapPoolTotalFree(HeapPool* self) {
    return self->TotalFree();
}
unsigned NFS_THISCALL HeapPoolLargestFree(HeapPool* self) {
    return self->LargestFree();
}
void NFS_THISCALL TakeFreeBlock_4644a0(HeapPool* self, HeapFreeBlock* block, unsigned size) {
    self->TakeFreeBlock(block, size);
}
void NFS_THISCALL Free_464830(HeapPool* self, void* block, unsigned size) {
    self->AddMemory(block, size);
}
int NFS_THISCALL MemoryPool_GetAllocations(HeapPool* self, void** out, int capacity) {
    return self->GetAllocations(out, capacity);
}
void NFS_THISCALL MemoryPool_PrintAllocations(HeapPool* self, int first, int last) {
    self->PrintAllocations(first, last);
}
void NFS_THISCALL MemoryPool_VerifyPoolIntegrity(HeapPool* self, unsigned char deep) {
    self->Verify(deep);
}
void NFS_THISCALL MemoryPool_PrintAllocationsByAddress(void* self, int hold, int allow) {
    static_cast<HeapPool*>(self)->PrintAllocationsByAddress(hold, allow);
}
void NFS_THISCALL InitPool_464d80(void* self, void* base, unsigned size, const char* name) {
    static_cast<HeapPool*>(self)->Initialize(base, size, name);
}
void NFS_THISCALL Close_464e10(void* self) {
    static_cast<HeapPool*>(self)->Close();
}
unsigned char SetDebugFill_460a70(int index, unsigned char fill) {
    return GeneralHeap::SetDebugFill(index, fill);
}
void SetTopDirection_460a90(int index, unsigned char invert) {
    GeneralHeap::SetTopDirection(index, invert);
}
void SetAlternatePool_460ab0(int index, int alternate) {
    GeneralHeap::SetAlternatePool(index, alternate);
}
unsigned PoolSize_460b30(int index) {
    return GeneralHeap::PoolSize(index);
}

void* NFS_THISCALL Find_463ee0(void* self, const void* key) {
    return static_cast<HeapPool*>(self)->Find(key);
}
unsigned SumByName_464150(const char* name, int index) {
    return GeneralHeap::SumByName(name, index);
}
void* Find_464170(int index, const void* key) {
    return GeneralHeap::Find(index, key);
}

}  // namespace nfs::memory

namespace nfs::dead {
int NFS_THISCALL SumMatching_463e90(void* self, const char* pattern) {
    return static_cast<memory::HeapPool*>(self)->SumMatching(pattern);
}
}  // namespace nfs::dead

NFS_BIND_CODE(0x00463e10, nfs::memory::HeapPoolTotalFree);
NFS_DIAGNOSTIC_CODE(0x00463e10, nfs::memory::HeapPoolTotalFree);
NFS_BIND_CODE(0x00463e50, nfs::memory::HeapPoolLargestFree);
NFS_DIAGNOSTIC_CODE(0x00463e50, nfs::memory::HeapPoolLargestFree);
NFS_BIND_CODE(0x00464050, nfs::memory::HeapTotalFree);
NFS_DIAGNOSTIC_CODE(0x00464050, nfs::memory::HeapTotalFree);
NFS_BIND_CODE(0x00464080, nfs::memory::HeapLargestFreeBlock);
NFS_DIAGNOSTIC_CODE(0x00464080, nfs::memory::HeapLargestFreeBlock);
NFS_BIND_CODE(0x00460b80, nfs::memory::HeapAllocationCount);
NFS_DIAGNOSTIC_CODE(0x00460b80, nfs::memory::HeapAllocationCount);
NFS_BIND_CODE(0x004640f0, nfs::memory::HeapFindPoolByName);
NFS_DIAGNOSTIC_CODE(0x004640f0, nfs::memory::HeapFindPoolByName);
NFS_BIND_CODE(0x00460a10, nfs::memory::HeapFindFreePool);
NFS_DIAGNOSTIC_CODE(0x00460a10, nfs::memory::HeapFindFreePool);
NFS_BIND_CODE(0x00460a40, nfs::memory::HeapReservePool);
NFS_DIAGNOSTIC_CODE(0x00460a40, nfs::memory::HeapReservePool);
NFS_BIND_CODE(0x00464a50, nfs::memory::HeapDumpPool);
NFS_DIAGNOSTIC_CODE(0x00464a50, nfs::memory::HeapDumpPool);
NFS_BIND_CODE(0x00465a70, nfs::memory::HeapAlloc);
NFS_DIAGNOSTIC_CODE(0x00465a70, nfs::memory::HeapAlloc);
NFS_BIND_CODE(0x004653d0, nfs::memory::HeapAllocNamed);
NFS_DIAGNOSTIC_CODE(0x004653d0, nfs::memory::HeapAllocNamed);
NFS_BIND_CODE(0x004655f0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x004655f0, nfs::memory::HeapFree);
NFS_BIND_CODE(0x00464e60, nfs::memory::MemoryPool_AllocateMemory);
NFS_DIAGNOSTIC_CODE(0x00464e60, nfs::memory::MemoryPool_AllocateMemory);
NFS_BIND_CODE(0x00464510, nfs::memory::HeapPoolFree);
NFS_DIAGNOSTIC_CODE(0x00464510, nfs::memory::HeapPoolFree);
NFS_BIND_CODE(0x00464e10, nfs::memory::Close_464e10);
NFS_DIAGNOSTIC_CODE(0x00464e10, nfs::memory::Close_464e10);
NFS_BIND_CODE(0x00464d80, nfs::memory::InitPool_464d80);
NFS_DIAGNOSTIC_CODE(0x00464d80, nfs::memory::InitPool_464d80);
NFS_BIND_CODE(0x004648a0, nfs::memory::MemoryPool_PrintAllocationsByAddress);
NFS_DIAGNOSTIC_CODE(0x004648a0, nfs::memory::MemoryPool_PrintAllocationsByAddress);
NFS_BIND_CODE(0x00460a70, nfs::memory::SetDebugFill_460a70);
NFS_DIAGNOSTIC_CODE(0x00460a70, nfs::memory::SetDebugFill_460a70);
NFS_BIND_CODE(0x00460a90, nfs::memory::SetTopDirection_460a90);
NFS_DIAGNOSTIC_CODE(0x00460a90, nfs::memory::SetTopDirection_460a90);
NFS_BIND_CODE(0x00460ab0, nfs::memory::SetAlternatePool_460ab0);
NFS_DIAGNOSTIC_CODE(0x00460ab0, nfs::memory::SetAlternatePool_460ab0);
NFS_BIND_CODE(0x00460b30, nfs::memory::PoolSize_460b30);
NFS_DIAGNOSTIC_CODE(0x00460b30, nfs::memory::PoolSize_460b30);
NFS_BIND_CODE(0x004644a0, nfs::memory::TakeFreeBlock_4644a0);
NFS_DIAGNOSTIC_CODE(0x004644a0, nfs::memory::TakeFreeBlock_4644a0);
NFS_BIND_CODE(0x00464690, nfs::memory::MemoryPool_GetAllocations);
NFS_DIAGNOSTIC_CODE(0x00464690, nfs::memory::MemoryPool_GetAllocations);
NFS_BIND_CODE(0x004646d0, nfs::memory::TakeFreeBlock_4646d0);
NFS_DIAGNOSTIC_CODE(0x004646d0, nfs::memory::TakeFreeBlock_4646d0);
NFS_BIND_CODE(0x004646f0, nfs::memory::bMemoryGetAllocations);
NFS_DIAGNOSTIC_CODE(0x004646f0, nfs::memory::bMemoryGetAllocations);
NFS_BIND_CODE(0x00464830, nfs::memory::Free_464830);
NFS_DIAGNOSTIC_CODE(0x00464830, nfs::memory::Free_464830);
NFS_BIND_CODE(0x00464960, nfs::memory::MemoryPool_PrintAllocations);
NFS_DIAGNOSTIC_CODE(0x00464960, nfs::memory::MemoryPool_PrintAllocations);
NFS_BIND_CODE(0x00464a00, nfs::memory::Free_464a00);
NFS_DIAGNOSTIC_CODE(0x00464a00, nfs::memory::Free_464a00);
NFS_BIND_CODE(0x00464a30, nfs::memory::DumpPool_464a30);
NFS_DIAGNOSTIC_CODE(0x00464a30, nfs::memory::DumpPool_464a30);
NFS_BIND_CODE(0x00465240, nfs::memory::CreatePool_465240);
NFS_DIAGNOSTIC_CODE(0x00465240, nfs::memory::CreatePool_465240);
NFS_BIND_CODE(0x00465280, nfs::memory::bCloseMemoryPool);
NFS_DIAGNOSTIC_CODE(0x00465280, nfs::memory::bCloseMemoryPool);
NFS_BIND_CODE(0x004652a0, nfs::memory::bMemoryInit);
NFS_DIAGNOSTIC_CODE(0x004652a0, nfs::memory::bMemoryInit);
NFS_BIND_CODE(0x004652e0, nfs::memory::Shutdown_4652e0);
NFS_DIAGNOSTIC_CODE(0x004652e0, nfs::memory::Shutdown_4652e0);
NFS_BIND_CODE(0x00465310, nfs::memory::bVerifyPoolIntegrity);
NFS_DIAGNOSTIC_CODE(0x00465310, nfs::memory::bVerifyPoolIntegrity);
NFS_BIND_CODE(0x00465110, nfs::memory::MemoryPool_VerifyPoolIntegrity);
NFS_DIAGNOSTIC_CODE(0x00465110, nfs::memory::MemoryPool_VerifyPoolIntegrity);

NFS_BIND_CODE(0x00463ee0, nfs::memory::Find_463ee0);
NFS_DIAGNOSTIC_CODE(0x00463ee0, nfs::memory::Find_463ee0);
NFS_BIND_CODE(0x00464150, nfs::memory::SumByName_464150);
NFS_DIAGNOSTIC_CODE(0x00464150, nfs::memory::SumByName_464150);
NFS_BIND_CODE(0x00464170, nfs::memory::Find_464170);
NFS_DIAGNOSTIC_CODE(0x00464170, nfs::memory::Find_464170);
NFS_BIND_CODE(0x00463e90, nfs::dead::SumMatching_463e90);
NFS_DIAGNOSTIC_CODE(0x00463e90, nfs::dead::SumMatching_463e90);

// Source-void cdecl aliases of the same general-heap release entry.
NFS_BIND_CODE(0x005b0e50, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x005b0e50, nfs::memory::HeapFree);
NFS_BIND_CODE(0x005c56f0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x005c56f0, nfs::memory::HeapFree);
NFS_BIND_CODE(0x007331c0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x007331c0, nfs::memory::HeapFree);
NFS_BIND_CODE(0x0078af20, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x0078af20, nfs::memory::HeapFree);
NFS_BIND_CODE(0x0078af60, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x0078af60, nfs::memory::HeapFree);
NFS_BIND_CODE(0x008664c0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x008664c0, nfs::memory::HeapFree);
NFS_BIND_CODE(0x008669f0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x008669f0, nfs::memory::HeapFree);
NFS_BIND_CODE(0x008670a0, nfs::memory::HeapFree);
NFS_DIAGNOSTIC_CODE(0x008670a0, nfs::memory::HeapFree);
