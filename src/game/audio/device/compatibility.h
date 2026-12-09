#pragma once

#include "core/original.h"

// Legacy entry signatures retained by the platform service adapters.
namespace nfs::audio {

long NFS_STDCALL DirectSoundCreate_860f92(const void* device, void** out,
                                          void* outer);

long NFS_STDCALL DirectSoundCaptureCreate_860f8c(const void* device,
                                                 void** out, void* outer);

void* NFS_STDCALL GetDesktopWindow_862062();

void* NFS_STDCALL GetForegroundWindow_862068();

unsigned NFS_STDCALL TimeGetTime_862080();

unsigned NFS_STDCALL TimeEndPeriod_862086(unsigned period);

unsigned NFS_STDCALL TimeBeginPeriod_86208c(unsigned period);

unsigned NFS_STDCALL VirtualProtect_85d4e2(void* address, unsigned size,
                                           unsigned protect,
                                           unsigned* old);

void* NFS_STDCALL CreateMutexA_85d590(void* attributes, unsigned owner,
                                      const char* name);

unsigned NFS_STDCALL ReleaseMutex_85d596(void* mutex);

unsigned NFS_STDCALL WaitCommEvent_85d5ba(void* port, unsigned* mask,
                                          void* overlapped);

unsigned NFS_STDCALL GetOverlappedResult_85d5c0(void* handle,
                                                void* overlapped,
                                                unsigned* done,
                                                unsigned wait);

unsigned NFS_STDCALL SetCommMask_85d5c6(void* port, unsigned mask);

unsigned NFS_STDCALL PurgeComm_85d5d2(void* port, unsigned flags);

unsigned NFS_STDCALL SetCommState_85d5d8(void* port, void* dcb);

unsigned NFS_STDCALL GetCommState_85d5de(void* port, void* dcb);

unsigned NFS_STDCALL SetCommConfig_85d5e4(void* port, void* config,
                                          unsigned size);

unsigned NFS_STDCALL GetCommConfig_85d5ea(void* port, void* config,
                                          unsigned* size);

unsigned NFS_STDCALL SetCommTimeouts_85d5f0(void* port, void* timeouts);

unsigned NFS_STDCALL SetupComm_85d5f6(void* port, unsigned in_size,
                                      unsigned out_size);

unsigned long long ReadCycleCounter_866cd0(unsigned* out);

}  // namespace nfs::audio
