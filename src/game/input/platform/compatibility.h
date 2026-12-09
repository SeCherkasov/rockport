#pragma once

#include "core/original.h"

// Legacy entry signatures retained by the platform service adapters.
namespace nfs::input {

unsigned NFS_STDCALL GetKeyState_862050(int key);

unsigned NFS_STDCALL MapVirtualKeyExA_862056(unsigned code, unsigned type,
                                             void* layout);

void* NFS_STDCALL GetKeyboardLayout_86205c(unsigned thread);

int NFS_STDCALL ToUnicode_7e87fc(unsigned key, unsigned scan,
                                 const unsigned char* state,
                                 wchar_t* buffer, int size, unsigned flags);

unsigned NFS_STDCALL MapVirtualKeyA_7e8802(unsigned code, unsigned type);

long NFS_STDCALL DirectInput8Create_7e87f0(void* instance, unsigned version,
                                           const void* iid, void** out,
                                           void* outer);

}  // namespace nfs::input
