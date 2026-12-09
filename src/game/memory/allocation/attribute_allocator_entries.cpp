#include "core/original_data/copy.h"
#include "game/memory/allocation/attribute_allocators.h"

#include "core/hook.h"

namespace nfs::memory {

void* NFS_THISCALL DefaultAttribAllocator_Allocate(Allocator*, unsigned size, const char* tag) {
    return DefaultAttributeAllocator::Allocate(size, tag);
}
void NFS_THISCALL Allocator_Default_Free(Allocator*, void* block, unsigned size, const char* tag) {
    DefaultAttributeAllocator::Free(block, size, tag);
}
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
NFS_COPY_RDATA(0x008A8C30)
const AllocatorVtable defaultAttributeAllocatorVtable = {
    &DefaultAttribAllocator_Allocate, &Allocator_Default_Free
};

NFS_COPY_DATA(0x008F8330)
constinit Allocator defaultAttributeAllocator{&defaultAttributeAllocatorVtable};

NFS_COPY_DATA(0x008F7EA8)
constinit Allocator* NFS_COPY_NAME(currentAttributeAllocator) = &defaultAttributeAllocator;
#endif

void* NFS_THISCALL HighAttribAlloc_Allocate(Allocator*, unsigned size, const char* tag) {
    return BottomUpAttributeAllocator::Allocate(size, tag);
}
void NFS_THISCALL HighAttribAlloc_Free(Allocator*, void* block, unsigned size, const char* tag) {
    BottomUpAttributeAllocator::Free(block, size, tag);
}
void* NFS_THISCALL Allocator_Counting_Alloc(Allocator* self, unsigned size, const char* tag) {
    return static_cast<CountingAllocator*>(self)->Allocate(size, tag);
}
void NFS_THISCALL Allocator_Counting_Free(Allocator* self, void* block, unsigned size, const char* tag) {
    static_cast<CountingAllocator*>(self)->Free(block, size, tag);
}
void* NFS_THISCALL Allocator_Linear_Alloc(Allocator* self, unsigned size, const char* tag) {
    return static_cast<LinearAllocator*>(self)->Allocate(size, tag);
}
void NFS_THISCALL Allocator_Linear_Free(Allocator* self, void* block, unsigned size, const char* tag) {
    static_cast<LinearAllocator*>(self)->Free(block, size, tag);
}

Allocator* SetCurrentAllocator(Allocator* allocator) {
    return AttributeAllocation::SetCurrent(allocator);
}
void* Memory_AllocTagged(unsigned size, const char* tag) {
    return AttributeAllocation::Allocate(size, tag);
}
void Memory_FreeTagged(void* block, unsigned size, const char* tag) {
    AttributeAllocation::Free(block, size, tag);
}
void* AllocAccounted(unsigned size, const char*) {
    return AttributeAllocation::AllocateAccounted(size);
}
void FreeAccounted(void* block, unsigned size, const char*) {
    AttributeAllocation::FreeAccounted(block, size);
}
void* __attribute__((noipa, force_align_arg_pointer)) AllocCounted(unsigned size) {
    return AttributeAllocation::AllocateCounted(size);
}
void NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
FreeDescribedBlock(const void* owner, void* block) {
    AttributeAllocation::FreeDescribedBlock(owner, block);
}
void* AllocPlain(unsigned size) {
    return AttributeAllocation::Allocate(size, nullptr);
}
void FreePlain(void* block, unsigned size) {
    AttributeAllocation::Free(block, size, nullptr);
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x00659250, nfs::memory::DefaultAttribAllocator_Allocate);
NFS_DIAGNOSTIC_CODE(0x00659250, nfs::memory::DefaultAttribAllocator_Allocate);
NFS_BIND_CODE(0x00659260, nfs::memory::Allocator_Default_Free);
NFS_DIAGNOSTIC_CODE(0x00659260, nfs::memory::Allocator_Default_Free);

NFS_BIND_CODE(0x0064b610, nfs::memory::HighAttribAlloc_Allocate);
NFS_DIAGNOSTIC_CODE(0x0064b610, nfs::memory::HighAttribAlloc_Allocate);
NFS_BIND_CODE(0x0064b640, nfs::memory::HighAttribAlloc_Free);
NFS_DIAGNOSTIC_CODE(0x0064b640, nfs::memory::HighAttribAlloc_Free);

NFS_BIND_CODE(0x005e50b0, nfs::memory::Allocator_Counting_Alloc);
NFS_DIAGNOSTIC_CODE(0x005e50b0, nfs::memory::Allocator_Counting_Alloc);
NFS_BIND_CODE(0x005e50e0, nfs::memory::Allocator_Counting_Free);
NFS_DIAGNOSTIC_CODE(0x005e50e0, nfs::memory::Allocator_Counting_Free);

NFS_BIND_CODE(0x005e5190, nfs::memory::Allocator_Linear_Alloc);
NFS_DIAGNOSTIC_CODE(0x005e5190, nfs::memory::Allocator_Linear_Alloc);
NFS_BIND_CODE(0x005e51c0, nfs::memory::Allocator_Linear_Free);
NFS_DIAGNOSTIC_CODE(0x005e51c0, nfs::memory::Allocator_Linear_Free);

NFS_BIND_CODE(0x0064ae60, nfs::memory::SetCurrentAllocator);
NFS_DIAGNOSTIC_CODE(0x0064ae60, nfs::memory::SetCurrentAllocator);

NFS_BIND_CODE(0x00402530, nfs::memory::Memory_AllocTagged);
NFS_DIAGNOSTIC_CODE(0x00402530, nfs::memory::Memory_AllocTagged);
NFS_BIND_CODE(0x00402550, nfs::memory::Memory_FreeTagged);
NFS_DIAGNOSTIC_CODE(0x00402550, nfs::memory::Memory_FreeTagged);
NFS_BIND_CODE(0x00402570, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x00402570, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x004025a0, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x004025a0, nfs::memory::FreeAccounted);
// The same function again at 0x004545F0, with Account inlined into it: the
// same two globals in the same order, the same two guards, the same call
// through the allocator vtable. One implementation covers both.
NFS_BIND_CODE(0x00453950, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00453950, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00453e30, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00453e30, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00453e70, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00453e70, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00453f30, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00453f30, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00453f80, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00453f80, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00454430, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00454430, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x004544b0, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x004544b0, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00454530, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00454530, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x004545f0, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x004545f0, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x0045ae00, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x0045ae00, nfs::memory::FreeAccounted);

// The linker emitted these twice each.
NFS_BIND_CODE(0x00451500, nfs::memory::AllocPlain);
NFS_DIAGNOSTIC_CODE(0x00451500, nfs::memory::AllocPlain);
NFS_BIND_CODE(0x00451540, nfs::memory::AllocPlain);
NFS_DIAGNOSTIC_CODE(0x00451540, nfs::memory::AllocPlain);
NFS_BIND_CODE(0x00649db0, nfs::memory::AllocPlain);
NFS_DIAGNOSTIC_CODE(0x00649db0, nfs::memory::AllocPlain);
NFS_BIND_CODE(0x00655750, nfs::memory::AllocPlain);
NFS_DIAGNOSTIC_CODE(0x00655750, nfs::memory::AllocPlain);
NFS_BIND_CODE(0x00451520, nfs::memory::FreePlain);
NFS_DIAGNOSTIC_CODE(0x00451520, nfs::memory::FreePlain);
NFS_BIND_CODE(0x00451560, nfs::memory::FreePlain);
NFS_DIAGNOSTIC_CODE(0x00451560, nfs::memory::FreePlain);
NFS_BIND_CODE(0x00649dd0, nfs::memory::FreePlain);
NFS_DIAGNOSTIC_CODE(0x00649dd0, nfs::memory::FreePlain);
NFS_BIND_CODE(0x00655770, nfs::memory::FreePlain);
NFS_DIAGNOSTIC_CODE(0x00655770, nfs::memory::FreePlain);

// Batch 19. More copies of the body just above, found by the instruction
// skeleton rather than by the bytes: the call displacements differ with the
// address, which is why `make twins` did not group them.
NFS_BIND_CODE(0x00402b80, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00402b80, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00402d80, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00402d80, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00403400, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00403400, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00403500, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x00403500, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x004abcc0, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x004abcc0, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x005d9430, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x005d9430, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x0073da20, nfs::memory::FreeAccounted);
NFS_DIAGNOSTIC_CODE(0x0073da20, nfs::memory::FreeAccounted);
NFS_BIND_CODE(0x00402b50, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x00402b50, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x00402d50, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x00402d50, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x004033d0, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x004033d0, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x004034d0, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x004034d0, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x004abc90, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x004abc90, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x005d9400, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x005d9400, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x0064a840, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x0064a840, nfs::memory::AllocAccounted);
NFS_BIND_CODE(0x0073d9f0, nfs::memory::AllocAccounted);
NFS_DIAGNOSTIC_CODE(0x0073d9f0, nfs::memory::AllocAccounted);

// Untagged accounted allocation copies and descriptor-sized release.
NFS_BIND_CODE(0x00453910, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x00453910, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x00453df0, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x00453df0, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x00453ef0, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x00453ef0, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x004543f0, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x004543f0, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x00454470, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x00454470, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x004544f0, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x004544f0, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x0045adc0, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x0045adc0, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x0045c210, nfs::memory::AllocCounted);
NFS_DIAGNOSTIC_CODE(0x0045c210, nfs::memory::AllocCounted);
NFS_BIND_CODE(0x00453fe0, nfs::memory::FreeDescribedBlock);
NFS_DIAGNOSTIC_CODE(0x00453fe0, nfs::memory::FreeDescribedBlock);

NFS_BIND_CODE(0x00452880, nfs::memory::AttributeAllocation::AdjustAccountedBytes);
NFS_DIAGNOSTIC_CODE(0x00452880, nfs::memory::AttributeAllocation::AdjustAccountedBytes);
NFS_BIND_CODE(0x004528b0, nfs::memory::AttributeAllocation::PeakAccountedBytes);
NFS_DIAGNOSTIC_CODE(0x004528b0, nfs::memory::AttributeAllocation::PeakAccountedBytes);
NFS_BIND_CODE(0x004528c0, nfs::memory::AttributeAllocation::AccountedBytes);
NFS_DIAGNOSTIC_CODE(0x004528c0, nfs::memory::AttributeAllocation::AccountedBytes);

// Allocator lifecycle entries share the existing concrete strategy owners.
NFS_BIND_CODE(0x005e5110, nfs::memory::CountingAllocator::Delete);
NFS_DIAGNOSTIC_CODE(0x005e5110, nfs::memory::CountingAllocator::Delete);
NFS_BIND_CODE(0x005e5140, nfs::memory::CountingAllocator::Destroy);
NFS_DIAGNOSTIC_CODE(0x005e5140, nfs::memory::CountingAllocator::Destroy);
NFS_BIND_CODE(0x005e51e0, nfs::memory::LinearAllocator::Delete);
NFS_DIAGNOSTIC_CODE(0x005e51e0, nfs::memory::LinearAllocator::Delete);
NFS_BIND_CODE(0x005e5210, nfs::memory::LinearAllocator::Destroy);
NFS_DIAGNOSTIC_CODE(0x005e5210, nfs::memory::LinearAllocator::Destroy);
