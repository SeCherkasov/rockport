#pragma once

// Binary callbacks used by the existing 32-bit game retain callee cleanup.
// This is a CPU calling convention, independent of the host operating system.
#if defined(__i386__)
#define NFS_PLATFORM_CALL __attribute__((stdcall))
#else
#define NFS_PLATFORM_CALL
#endif
