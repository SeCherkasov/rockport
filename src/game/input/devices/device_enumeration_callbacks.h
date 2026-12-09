#pragma once

#include "core/original.h"

namespace nfs::input {

unsigned NFS_STDCALL OnEnumeratedDevice(void* instance, void* context);
unsigned NFS_STDCALL OnEnumeratedAxis(const void* object, void* device);
int NFS_STDCALL OnForceAxis(const void* object, unsigned* count);

}  // namespace nfs::input
