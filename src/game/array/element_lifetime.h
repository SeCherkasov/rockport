#pragma once
#include "core/original.h"

namespace nfs::array {
using ElementLifetimeCallback = void NFS_THISCALL(void*);

// Used for scratch arrays whose original constructors leave every byte untouched.
void NFS_THISCALL LeaveElementUninitialized(void* storage);

// Apply one callback per element. This original entry has no cleanup scope.
void NFS_STDCALL ForEachStridedElement(void* storage, unsigned width, int count,
                                      ElementLifetimeCallback* callback);

// Construct from first to last. A fault destroys only completed elements.
void ConstructElements(void* storage, unsigned width, int count,
                       ElementLifetimeCallback* construct,
                       ElementLifetimeCallback* destroy);

// Destroy the elements in reverse order, completing the remaining elements
// through the platform unwind boundary if a destructor faults.
void DestroyElements(void* storage, unsigned width, int count,
                     ElementLifetimeCallback* destroy);
}  // namespace nfs::array
