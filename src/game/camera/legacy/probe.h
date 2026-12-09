#pragma once

#include "core/original.h"

namespace nfs::camera {

// Two raw point pointers on the stack; RET 8, AL boolean, no ECX input.
bool NFS_STDCALL Probe_4689e0(const void* first, const void* second);
bool NFS_STDCALL ProbeFlipped_468a90(const void* first, const void* second);
using Probe_4689e0Fn = decltype(Probe_4689e0);
using ProbeFlipped_468a90Fn = decltype(ProbeFlipped_468a90);

}  // namespace nfs::camera
