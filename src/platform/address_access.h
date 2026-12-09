#pragma once

namespace nfs::platform {
// Compatibility queries for the native exception runtime. A successful query
// only describes the host's check at the time of the call.
int CanReadAddressRange(const void* pointer, unsigned bytes);
int CanWriteAddressRange(void* pointer, unsigned bytes);
}  // namespace nfs::platform
