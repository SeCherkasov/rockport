#pragma once

namespace nfs::platform {

// The 0x8c-byte record is shared by the existing locale, allocation and x86
// exception code. Its storage belongs to the calling C++ thread.
bool InitializeThreadRuntime();
void* ThreadRuntimeRecord();
void* AdoptThreadRuntimeRecord(void* record);
void ReleaseThreadRuntimeRecord(void* record = nullptr);

}  // namespace nfs::platform
